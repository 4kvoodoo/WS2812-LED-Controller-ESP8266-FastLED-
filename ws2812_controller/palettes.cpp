#include "palettes.h"
#include "globals.h"

// Warm fireplace palette: dark red -> red -> orange -> amber
// Тёплая палитра камина: тёмно-красный -> красный -> оранжевый -> янтарный
CRGBPalette16 fireplacePalette(
  CRGB(20, 0, 0), CRGB(80, 0, 0), CRGB(150, 10, 0), CRGB(220, 40, 0),
  CRGB(255, 90, 0), CRGB(255, 140, 10), CRGB(255, 190, 40), CRGB(200, 60, 0),
  CRGB(120, 10, 0), CRGB(60, 0, 0), CRGB(30, 0, 0), CRGB(90, 5, 0),
  CRGB(170, 30, 0), CRGB(240, 100, 10), CRGB(255, 160, 30), CRGB(180, 40, 0)
);

// Fire palette without white / green
// Палитра огня без белого и зелёного
CRGBPalette16 heatmapPalette(
  CRGB(0,   0,   0),
  CRGB(40,  0,   0),
  CRGB(90,  0,   0),
  CRGB(150, 5,   0),
  CRGB(220, 20,  0),
  CRGB(255, 60,  0),
  CRGB(255, 110, 0),
  CRGB(255, 150, 10),
  CRGB(255, 180, 20),
  CRGB(255, 200, 40),
  CRGB(220, 140, 20),
  CRGB(170, 80,  10),
  CRGB(120, 40,  0),
  CRGB(80,  20,  0),
  CRGB(40,  10,  0),
  CRGB(10,  0,   0)
);

void initPalettes() {
  palettes[0] = RainbowColors_p;
  palettes[1] = RainbowStripeColors_p;
  palettes[2] = CloudColors_p;
  palettes[3] = PartyColors_p;
  palettes[4] = LavaColors_p;
  palettes[5] = OceanColors_p;
  palettes[6] = fireplacePalette;
  currentPalette = palettes[paletteIndex];
}