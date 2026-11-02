#include "TftManager.h"

#include "SPI.h"
#include "TFT_eSPI.h"

// Font files are stored in Flash FS
#include <FS.h>
#include <LittleFS.h>
#define FlashFS LittleFS

TftManager::TftManager() {
  // Constructor

  this->activeFontSize = 0;
  this->brightness = PWM_RANGE;
}

#define FONT_1 "assets/fonts/FiraCode_Medium12"
#define FONT_2 "assets/fonts/FiraCode_Medium18"
#define FONT_3 "assets/fonts/FiraCode_Medium36"
#define FONT_4 "assets/fonts/FiraCode_Medium54"

void TftManager::setup() {
  #ifdef ESP32
  const int PWM_CHANNEL = 0;       // PWM channel (0-15 available)
  // PWM_FREQUENCY and PWM_RESOLUTION are defined in TftManager.h
  ledcSetup(PWM_CHANNEL, PWM_FREQUENCY, PWM_RESOLUTION);
  ledcAttachPin(TFT_LED_PIN, PWM_CHANNEL);
  ledcWrite(PWM_CHANNEL, this->brightness >> PWM_HW_SHIFT);
  #elif defined(ESP8266)
  analogWriteRange(PWM_RANGE);
  analogWrite(TFT_LED_PIN, this->brightness);
  #endif

  _tft.begin();
  _tft.setRotation(TFT_INITIAL_ROTATION);
  _tft.fillScreen(TFT_BLACK);

  _tft.setTextColor(TFT_WHITE, TFT_BLACK);
}

void TftManager::loop() {
  
}

void TftManager::setFontSize(int fontSize) {
  if (fontSize == activeFontSize) {
    return;
  }
  if (fontSize != 0) {
    _tft.unloadFont();
  }

  switch (fontSize) {
    case 1:
      _tft.loadFont(FONT_1, LittleFS);
      break;
    case 2:
      _tft.loadFont(FONT_2, LittleFS);
      break;
    case 3:
      _tft.loadFont(FONT_3, LittleFS);
      break;
    case 4:
      _tft.loadFont(FONT_4, LittleFS);
      break;
    default:
      _tft.loadFont(FONT_1, LittleFS);
      break;
  }
}

void TftManager::unloadFont() {
  this->activeFontSize = 0;
  _tft.unloadFont();
}

void TftManager::clear() {
  _tft.fillScreen(TFT_BLACK);
}

void TftManager::setBrightness(int brightness) {
  this->brightness = brightness;
  #ifdef ESP32
  ledcWrite(0, brightness >> PWM_HW_SHIFT);
  #elif defined(ESP8266)
  analogWrite(TFT_LED_PIN, brightness);
  #endif
}
