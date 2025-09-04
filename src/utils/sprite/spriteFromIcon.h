#ifndef SPRITE_FROM_ICON_H
#define SPRITE_FROM_ICON_H

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "Globals.h"

TFT_eSprite spriteFromIcon(uint16_t *icon, int16_t w, int16_t h, uint16_t color) {
  TFT_eSprite spr = TFT_eSprite(&tftManager._tft);
  spr.setColorDepth(4);
  spr.createSprite(w, h);
  spr.pushImage(0, 0, w, h, icon);
  uint16_t cmap[4] = {TFT_BLACK, TFT_BLACK, TFT_BLACK, color};
  spr.createPalette(cmap, 4);
  return spr;
}

#endif