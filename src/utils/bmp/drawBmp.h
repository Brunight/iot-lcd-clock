#include "Arduino.h"
#include "LittleFS.h"
#include "TFT_eSPI.h"


void drawBmp(TFT_eSPI tft, const char *filename, int16_t x, int16_t y);
// These read 16- and 32-bit types from the SD card file.
// BMP data is stored little-endian, Arduino is little-endian too.
// May need to reverse subscript order if porting elsewhere.

uint16_t read16(fs::File &f);

uint32_t read32(fs::File &f);

