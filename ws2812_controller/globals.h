#pragma once
#include <FastLED.h>
#include <ESP8266WebServer.h>
#include "config.h"

// Global LED array and HTTP server
// Глобальный массив светодиодов и HTTP-сервер
extern CRGB leds[LEDS_MAX];
extern ESP8266WebServer server;

// Current number of LEDs in use (default NUM_LEDS, editable from web)
// Текущее количество светодиодов (по умолчанию NUM_LEDS, меняется с сайта)
extern uint16_t numLeds;

// Current effect index
// Индекс текущего эффекта
extern uint8_t currentEffect;

// Current color in RGB
// Текущий цвет в RGB
extern uint8_t currentR, currentG, currentB;

// Current color in HSV
// Текущий цвет в HSV
extern uint8_t hue;
extern uint8_t sat;
extern uint8_t val;

// Effect settings
// Настройки эффектов
extern uint8_t speed;
extern uint8_t direction;
extern uint8_t scale;
extern uint8_t saturation;
extern uint8_t fadePercent;   // 0..100 percent of strip length
extern uint8_t paletteIndex;
extern uint8_t colorMode;

// Palette brightness (0..255), used only in palette mode
// Яркость палитры (0..255), используется только в режиме палитры
extern uint8_t paletteBrightness;

// Selected language (0 = EN, 1 = RU)
// Выбранный язык (0 = EN, 1 = RU)
extern uint8_t language;

// Language save timer
// Таймер сохранения языка
extern uint32_t langChangeMs;
extern bool langDirty;

// Static IP last octet (default 125, editable from web)
// Последний октет статичного IP (по умолчанию 125, меняется с сайта)
extern uint8_t staticIpLastOctet;

// Index of last successfully connected WiFi network
// Индекс последней успешно подключённой WiFi сети
extern uint8_t lastWifiIndex;

// Palettes
// Палитры
extern CRGBPalette16 currentPalette;
extern CRGBPalette16 palettes[7];

// Frame timing
// Тайминг кадров
extern uint32_t lastFrameMs;
extern uint16_t paletteShift;

// Settings autosave timer
// Таймер автосохранения настроек
extern uint32_t lastChangeMs;
extern bool settingsDirty;

// Effect metadata
// Метаданные эффектов
struct EffectMeta {
  const char* nameEn;
  const char* nameRu;
  bool usesColor;
  bool usesPalette;
  bool usesSpeed;
  bool usesScale;
  bool usesFade;
  bool usesDir;
};

extern const EffectMeta effectMeta[NUM_EFFECTS];