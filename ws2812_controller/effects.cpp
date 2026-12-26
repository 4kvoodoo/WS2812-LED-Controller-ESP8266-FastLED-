#include "effects.h"
#include "helpers.h"
#include "globals.h"
#include "palettes.h"

// Time-based step helper (speed scaled)
// Вспомогательный шаг с учётом времени и скорости
static float step(float basePerSecond, float dtMs) {
  return basePerSecond * (dtMs / 1000.0f) * (speed / 100.0f);
}

// 0: Color - solid fill from HSV or palette
// 0: Цвет - заливка из HSV или палитры
void effectSolid(float dtMs) {
  static float base = 0;
  base += step(30.0f, dtMs);
  uint16_t shift = (uint16_t)base;
  for (int i = 0; i < numLeds; i++) {
    leds[i] = modeColorAt(i, shift, 255);
  }
}

// 1: Cyclone - moving dot with fade tail
// 1: Циклон - бегущая точка со шлейфом
void effectPendulum(float dtMs) {
  fadeToBlackBy(leds, numLeds, fadeValue());
  static float pos = 0;
  pos += step(60.0f, dtMs);
  int p = reflectPos((uint32_t)pos, numLeds);
  leds[dirIdx(p)] = modeColorAt(p, paletteShift, 255);
}

// 2: Breath - smooth linear brightness change
// 2: Дыхание - плавное линейное изменение яркости
void effectBreath(float dtMs) {
  static float bright = 0;
  static int dir = 1;
  bright += dir * 150.0f * (dtMs / 1000.0f) * (speed / 100.0f);
  if (bright > 255) { bright = 255; dir = -1; }
  if (bright < 0)   { bright = 0;   dir = 1; }

  uint8_t b = (uint8_t)bright;
  for (int i = 0; i < numLeds; i++) {
    leds[i] = modeColorAt(i, paletteShift, b);
  }
}

// 3: Wave - sine brightness wave
// 3: Волна - синусоидальная волна яркости
void effectWave(float dtMs) {
  static float t = 0;
  t += step(200.0f, dtMs);
  for (int i = 0; i < numLeds; i++) {
    uint8_t v = sin8((uint16_t)t + i * scale);
    leds[dirIdx(i)] = modeColorAt(i, paletteShift, v);
  }
}

// 4: Center pulse - wave from center
// 4: Пульс от центра - волна от середины
void effectCenterPulse(float dtMs) {
  static float t = 0;
  t += step(200.0f, dtMs);
  int center = numLeds / 2;
  for (int i = 0; i < numLeds; i++) {
    int dist = abs(i - center);
    uint8_t v = sin8((uint16_t)t - dist * scale);
    leds[i] = modeColorAt(i, paletteShift, v);
  }
}

// 5: Color wave - hue wave along the strip
// 5: Волна цвета - волна оттенка вдоль ленты
void effectColorWave(float dtMs) {
  static float t = 0;
  static float hueShift = 0;
  t += step(120.0f, dtMs);
  hueShift += step(30.0f, dtMs);
  uint16_t base = (uint16_t)hueShift;
  for (int i = 0; i < numLeds; i++) {
    int16_t w = sin8((uint16_t)t + i * scale) - 128;
    uint16_t idx = (uint16_t)(i * 4 + w * 2 + base);
    if (colorMode == 1) {
      leds[dirIdx(i)] = ColorFromPalette(currentPalette, (uint8_t)(idx & 0xFF), 255, LINEARBLEND);
    } else {
      uint8_t h = (uint8_t)(idx & 0xFF);
      leds[dirIdx(i)] = CHSV(h, sat == 0 ? 1 : sat, val);
    }
  }
}

// 6: Spectrum - segments of palette / rainbow
// 6: Спектр - сегменты палитры / радуги
void effectSpectrum(float dtMs) {
  static float shift = 0;
  shift += step(30.0f, dtMs);
  uint16_t sh = (uint16_t)shift;

  int segs = scale;
  if (segs < 1) segs = 1;

  for (int i = 0; i < numLeds; i++) {
    float f = (float)i * segs / numLeds;
    uint16_t idx = (uint16_t)((int)(f * 256.0f) + sh);
    if (colorMode == 1) {
      leds[dirIdx(i)] = ColorFromPalette(currentPalette, (uint8_t)(idx & 0xFF), 255, LINEARBLEND);
    } else {
      uint8_t h = (uint8_t)(idx & 0xFF);
      leds[dirIdx(i)] = CHSV(h, sat == 0 ? 1 : sat, val);
    }
  }
}

// 7: Fire - noise-based fire
// 7: Огонь - огонь на основе шума
void effectFire(float dtMs) {
  static float counter = 0;
  counter += step(333.0f, dtMs);
  for (int i = 0; i < numLeds; i++) {
    uint8_t n = inoise8(i * scale * 2.5f, (uint16_t)counter);
    CRGB c = ColorFromPalette(heatmapPalette, n, 255, LINEARBLEND);
    leds[dirIdx(i)] = c;
  }
}

// 8: Matrix - random falling drops
// 8: Матрица - случайные падающие капли
void effectMatrix(float dtMs) {
  fadeToBlackBy(leds, numLeds, fadeValue());
  float p = step(8.0f, dtMs);
  if (random(0, 1000) < p * 1000.0f) {
    int idx = random16(numLeds);
    leds[idx] = modeColorAt(idx, paletteShift + random8(), 255);
  }
}

// 9: Plasma - sum of sines
// 9: Плазма - сумма синусов
void effectPlasma(float dtMs) {
  static float t = 0;
  t += step(100.0f, dtMs);
  for (int i = 0; i < numLeds; i++) {
    uint8_t v1 = sin8((uint16_t)t + i * scale);
    uint8_t v2 = sin8((uint16_t)t * 2 + i * scale * 2);
    uint8_t v = (v1 + v2) >> 1;
    if (colorMode == 1) {
      leds[dirIdx(i)] = ColorFromPalette(currentPalette, v, 255, LINEARBLEND);
    } else {
      leds[dirIdx(i)] = CHSV(v, sat == 0 ? 1 : sat, val);
    }
  }
}

// 10: Fireflies - wandering dots
// 10: Светлячки - блуждающие точки
void effectFireflies(float dtMs) {
  fadeToBlackBy(leds, numLeds, fadeValue());
  static float phase = 0;
  phase += step(50.0f, dtMs);
  int count = max(1, (int)(scale / 5));
  for (int k = 0; k < count; k++) {
    int pos = (int)(sin8((uint16_t)(phase + k * 37)) * numLeds / 256.0f);
    if (pos < 0) pos = 0;
    if (pos >= numLeds) pos = numLeds - 1;
    leds[dirIdx(pos)] = modeColorAt(pos, paletteShift + k * 40, 255);
  }
}