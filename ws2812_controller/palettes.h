#pragma once
#include <FastLED.h>

// Fireplace palette (warm, no white)
// Палитра камина (тёплая, без белого)
extern CRGBPalette16 fireplacePalette;

// Heatmap palette (for fire effect)
// Палитра heatmap (для эффекта огня)
extern CRGBPalette16 heatmapPalette;

// Initialize all palettes
// Инициализация всех палитр
void initPalettes();