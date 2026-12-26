#pragma once
#include <FastLED.h>

// Apply direction
// Применить направление
int dirIdx(int i);

// Reflect position from edges
// Отразить позицию от краёв
int reflectPos(uint32_t step, int n);

// Static color from HSV
// Статичный цвет из HSV
CRGB staticColor(uint8_t brightness = 255);

// Palette color at position
// Цвет палитры по позиции
CRGB paletteColor(uint16_t pos, uint16_t shift, uint8_t brightness = 255);

// Color at position depending on colorMode
// Цвет по позиции в зависимости от colorMode
CRGB modeColorAt(uint16_t pos, uint16_t shift, uint8_t brightness = 255);

// Convert fade percent to fadeToBlackBy value
// Перевести процент шлейфа в значение для fadeToBlackBy
uint8_t fadeValue();