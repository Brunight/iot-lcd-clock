#ifndef TFT_MANAGER_H
#define TFT_MANAGER_H

#include <TFT_eSPI.h>

class TftManager { 
public:
  TftManager();

  void setup();
  void loop();
  TFT_eSPI _tft;

  void setFontSize(int fontSize);
  void unloadFont();
  void clear();
  void setBrightness(int brightness);

private:
  int activeFontSize;
  int brightness;
};


#endif