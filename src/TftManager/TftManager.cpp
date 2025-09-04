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
  this->brightness = 1023;
}

#define FONT_1 "assets/fonts/FiraCode_Medium12"
#define FONT_2 "assets/fonts/FiraCode_Medium18"
#define FONT_3 "assets/fonts/FiraCode_Medium36"
#define FONT_4 "assets/fonts/FiraCode_Medium54"

void TftManager::setup() {
  analogWriteRange(1023);
  analogWrite(TFT_LED_PIN, this->brightness);

  _tft.begin();
  _tft.setRotation(1);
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
  analogWrite(TFT_LED_PIN, brightness);
}
