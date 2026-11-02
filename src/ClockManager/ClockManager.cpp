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
#include "utils/rgb/16bitTo24bit.h"
#include "utils/rgb/darkenColor.h"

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
int colonX = 123;
int colonY = timeY;

bool enabled = true;

int temperature = 99;
int weatherCode = -1;
char dayOrNight = ' ';

String ledName = String(HASS_DEVICE_NAME) + "_led";
HALight led(ledName.c_str(), HALight::BrightnessFeature | HALight::RGBFeature);

String blinkColonName = String(HASS_DEVICE_NAME) + "_blink_colon";
HASwitch blinkColon(blinkColonName.c_str());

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
    
    if (!this->shouldBlinkColon) {
      this->addToQueue("printColon");
    }

    request->send(201);
  });

  dataFilesManager.begin();

  this->setBrightness(this->getSavedBrightness());
  this->setTimeColor(this->getSavedTimeColor());
  this->setShouldBlinkColon(this->getSavedShouldBlinkColon());
  
  led.setName("Luz Relógio");  // optional
  led.setIcon("mdi:clock-digital");
  led.setCurrentState(true);
  led.setCurrentBrightness(pwmToInt8(this->brightness));
  uint8_t* color24bit = rgb16bitTo24bit(this->timeColor);
  led.setCurrentRGBColor(HALight::RGBColor(color24bit[0], color24bit[1], color24bit[2]));

  led.onStateCommand([this](bool state, HALight* sender) {
    sender->setState(state);

    if (enabled == state) {
      return;
    }

    this->setBrightness(state ? this->getSavedBrightness() : 0);
    enabled = state;

    if (!state) {
      tftManager.clear();
    } else {
      this->printAllInfo(true);
    }
  });

  // 0 - 255
  led.onBrightnessCommand([this](uint8_t brightness, HALight* sender) {
    int newBrightness = this->int8ToPwm(brightness);
    this->setBrightness(newBrightness);
    this->saveCurrentBrightness();
    sender->setBrightness(brightness);
  });

  led.onRGBColorCommand([this](HALight::RGBColor color, HALight* sender) {
    int16_t color16bit = rgb24bitTo16bit(color.red, color.green, color.blue);
    this->setTimeColor(color16bit);
    this->saveCurrentTimeColor();
    sender->setRGBColor(color);

    this->printTime(true);
    this->printSeconds(true);
  });

  blinkColon.setName("Piscar ':'");  // optional
  blinkColon.setCurrentState(true);

  blinkColon.onCommand([this](bool state, HASwitch* sender) {
    sender->setState(state);

    if (this->shouldBlinkColon == state) {
      return;
    }

    this->setShouldBlinkColon(state);
    this->saveShouldBlinkColon();

    this->printAllInfo(true);
  });
  
  #ifdef SECRET_MQTT_TOPIC_WEATHER_TEMPERATURE
  #ifdef SECRET_MQTT_TOPIC_WEATHER_CODE
  hassManager.mqtt.onConnected([this]() {
    hassManager.mqtt.subscribe(SECRET_MQTT_TOPIC_WEATHER_TEMPERATURE);
    hassManager.mqtt.subscribe(SECRET_MQTT_TOPIC_WEATHER_CODE);
  });
  hassManager.mqtt.onMessage([](const char* topic, const uint8_t* payloadBuffer, uint16_t length) {
    String topicStr = String(topic);
    if (topicStr.equals(SECRET_MQTT_TOPIC_WEATHER_TEMPERATURE)) {
      const HANumeric& number = HANumeric::fromStr(payloadBuffer, length);
      if (!number.isUInt16()) {
        return;
      }
      temperature = number.toUInt16();
      return;
    }

    if (topicStr.equals(SECRET_MQTT_TOPIC_WEATHER_CODE)) {
      char payload[length + 1];
      memcpy(payload, payloadBuffer, length);
      payload[length] = '\0';
      String payloadStr = String(payload); // Ex: 800n
      
      // Separate the number and character
      String numStr = payloadStr.substring(0, payloadStr.length() - 1);  // Extract the number part (everything except the last character)
      dayOrNight = payloadStr.charAt(payloadStr.length() - 1);  // Get the last character (night/day indicator)
      weatherCode = numStr.toInt();
    }
  });
  #endif
  #endif

  timeClient.begin();

  tftManager._tft.setTextWrap(false, false);
  tftManager._tft.setTextDatum(TL_DATUM);
  tftManager.clear();
}

void ClockManager::loop() {
  timeClient.update();

  if (!enabled) {
    return;
  }
  
  if (queue.size() > 0) {
    String action = queue[0]["action"];

    if (action == "printAllInfo") {
      this->printAllInfo(true);
    }
    if (action == "printSeconds") {
      this->printSeconds(true);
    }
    if (action == "printTime") {
      this->printTime(true);
    }
    if (action == "printColon") {
      tftManager._tft.setTextColor(this->timeColor, TFT_BLACK, true);

      tftManager.setFontSize(4);

      tftManager._tft.setCursor(colonX, colonY);
      tftManager._tft.print(":");
    }

    queue.remove(0);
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
  
  tftManager._tft.setTextColor(this->timeColor, TFT_BLACK, true);
  tftManager.setFontSize(3);
  
  tftManager._tft.setCursor(230, secondsY);
  tftManager._tft.print(currentSecond < 10 ? "0" : "");
  tftManager._tft.print(currentSecond);

  if (shouldBlinkColon) {
    tftManager.setFontSize(4);
    tftManager._tft.setCursor(colonX, colonY);
    tftManager._tft.setTextColor(currentSecond % 2 == 0 ? this->shadedTimeColor : this->timeColor, TFT_BLACK, true);
    tftManager._tft.print(":");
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
  if (shouldBlinkColon) {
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
  tftManager._tft.setTextColor(TFT_YELLOW, TFT_BLACK, true);
  tftManager._tft.drawString(dow_matrix[weekday(epochTime) - 1], 0, 0);
  tftManager._tft.setTextDatum(TR_DATUM);
  tftManager._tft.drawString(lastDate, tftManager._tft.width(), 0);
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

    // Group 7xx: Atmosphere
    // TO DO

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

    default:
      return "";
  }
}

int lastTemperature = temperature;
int lastWeatherCode = weatherCode;
char lastDayOrNight = dayOrNight;

const int weatherIconSize = 60;

void ClockManager::printWeather(bool force) {
  if ((temperature == lastTemperature && weatherCode == lastWeatherCode && dayOrNight == lastDayOrNight && !force) || temperature == 99 || weatherCode == -1) {
    return;
  }

  lastTemperature = temperature;
  lastWeatherCode = weatherCode;
  lastDayOrNight = dayOrNight;

  tftManager.setFontSize(3);
  tftManager._tft.setTextColor(temperature > 28 ? 0x9883 : temperature > 19 ? 0xCC26 : 0x1334, TFT_BLACK, true);
  tftManager._tft.setCursor(0, secondsY);
  tftManager._tft.print(temperature);
  tftManager.setFontSize(1);
  tftManager._tft.print("o"); 

  int iconId = parseWeatherCodeToIconId();
  DEBUG_WS_LOG("{\"type\":\"log\",\"message\":\"" + String(iconId) + "\"}");
  
  if (iconId == 0) {
    tftManager._tft.setCursor(0, tftManager._tft.height() - tftManager._tft.fontHeight());
    tftManager._tft.print(weatherCode);
    tftManager._tft.print("?");

    return;
  }

  tftManager.unloadFont();

  const char* iconFilename = parseIconIdToFilename(iconId);
  char iconPath[50];
  snprintf(iconPath, sizeof(iconPath), "/assets/images/%s.bmp", iconFilename);
  
  drawBmp(tftManager._tft, iconPath, tftManager._tft.getCursorX() + 10, secondsY);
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

void ClockManager::setShouldBlinkColon(bool value) {
  this->shouldBlinkColon = value;
}

void ClockManager::saveShouldBlinkColon() {
  dataFilesManager.save("clock/shouldBlinkColon", String((int)this->shouldBlinkColon));
}

bool ClockManager::getSavedShouldBlinkColon() {
  String timeColorStr = dataFilesManager.load("clock/shouldBlinkColon");

  if (timeColorStr.length()) {
    return !!timeColorStr.toInt();
  }
  
  return true;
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