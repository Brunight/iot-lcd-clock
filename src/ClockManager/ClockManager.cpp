#include "ClockManager/ClockManager.h"
#include "Globals.h"
#include <Arduino.h>

#ifdef ESP32
#include <WiFi.h>
#include <HTTPClient.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#endif
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <WiFiClient.h>
#include <TimeLib.h>
#include "utils/removeAccentMarks.h"
#include "utils/bmp/drawBmp.h"
#include "utils/rgb/24bitTo16bit.h"
#include "utils/rgb/darkenColor.h"
#include <LittleFS.h>

// Debug logging over the websocket serial monitor. Enable with `-D DEBUG_LOG` in clock_N.ini.
#ifdef DEBUG_LOG
#define DEBUG_WS_LOG(msg) webServer.ws.textAll(msg)
#else
#define DEBUG_WS_LOG(msg) ((void)0)
#endif

ClockManager::ClockManager() {}

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", -10800, 60000 * 5); // GMT -3, 5 minutes update

WiFiClient client;
HTTPClient http;

// int timeY = 80;
int timeY = 72;
int secondsY = 180;
int secondsX = 230;
int colonX = 123;
int colonY = timeY;

bool enabled = true;

// The blinking colon, pre-rendered in both colours and cropped to the glyph. printSeconds()
// draws the seconds with font 3, so drawing the colon with font 4 meant loading a font from
// LittleFS between the two, and the colon visibly lagged the seconds. Pushing a sprite
// instead draws both within a few milliseconds.
TFT_eSprite colonSprite(&tftManager._tft);
TFT_eSprite shadedColonSprite(&tftManager._tft);
// Offset of the glyph's pixels from the text cursor at (colonX, colonY).
int16_t colonSpriteDx = 0;
int16_t colonSpriteDy = 0;

int temperature = 0;
bool hasTemperature = false; // false until a reading arrives over MQTT, or when HA has none
// Unit of the temperature from Home Assistant (the sensor's unit_of_measurement). The clock
// shows the temperature as received, and the hot/cold thresholds are in this unit.
char temperatureUnit[8] = "°C";
int weatherCode = -1;
char dayOrNight = ' ';

String ledName = String(HASS_DEVICE_NAME) + "_led";
HALight led(ledName.c_str(), HALight::BrightnessFeature | HALight::RGBFeature);

// Settings that used to be HA entities. Their retained discovery configs are cleared on
// MQTT connect so Home Assistant removes the stale entities.
// Safe to delete once every clock has been flashed with this firmware.
const char* const removedHassEntities[][2] = {
  {"switch", "_blink_colon"},
};

// SECRET_MQTT_TOPIC_WEATHER, published retained by a Home Assistant automation:
// {"temperature": 24.97, "unit": "°C", "code": 800, "night": false}
// temperature and code are null while Home Assistant has no value; that part is then hidden
// rather than left showing stale data. Runs in loop(), inside mqtt.loop().
void ClockManager::handleWeatherMessage(const uint8_t* payload, uint16_t length) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, length) || !doc.is<JsonObject>()) {
    return;
  }

  JsonVariantConst value = doc["temperature"];
  float reading = value.as<float>();
  hasTemperature = value.is<float>() && reading >= -99 && reading <= 199;
  if (hasTemperature) {
    temperature = lroundf(reading);
  }

  JsonVariantConst code = doc["code"];
  weatherCode = code.is<int>() ? code.as<int>() : -1;
  dayOrNight = (doc["night"] | false) ? 'n' : 'd';

  const char* unit = doc["unit"] | "°C";
  if (strcmp(unit, temperatureUnit) != 0) {
    strlcpy(temperatureUnit, unit, sizeof(temperatureUnit));
    // The web interface labels the thresholds with this unit.
    this->broadcastState();
  }
  // printWeather() notices the change and redraws.
}

// RGB565 -> RGB888, replicating the high bits so 0xFFFF maps to pure white.
static HALight::RGBColor rgb565ToRGBColor(uint16_t color) {
  uint8_t r = (color >> 11) & 0x1F;
  uint8_t g = (color >> 5) & 0x3F;
  uint8_t b = color & 0x1F;
  return HALight::RGBColor((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2));
}

void ClockManager::begin() {
  webServer.on("/api/clock/brightness", HTTP_GET, REQUIRE_AUTH, [this](AsyncWebServerRequest* request) {
    if (request->hasParam("value")) {
      String value = request->getParam("value")->value();
      this->setBrightness(value.toInt());

      request->send(201);
    }
    
    request->send(401);
  });
  webServer.on("/api/clock/time", HTTP_GET, REQUIRE_AUTH, [this](AsyncWebServerRequest* request) {
    if (request->hasParam("y")) {
      String value = request->getParam("y")->value();
      timeY = value.toInt();
    }
    
    this->addToQueue("printTime");

    request->send(201);
  });
  webServer.on("/api/clock/seconds", HTTP_GET, REQUIRE_AUTH, [this](AsyncWebServerRequest* request) {
    if (request->hasParam("y")) {
      String value = request->getParam("y")->value();
      secondsY = value.toInt();
    }
    
    this->addToQueue("printSeconds");

    request->send(201);
  });
  webServer.on("/api/clock/colon", HTTP_GET, REQUIRE_AUTH, [this](AsyncWebServerRequest* request) {
    if (request->hasParam("x")) {
      String value = request->getParam("x")->value();
      colonX = value.toInt();
    }
    if (request->hasParam("y")) {
      String value = request->getParam("y")->value();
      colonY = value.toInt();
    }
    
    if (!this->settings.blinkColon) {
      this->addToQueue("printColon");
    }

    request->send(201);
  });

  webServer.on("/api/clock/settings", HTTP_GET, REQUIRE_AUTH, [this](AsyncWebServerRequest* request) {
    request->send(200, "application/json", this->getSettingsJson());
  });
  // Partial update: only the keys present in the body are changed.
  webServer.on("/api/clock/settings", HTTP_POST, REQUIRE_AUTH, [this](AsyncWebServerRequest* request, String body) {
    JsonDocument doc;
    if (deserializeJson(doc, body) || !doc.is<JsonObject>()) {
      request->send(400, "application/json", "{\"error\":\"Invalid JSON body\"}");
      return;
    }

    // Validate against a copy here, so a bad request gets a 400. Applying, saving and
    // redrawing run in loop(), not in the web server's async context.
    DisplaySettings next = this->settings;
    const char* error = next.merge(doc.as<JsonObjectConst>());
    if (error) {
      request->send(400, "application/json", "{\"error\":\"" + String(error) + "\"}");
      return;
    }

    this->addToQueue("setSettings", doc.as<JsonObject>());

    request->send(200, "application/json", this->getSettingsJson(next));
  });

  webServer.on("/api/clock/light", HTTP_GET, REQUIRE_AUTH, [this](AsyncWebServerRequest* request) {
    request->send(200, "application/json", this->getLightJson());
  });
  // Partial update: {"on": bool, "brightness": 0-255, "color": "#rrggbb"}, any subset.
  // Applied in loop() through the queue, so the response carries the requested state.
  webServer.on("/api/clock/light", HTTP_POST, REQUIRE_AUTH, [this](AsyncWebServerRequest* request, String body) {
    JsonDocument doc;
    if (deserializeJson(doc, body) || !doc.is<JsonObject>()) {
      request->send(400, "application/json", "{\"error\":\"Invalid JSON body\"}");
      return;
    }

    JsonDocument dataDocument;
    JsonObject data = dataDocument.to<JsonObject>();

    if (doc["on"].is<bool>()) {
      data["on"] = doc["on"].as<bool>();
    }
    if (doc["brightness"].is<int>()) {
      data["brightness"] = constrain(doc["brightness"].as<int>(), 0, 255);
    }
    if (doc["color"].is<const char*>()) {
      const char* color = doc["color"];
      if (strlen(color) != 7 || color[0] != '#') {
        request->send(400, "application/json", "{\"error\":\"color must be #rrggbb\"}");
        return;
      }
      data["color"] = strtoul(color + 1, nullptr, 16);
    }

    this->addToQueue("setLight", data);
    request->send(202);
  });

  dataFilesManager.begin();

  this->setBrightness(this->getSavedBrightness());
  this->setTimeColor(this->getSavedTimeColor());
  this->loadSettings();
  
  led.setName("Luz Relógio");  // optional
  led.setIcon("mdi:clock-digital");
  led.setCurrentState(true);
  led.setCurrentBrightness(pwmToInt8(this->brightness));
  led.setCurrentRGBColor(rgb565ToRGBColor(this->timeColor));

  // HA callbacks run inside mqtt.loop(), i.e. in loop(), so they can apply changes directly.
  led.onStateCommand([this](bool state, HALight* sender) {
    this->applyLightState(state);
  });

  // 0 - 255
  led.onBrightnessCommand([this](uint8_t brightness, HALight* sender) {
    this->applyLightBrightness(brightness);
  });

  led.onRGBColorCommand([this](HALight::RGBColor color, HALight* sender) {
    this->applyLightColor(color);
  });

  // HAMqtt has a single onConnected callback, so everything that runs on connect lives here.
  hassManager.mqtt.onConnected([this]() {
    for (const auto& entity : removedHassEntities) {
      // <discovery prefix>/<component>/<device unique id>/<object id>/config
      String topic = String(hassManager.mqtt.getDiscoveryPrefix()) + "/" + entity[0] + "/" +
        hassManager.device.getUniqueId() + "/" + HASS_DEVICE_NAME + entity[1] + "/config";
      hassManager.mqtt.publish(topic.c_str(), "", true);
    }

    #ifdef SECRET_MQTT_TOPIC_WEATHER
    hassManager.mqtt.subscribe(SECRET_MQTT_TOPIC_WEATHER);
    #endif
  });

  #ifdef SECRET_MQTT_TOPIC_WEATHER
  hassManager.mqtt.onMessage([this](const char* topic, const uint8_t* payload, uint16_t length) {
    if (strcmp(topic, SECRET_MQTT_TOPIC_WEATHER) == 0) {
      this->handleWeatherMessage(payload, length);
    }
  });
  #endif

  timeClient.begin();

  tftManager._tft.setTextWrap(false, false);
  tftManager._tft.setTextDatum(TL_DATUM);
  tftManager.clear();
}

void ClockManager::loop() {
  timeClient.update();

  // The queue is processed even while the light is off, so a web request can turn it back on.
  // Drawing actions are skipped while off; turning on redraws everything.
  if (queue.size() > 0) {
    String action = queue[0]["action"];

    if (action == "printAllInfo" && enabled) {
      this->printAllInfo(true);
    }
    if (action == "printSeconds" && enabled) {
      this->printSeconds(true);
    }
    if (action == "printTime" && enabled) {
      this->printTime(true);
    }
    if (action == "setSettings") {
      // Already validated by the request handler.
      this->settings.merge(queue[0]["data"].as<JsonObjectConst>());
      this->saveSettings();
      if (enabled) {
        // Clear first, so parts that were just hidden disappear.
        tftManager.clear();
        this->printAllInfo(true);
      }
      this->broadcastState();
    }
    if (action == "setLight") {
      JsonObject data = queue[0]["data"];
      // Changing brightness or colour turns the light on, like a Home Assistant light.
      if (data["on"].is<bool>()) {
        this->applyLightState(data["on"].as<bool>());
      }
      if (data["brightness"].is<int>()) {
        this->applyLightBrightness(data["brightness"].as<int>());
      }
      if (data["color"].is<uint32_t>()) {
        uint32_t rgb = data["color"].as<uint32_t>();
        this->applyLightColor(HALight::RGBColor((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF));
      }
    }
    if (action == "printColon" && enabled) {
      tftManager._tft.setTextColor(this->timeColor, TFT_BLACK, true);

      tftManager.setFontSize(4);

      tftManager._tft.setCursor(colonX, colonY);
      tftManager._tft.print(":");
    }

    queue.remove(0);
  }

  if (!enabled) {
    return;
  }

  this->printAllInfo();
}

void ClockManager::addToQueue(String action) {
  JsonDocument jsonDocument;
  JsonObject json = jsonDocument.to<JsonObject>();
  json["action"] = action;
  queue.add(json);
}

void ClockManager::addToQueue(String action, JsonObject data) {
  JsonDocument jsonDocument;
  JsonObject json = jsonDocument.to<JsonObject>();
  json["action"] = action;
  json["data"] = data;
  queue.add(json);
}

int lastMinutes = -1, lastSeconds = -1;
String lastDate = "";

void ClockManager::printSeconds(bool force) {
  int currentSecond = timeClient.getSeconds();

  if (currentSecond == lastSeconds && !force) {
    return;
  }

  lastSeconds = currentSecond;
  
  if (this->settings.showSeconds) {
    tftManager._tft.setTextColor(this->timeColor, TFT_BLACK, true);
    tftManager.setFontSize(3);

    tftManager._tft.setCursor(secondsX, secondsY);
    tftManager._tft.print(currentSecond < 10 ? "0" : "");
    tftManager._tft.print(currentSecond);
  }

  if (this->settings.blinkColon) {
    TFT_eSprite& sprite = currentSecond % 2 == 0 ? shadedColonSprite : colonSprite;
    sprite.pushSprite(colonX + colonSpriteDx, colonY + colonSpriteDy);
  }
}

time_t epochTime;

void ClockManager::printSeconds() {
  this->printSeconds(false);
}

void ClockManager::printTime(bool force) {
  int currentHour = timeClient.getHours();
  int currentMinute = timeClient.getMinutes();

  if (currentMinute == lastMinutes && !force) {
    return;
  }

  lastMinutes = currentMinute;
  
  tftManager._tft.setTextColor(this->timeColor, TFT_BLACK, true);

  tftManager.setFontSize(4);

  tftManager._tft.setCursor(0, timeY);
  tftManager._tft.print(currentHour < 10 ? "0" : "");
  tftManager._tft.print(currentHour);
  if (this->settings.blinkColon) {
    tftManager._tft.setCursor(186, timeY);
  } else {
    tftManager._tft.print(":");
  }
  tftManager._tft.print(currentMinute < 10 ? "0" : "");
  tftManager._tft.print(currentMinute);

  // It kinda overrides the top of temperature, so it's better to re-render it.
  // this->printWeather(true);
}
void ClockManager::printTime() {
  this->printTime(false);
}

char dow_matrix[7][14] = {
    "Domingo", "Segunda", "Terca", "Quarta", "Quinta", "Sexta", "Sabado"};

void ClockManager::printDate(bool force) {
  char parsedDate[10];
  epochTime = timeClient.getEpochTime();
  sprintf(parsedDate, "%02u/%02u", day(epochTime), month(epochTime));

  String currentDate = String(parsedDate);
  
  if (currentDate == lastDate && !force) {
    return;
  }

  lastDate = currentDate;

  tftManager.setFontSize(2);

  if (this->settings.showWeekday) {
    // Pad to the widest name, so a shorter one erases the previous day's leftover letters
    // ("Terca" after "Segunda" would otherwise read "Tercada").
    int16_t weekdayWidth = 0;
    for (const char* name : dow_matrix) {
      weekdayWidth = max(weekdayWidth, tftManager._tft.textWidth(name));
    }
    tftManager._tft.setTextPadding(weekdayWidth);
    tftManager._tft.setTextColor(this->settings.weekdayColor, TFT_BLACK, true);
    tftManager._tft.drawString(dow_matrix[weekday(epochTime) - 1], 0, 0);
    tftManager._tft.setTextPadding(0);
  }

  if (this->settings.showDate) {
    tftManager._tft.setTextColor(this->settings.dateColor, TFT_BLACK, true);
    tftManager._tft.setTextDatum(TR_DATUM);
    tftManager._tft.drawString(lastDate, tftManager._tft.width(), 0);
  }
  tftManager._tft.setTextDatum(TL_DATUM);
}
void ClockManager::printDate() {
  this->printDate(false);
}

int parseWeatherCodeToIconId() {
  switch (weatherCode) {
    // Group 800: Clear
    case 800:
      return 1;

    // Group 80x: Clouds
    case 801:
      return 2;
    case 802:
      return 3;
    case 803:
    case 804:
      return 4;

    // Group 2xx: Thunderstorm
    case 200:
    case 201:
    case 202:
    case 210:
    case 211:
    case 212:
    case 221:
    case 230:
    case 231:
    case 232:
      return 11;
      
    // Group 3xx: Drizzle
    case 300:
    case 301:
    case 302:
    case 310:
    case 311:
    case 312:
    case 313:
    case 314:
    case 321:
      return 9;
      
    // Group 5xx: Rain
    case 500:
    case 501:
    case 502:
    case 503:
    case 504:
      return 10;
    case 511:
      return 13;
    case 520:
    case 521:
    case 522:
    case 531:
      return 9;

    // Group 6xx: Snow
    case 600:
    case 601:
    case 602:
    case 611:
    case 612:
    case 613:
    case 615:
    case 616:
    case 620:
    case 621:
    case 622:
      return 13;

    // Group 7xx: Atmosphere (mist, smoke, haze, dust, fog, sand, ash, squalls, tornado)
    case 701:
    case 711:
    case 721:
    case 731:
    case 741:
    case 751:
    case 761:
    case 762:
    case 771:
    case 781:
      return 50;

    default:
      return 0;
  }
}

const char* parseIconIdToFilename(int iconId) {
  switch (iconId) {
    case 1:
      return dayOrNight == 'd' ? "01d" : "01n";
    case 2:
    case 3:
    case 4:
      return dayOrNight == 'd' ? "02d" : "02n";
    case 9:
      return "09d";
    case 10:
      return dayOrNight == 'd' ? "10d" : "10n";
    case 11:
      return "11d";
    case 13:
      return "13d";
    case 50:
      return "50d";

    default:
      return "";
  }
}

int lastTemperature = temperature;
bool lastHasTemperature = hasTemperature;
int lastWeatherCode = weatherCode;
char lastDayOrNight = dayOrNight;

const int weatherIconSize = 60;
const int weatherIconGap = 10;

void ClockManager::printWeather(bool force) {
  bool changed = temperature != lastTemperature || hasTemperature != lastHasTemperature ||
    weatherCode != lastWeatherCode || dayOrNight != lastDayOrNight;
  if (!changed && !force) {
    return;
  }

  lastTemperature = temperature;
  lastHasTemperature = hasTemperature;
  lastWeatherCode = weatherCode;
  lastDayOrNight = dayOrNight;

  bool drawTemperature = this->settings.showTemperature && hasTemperature;
  bool drawIcon = this->settings.showWeatherIcon && weatherCode != -1;

  // Clear the whole weather area (bottom left, up to the seconds) before drawing: a shorter
  // temperature ("9" after "10", "5" after "-5") moves the icon left, and would otherwise
  // leave old digits and part of the old icon behind.
  tftManager._tft.fillRect(0, secondsY, secondsX, tftManager._tft.height() - secondsY, TFT_BLACK);

  // The icon follows the temperature, or starts at the left edge when it is hidden.
  int16_t iconX = 0;
  if (drawTemperature) {
    tftManager.setFontSize(3);
    tftManager._tft.setTextColor(this->settings.temperatureColor(temperature), TFT_BLACK, true);
    tftManager._tft.setCursor(0, secondsY);
    tftManager._tft.print(temperature);
    tftManager.setFontSize(1);
    tftManager._tft.print("o");
    iconX = tftManager._tft.getCursorX() + weatherIconGap;
  }

  if (!drawIcon) {
    return;
  }

  int iconId = parseWeatherCodeToIconId();
  DEBUG_WS_LOG("{\"type\":\"log\",\"message\":\"" + String(iconId) + "\"}");

  if (iconId == 0) {
    // No icon for this weather code: show the code where the icon would be.
    tftManager.setFontSize(1);
    tftManager._tft.setTextColor(TFT_WHITE, TFT_BLACK, true);
    tftManager._tft.setCursor(iconX, secondsY);
    tftManager._tft.print(weatherCode);
    tftManager._tft.print("?");
    return;
  }

  tftManager.unloadFont();

  const char* iconFilename = parseIconIdToFilename(iconId);
  char iconPath[50];
  snprintf(iconPath, sizeof(iconPath), "/assets/images/%s.bmp", iconFilename);

  drawBmp(tftManager._tft, iconPath, iconX, secondsY);
}

void ClockManager::printWeather() {
  this->printWeather(false);
}

void ClockManager::printAllInfo(bool force) {
  this->printTime(force);
  this->printSeconds(force);
  this->printDate(force);
  this->printWeather(force);
}
void ClockManager::printAllInfo() {
  this->printTime();
  this->printSeconds();
  this->printDate();
  this->printWeather();
}

void ClockManager::setBrightness(int value) {
  this->brightness = value;
  tftManager.setBrightness(value);
}

void ClockManager::saveCurrentBrightness() {
  dataFilesManager.save("clock/brightness", String(this->brightness));
}

int ClockManager::getSavedBrightness() {
  String brightnessStr = dataFilesManager.load("clock/brightness");

  if (brightnessStr.length()) {
    return brightnessStr.toInt();
  }

  return PWM_RANGE;
}

void ClockManager::setTimeColor(uint16_t color) {
  this->timeColor = color;
  this->shadedTimeColor = darkenColor(color, 60);
  this->renderColonSprites();
}

void ClockManager::renderColonSprites() {
  // A sprite has its own font state, so loading font 4 here doesn't touch the screen's font.
  colonSprite.loadFont(FONT_4, LittleFS);

  uint16_t glyph;
  if (!colonSprite.fontLoaded || !colonSprite.getUnicodeIndex(':', &glyph)) {
    colonSprite.unloadFont();
    return;
  }

  int16_t width = colonSprite.gWidth[glyph];
  int16_t height = colonSprite.gHeight[glyph];
  // Same placement as TFT_eSPI's drawGlyph(): x + gdX, y + maxAscent - gdY.
  colonSpriteDx = colonSprite.gdX[glyph];
  colonSpriteDy = colonSprite.gFont.maxAscent - colonSprite.gdY[glyph];

  colonSprite.deleteSprite();
  shadedColonSprite.deleteSprite();
  if (!colonSprite.createSprite(width, height) || !shadedColonSprite.createSprite(width, height)) {
    colonSprite.unloadFont();
    return;
  }

  // Only colonSprite has the font loaded: render the shaded colour into it and copy the
  // pixels over, then render the normal colour.
  auto renderColon = [](uint16_t color) {
    colonSprite.setTextWrap(false, false);
    colonSprite.fillSprite(TFT_BLACK);
    colonSprite.setTextColor(color, TFT_BLACK);
    colonSprite.setCursor(-colonSpriteDx, -colonSpriteDy);
    colonSprite.print(":");
  };

  renderColon(this->shadedTimeColor);
  memcpy(shadedColonSprite.getPointer(), colonSprite.getPointer(), width * height * sizeof(uint16_t));
  renderColon(this->timeColor);

  colonSprite.unloadFont();
}

void ClockManager::saveCurrentTimeColor() {
  char hexStr[10];
  snprintf(hexStr, sizeof(hexStr), "%d", this->timeColor);
  dataFilesManager.save("clock/timeColor", String(hexStr));
}

uint16_t ClockManager::getSavedTimeColor() {
  String timeColorStr = dataFilesManager.load("clock/timeColor");
  if (timeColorStr.length()) {
    return timeColorStr.toInt();
  }
  return rgb24bitTo16bit(0, 255, 0);
}

void ClockManager::loadSettings() {
  String json = dataFilesManager.load("clock/settings.json");
  if (json.length()) {
    JsonDocument doc;
    if (!deserializeJson(doc, json)) {
      this->settings.merge(doc.as<JsonObjectConst>());
    }
    return;
  }

  // Before settings.json, blink colon was the only setting, saved in its own file.
  String blinkColon = dataFilesManager.load("clock/shouldBlinkColon");
  if (blinkColon.length()) {
    this->settings.blinkColon = blinkColon.toInt();
  }
}

void ClockManager::saveSettings() {
  dataFilesManager.save("clock/settings.json", this->getSettingsJson());
  dataFilesManager.remove("clock/shouldBlinkColon");
}

// The HALight object is the single source of truth for the light's state, for both
// Home Assistant and the web interface. setState/setBrightness/setRGBColor only update
// the stored value when the MQTT publish succeeds, so the setCurrent* calls keep it
// correct while offline.

void ClockManager::applyLightState(bool on) {
  led.setState(on);
  led.setCurrentState(on);

  if (enabled != on) {
    enabled = on;
    this->setBrightness(on ? this->getSavedBrightness() : 0);

    if (on) {
      this->printAllInfo(true);
    } else {
      tftManager.clear();
    }
  }

  this->broadcastState();
}

void ClockManager::applyLightBrightness(uint8_t brightness) {
  if (!enabled) {
    this->applyLightState(true);
  }

  this->setBrightness(this->int8ToPwm(brightness));
  this->saveCurrentBrightness();
  led.setBrightness(brightness);
  led.setCurrentBrightness(brightness);

  this->broadcastState();
}

void ClockManager::applyLightColor(HALight::RGBColor color) {
  if (!enabled) {
    this->applyLightState(true);
  }

  this->setTimeColor(rgb24bitTo16bit(color.red, color.green, color.blue));
  this->saveCurrentTimeColor();
  led.setRGBColor(color);
  led.setCurrentRGBColor(color);

  this->printTime(true);
  this->printSeconds(true);

  this->broadcastState();
}

String ClockManager::getLightJson() {
  const HALight::RGBColor& color = led.getCurrentRGBColor();
  char hex[8];
  snprintf(hex, sizeof(hex), "#%02x%02x%02x", color.red, color.green, color.blue);

  JsonDocument doc;
  doc["on"] = enabled;
  doc["brightness"] = led.getCurrentBrightness();
  doc["color"] = hex;

  String json;
  serializeJson(doc, json);
  return json;
}

// Pushes the current state to every open web interface, so changes made from
// Home Assistant (or another browser) show up without reloading.
void ClockManager::broadcastState() {
  if (!webServer.ws.count()) {
    return;
  }

  webServer.ws.textAll("{\"type\":\"state\",\"light\":" + this->getLightJson() +
    ",\"settings\":" + this->getSettingsJson() + "}");
}

String ClockManager::getSettingsJson() {
  return this->getSettingsJson(this->settings);
}

String ClockManager::getSettingsJson(const DisplaySettings& settings) {
  JsonDocument doc;
  settings.toJson(doc.to<JsonObject>());
  // Read-only: the unit Home Assistant sends the temperature in, which the thresholds use.
  doc["temperature"]["unit"] = temperatureUnit;

  String json;
  serializeJson(doc, json);
  return json;
}

int ClockManager::pwmToInt8(int value) {
  DEBUG_WS_LOG("{\"type\":\"log\",\"value\":" + String((unsigned int)((value * 255) / PWM_RANGE)) + ", \"kind\": \"pwmToPercentage\"}");
  return (unsigned int)((value * 255) / PWM_RANGE);
}

int ClockManager::int8ToPwm(int value) {
  DEBUG_WS_LOG("{\"type\":\"log\",\"message\":\"value: " + String(value) + ", pwm: " + String((int)(PWM_RANGE * value / 255)) + "\", \"kind\": \"percentageToPwm\"}");
  if (value < 20) {
    return value * 2;
  }
  return (int)(PWM_RANGE * value / 255);
}