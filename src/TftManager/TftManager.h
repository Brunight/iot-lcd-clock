#ifndef TFT_MANAGER_H
#define TFT_MANAGER_H

#include <TFT_eSPI.h>

#ifdef ESP32
// Backlight PWM. 5 kHz was audible (loudest near 50% duty), so use 25 kHz.
// LEDC runs from an 80 MHz clock, so frequency * 2^bits must be <= 80e6;
// at 25 kHz that allows at most 11 bits (12 bits tops out at ~19.5 kHz).
#define PWM_FREQUENCY 25000
#define PWM_RESOLUTION 11
// Brightness values elsewhere (saved file, Home Assistant mapping) stay on the
// original 12-bit scale; TftManager shifts them down to the hardware resolution.
#define PWM_RANGE 4095
#define PWM_HW_SHIFT (12 - PWM_RESOLUTION)
#elif defined(ESP8266)
#define PWM_RANGE 1023
#endif


// Smooth fonts in LittleFS (data/assets/fonts), selected with setFontSize(1-4).
#define FONT_1 "assets/fonts/FiraCode_Medium12"
#define FONT_2 "assets/fonts/FiraCode_Medium18"
#define FONT_3 "assets/fonts/FiraCode_Medium36"
#define FONT_4 "assets/fonts/FiraCode_Medium54"

class TftManager { 
public:
  TftManager();

  void setup();
  void loop();
  TFT_eSPI _tft;

  // Loads the font unless it is already the active one. Loading reads the font's glyph
  // table from LittleFS, which is slow, so callers should avoid switching fonts often.
  void setFontSize(int fontSize);
  void unloadFont();
  void clear();
  void setBrightness(int brightness);

private:
  int activeFontSize;
  int brightness;
};


#endif