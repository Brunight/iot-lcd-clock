#ifndef RGB_HEX_COLOR_H
#define RGB_HEX_COLOR_H

#include <Arduino.h>

// Parses "#rrggbb" into RGB565. Returns false (and leaves `out` alone) if the string is not in that form.
bool parseHexColor(const char* hex, uint16_t& out);

// Formats RGB565 as "#rrggbb", replicating the high bits so 0xFFFF becomes #ffffff.
// `out` must hold at least 8 chars. Parsing the result gives back the same RGB565 value.
void formatHexColor(uint16_t color, char* out);

#endif
