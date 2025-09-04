#include "utils/rgb/16bitTo24bit.h"

uint8_t* rgb16bitTo24bit(uint16_t color) {
  uint8_t* color24bit = (uint8_t*)malloc(3);
  color24bit[0] = (color >> 8) & 0xFF;
  color24bit[1] = (color >> 3) & 0xFF;
  color24bit[2] = (color << 3) & 0xFF;
  return color24bit;
}