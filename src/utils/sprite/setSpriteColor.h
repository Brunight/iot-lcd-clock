#ifndef SET_SPRITE_COLOR_H
#define SET_SPRITE_COLOR_H

#include <TFT_eSPI.h>

void setSpriteColor(TFT_eSprite &spr, uint16_t color) {
  // uint16_t cmap[4] = {TFT_BLACK, TFT_BLACK, TFT_BLACK, color};
  // spr.createPalette(cmap, 4);
  
  // uint16_t cmap[8] = {TFT_BLACK, TFT_BLACK, TFT_BLACK, color, color, color, color, color};
  // spr.createPalette(cmap, 8);

  
  uint16_t cmap[16] = {TFT_BLACK, TFT_BLACK, TFT_BLACK, color, color, color, color, color, color, color, color, color, color, color, color, color};
  spr.createPalette(cmap, 16);
}

// void setSpriteColor(TFT_eSprite &spr, uint16_t color) {
//   uint16_t cmap[4] = {TFT_BLACK, TFT_BLACK, TFT_BLACK, color};
//   spr.createPalette(cmap, 4);
// }

#endif