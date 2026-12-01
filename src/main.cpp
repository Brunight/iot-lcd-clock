#include <Arduino.h>
#include "LittleFS.h"
#include "TFT_eSPI.h"
#include <assert.h>
#include <ArduinoJson.h>

#ifdef ESP32
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

#include "Globals.h"
#include "OTAManager/OTAManager.h"
#include "assets/icons/wifi.h"
#include "assets/icons/wifi_high.h"
#include "assets/icons/wifi_low.h"
#include "assets/icons/wifi_zero.h"
#include "utils/sprite/setSpriteColor.h"

OTAManager otaManager;

#define LED_PIN 2

// On ESP32, the built-in LED is on when the pin is HIGH
#ifdef ESP32
  #define LED_ON 0x1
  #define LED_OFF 0x0
#elif defined(ESP8266)
  #define LED_ON 0x0
  #define LED_OFF 0x1
#endif

void connectToWifi(const char *ssid, const char *password) {
  Serial.println("");
  Serial.print("Connecting to ");
  Serial.println(ssid);

  #ifdef DISABLE_WIFI_SLEEP
    Serial.println("WARNING: Disabling WiFi sleep mode");
    WiFi.setSleep(false);
  #endif
  
  const int fontHeight = tftManager._tft.fontHeight();
  tftManager._tft.setTextColor(TFT_WHITE, TFT_BLACK);
  // tftManager._tft.setTextDatum(MC_DATUM);
  tftManager._tft.setTextDatum(TC_DATUM);
  tftManager._tft.drawString("Conectando a", 160, 0);
  tftManager._tft.drawString(SECRET_SSID, 160, 240 - fontHeight);

  tftManager.unloadFont();

  int i = 1;

  int size = 128;
  
  TFT_eSprite spr = TFT_eSprite(&tftManager._tft);
  spr.setColorDepth(4);
  spr.createSprite(size, size);
  spr.pushImage(0, 0, size, size, (uint16_t *)icon_wifi_zero);
  setSpriteColor(spr, TFT_DARKCYAN);
  spr.pushSprite(320 / 2 - size / 2, 240 / 2 - size / 2);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(300);

    switch(i % 4) {
      case 0:
        spr.pushImage(0, 0, size, size, (uint16_t *)icon_wifi_zero);
        break;
      case 1:
        spr.pushImage(0, 0, size, size, (uint16_t *)icon_wifi_low);
        break;
      case 2:
        spr.pushImage(0, 0, size, size, (uint16_t *)icon_wifi_high);
        break;
      case 3:
        spr.pushImage(0, 0, size, size, (uint16_t *)icon_wifi);
        break;
    }
    setSpriteColor(spr, TFT_DARKCYAN);
    spr.pushSprite(320 / 2 - size / 2, 240 / 2 - size / 2);

    Serial.print(".");
    i++;
  }

  tftManager.clear();
  spr.pushImage(0, 0, size, size, (uint16_t *)icon_wifi);
  setSpriteColor(spr, TFT_GREEN);
  spr.pushSprite(320 / 2 - size / 2, 240 / 2 - size / 2);
  spr.deleteSprite();

  tftManager.setFontSize(2);
  tftManager._tft.drawString("Conectado!", 160, 0);
  tftManager.setFontSize(1);
  tftManager._tft.drawString("SSID: " + String(ssid), 160, 240 - fontHeight * 2);
  tftManager._tft.drawString("IP: " + WiFi.localIP().toString(), 160, 240 - fontHeight);

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.print(WiFi.localIP());

  // delay(3000);

  // saves the ip address to a file
  Serial.println("");
}

void setupLed() {
  String ledState = settingsStore.load("led");

  if (ledState == "") {
    settingsStore.save("led", "0");
    ledState = "0";
  }

  Serial.println("ledState: " + ledState);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, ledState.toInt() ? LED_ON : LED_OFF);
}

void handleToggleLedState(AsyncWebServerRequest* request, User* user) {
  Serial.println("GET /api/led/toggle");
  Serial.println("Request from user: " + user->username);

  String ledState = settingsStore.load("led");
  bool newLedState = !ledState.toInt();

  settingsStore.save("led", String(newLedState));
  
  digitalWrite(LED_PIN, newLedState ? LED_ON : LED_OFF);

  request->send(200, "application/json", "{\"state\": " + String(newLedState) + "}");
}

void handleGetLedState(AsyncWebServerRequest* request) {
  String ledState = settingsStore.load("led");

  request->send(200, "application/json", "{\"state\": " + ledState + "}");
}

void handleRestart(AsyncWebServerRequest* request) {
  Serial.println("GET /api/restart");
  request->send(201);
  settingsStore.flush();
  delay(500);
  WiFi.disconnect(true);
  delay(500);
  ESP.restart();
}

void setup() {
  #ifdef ESP32
    Serial.begin(9600);
  #elif defined(ESP8266)
    Serial.begin(9600, SERIAL_8N1, SERIAL_TX_ONLY);
  #endif

  while (!Serial) {
    delay(50);
  }

  settingsStore.begin();
  
  tftManager.setup();

  tftManager.setFontSize(1);
  
  setupLed();
  connectToWifi(SECRET_SSID, SECRET_PASSWORD);

  delay(3000);

  hassManager.setup();

  clockManager.begin();
  
  otaManager.begin();

  webServer.on("/api/led/toggle", HTTP_GET, REQUIRE_AUTH, handleToggleLedState);
  webServer.on("/api/led", HTTP_GET, handleGetLedState);
  webServer.on("/api/restart", HTTP_POST, REQUIRE_AUTH, handleRestart);
  // Public, so the interface can show which clock it is talking to before login.
  webServer.on("/api/info", HTTP_GET, [](AsyncWebServerRequest* request) {
    JsonDocument doc;
    doc["name"] = HASS_DEVICE_NAME;
    doc["version"] = FIRMWARE_VERSION;
    String json;
    serializeJson(doc, json);
    request->send(200, "application/json", json);
  });

  hassManager.begin();

  // Must be last
  webServer.begin();
}

void loop() {
  otaManager.loop();
  tftManager.loop();
  clockManager.loop();
  hassManager.loop();
  webServer.loop();
  settingsStore.loop();
}
