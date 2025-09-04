#include "utils/rgb/darkenColor.h"

uint16_t darkenColor(uint16_t color, int percentage) {
  // Extract RGB components from 16-bit color
  uint8_t r = (color >> 11) & 0x1F;  // 5 bits for red
  uint8_t g = (color >> 5) & 0x3F;   // 6 bits for green  
  uint8_t b = color & 0x1F;          // 5 bits for blue

  // Calculate darkened values
  r = r - (r * percentage / 100);
  g = g - (g * percentage / 100);
  b = b - (b * percentage / 100);

  // Combine back into 16-bit color
  return (r << 11) | (g << 5) | b;
}