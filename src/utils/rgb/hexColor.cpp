#include "utils/rgb/hexColor.h"
#include "utils/rgb/24bitTo16bit.h"

bool parseHexColor(const char* hex, uint16_t& out) {
  if (!hex || strlen(hex) != 7 || hex[0] != '#') {
    return false;
  }
  for (int i = 1; i < 7; i++) {
    if (!isxdigit(hex[i])) {
      return false;
    }
  }

  uint32_t rgb = strtoul(hex + 1, nullptr, 16);
  out = rgb24bitTo16bit((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
  return true;
}

void formatHexColor(uint16_t color, char* out) {
  uint8_t r = (color >> 11) & 0x1F;
  uint8_t g = (color >> 5) & 0x3F;
  uint8_t b = color & 0x1F;
  snprintf(out, 8, "#%02x%02x%02x", (r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2));
}
