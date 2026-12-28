#include "globals.h"

// Global LED array and HTTP server
// Глобальный массив светодиодов и HTTP-сервер
CRGB leds[LEDS_MAX];
ESP8266WebServer server(80);

// Current number of LEDs (default from config.h)
// Текущее количество светодиодов (по умолчанию из config.h)
uint16_t numLeds = NUM_LEDS;

// Current effect index
// Индекс текущего эффекта
uint8_t currentEffect = 0;

// Current color in RGB
// Текущий цвет в RGB
uint8_t currentR = 255, currentG = 0, currentB = 0;

// Current color in HSV
// Текущий цвет в HSV
uint8_t hue = 0;
uint8_t sat = 255;
uint8_t val = 255;

// Effect settings
// Настройки эффектов
uint8_t speed = 100;
uint8_t direction = 0;
uint8_t scale = 10;
uint8_t saturation = 255;
uint8_t fadePercent = 50;
uint8_t paletteIndex = 0;
uint8_t colorMode = 0;

// Palette brightness (0..255), used only in palette mode
// Яркость палитры (0..255), используется только в режиме палитры
uint8_t paletteBrightness = 255;

// Selected language (0 = EN, 1 = RU)
// Выбранный язык (0 = EN, 1 = RU)
uint8_t language = LANG_EN;

// Language save timer
// Таймер сохранения языка
uint32_t langChangeMs = 0;
bool langDirty = false;

// Static IP last octet (default 125)
// Последний октет статичного IP (по умолчанию 125)
uint8_t staticIpLastOctet = STATIC_IP_DEFAULT_OCTET;

// Index of last successfully connected WiFi network
// Индекс последней успешно подключённой WiFi сети
uint8_t lastWifiIndex = 0;

// Palettes
// Палитры
CRGBPalette16 currentPalette;
CRGBPalette16 palettes[7];

// Frame timing
// Тайминг кадров
uint32_t lastFrameMs = 0;
uint16_t paletteShift = 0;

// Settings autosave timer
// Таймер автосохранения настроек
uint32_t lastChangeMs = 0;
bool settingsDirty = false;

// Effect metadata: name (EN / RU) and which settings each effect uses
// Метаданные эффектов: имя (EN / RU) и какие настройки использует эффект
const EffectMeta effectMeta[NUM_EFFECTS] = {
  { "Color",         "Цвет",            true,  true,  true,  false, false, false },
  { "Cyclone",       "Циклон",          true,  true,  true,  false, true,  true  },
  { "Breath",        "Дыхание",         true,  true,  true,  false, false, false },
  { "Wave",          "Волна",           true,  true,  true,  true,  false, true  },
  { "Center Pulse",  "Пульс от центра", true,  true,  true,  true,  false, false },
  { "Color Wave",    "Волна цвета",     true,  true,  true,  true,  false, true  },
  { "Spectrum",      "Спектр",          true,  true,  true,  true,  false, true  },
  { "Fire",          "Огонь",           false, false, true,  true,  false, true  },
  { "Matrix",        "Матрица",         true,  true,  true,  true,  true,  true  },
  { "Plasma",        "Плазма",          true,  true,  true,  true,  false, false },
  { "Fireflies",     "Светлячки",       true,  true,  true,  true,  true,  false },
};