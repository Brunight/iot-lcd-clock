#include "utils/rgb/24bitTo16bit.h"

uint16_t rgb24bitTo16bit(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}