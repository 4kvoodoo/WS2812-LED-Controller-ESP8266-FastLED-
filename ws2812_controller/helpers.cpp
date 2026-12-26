#include "helpers.h"
#include "globals.h"

// Direction index
// Индекс с учётом направления
int dirIdx(int i) {
  return direction ? (numLeds - 1 - i) : i;
}

// Triangular reflection 0..N-1..0
// Треугольное отражение 0..N-1..0
int reflectPos(uint32_t step, int n) {
  int m = step % (2 * n - 2);
  return (m < n) ? m : (2 * n - 2 - m);
}

// Convert HSV to RGB with brightness scaling
// Преобразование HSV в RGB с масштабированием яркости
CRGB staticColor(uint8_t brightness) {
  uint16_t v = (uint16_t)val * brightness / 255;
  CHSV hsv(hue, sat, v);
  CRGB out;
  hsv2rgb_rainbow(hsv, out);
  return out;
}

// Get color from palette at position, scaled by paletteBrightness
// Получить цвет из палитры по позиции, с учётом paletteBrightness
CRGB paletteColor(uint16_t pos, uint16_t shift, uint8_t brightness) {
  uint8_t idx = (uint8_t)((shift + pos) & 0xFF);
  uint16_t b = (uint16_t)brightness * paletteBrightness / 255;
  return ColorFromPalette(currentPalette, idx, b, LINEARBLEND);
}

// Get color at position depending on colorMode
// Получить цвет по позиции в зависимости от colorMode
CRGB modeColorAt(uint16_t pos, uint16_t shift, uint8_t brightness) {
  if (colorMode == 1) return paletteColor(pos, shift, brightness);
  return staticColor(brightness);
}

// Convert fade percent (0..100) to fadeToBlackBy value.
// 100% = full strip tail (slow fade, small value)
// 0% = 1-3 pixels tail (fast fade, large value)
// Перевести процент шлейфа (0..100) в значение для fadeToBlackBy.
// 100% = шлейф на всю ленту (медленное затухание, маленькое значение)
// 0% = шлейф 1-3 пикселя (быстрое затухание, большое значение)
uint8_t fadeValue() {
  return (uint8_t)map(fadePercent, 0, 100, 255, 10);
}