#pragma once

// LED strip configuration
// Настройки светодиодной ленты
#define LED_PIN      14
#define NUM_LEDS     58
#define LED_TYPE     WS2812B
#define COLOR_ORDER  GRB

// Minimum and maximum number of LEDs allowed from web UI
// Минимальное и максимальное количество светодиодов из веб-интерфейса
#define LEDS_MIN     1
#define LEDS_MAX     300

// Number of effects
// Количество эффектов
#define NUM_EFFECTS  11

// Access point for WiFi setup
// Точка доступа для настройки WiFi
#define AP_SSID     "LED-Control"
#define AP_PASSWORD "12345678"

// EEPROM configuration
// Настройки EEPROM
#define EEPROM_SIZE  1024
#define EEPROM_MAGIC 0x4C454432

// Maximum number of saved WiFi networks
// Максимальное количество сохранённых WiFi сетей
#define MAX_WIFI_NETWORKS 5

// Autosave settings after N minutes of inactivity
// Автосохранение настроек через N минут бездействия
#define SETTINGS_SAVE_MIN 2

// Save language after N minutes of usage
// Сохранение языка через N минут использования
#define LANG_SAVE_MIN 2

// Convert minutes to milliseconds
// Перевести минуты в миллисекунды
#define MIN_TO_MS(m) ((uint32_t)(m) * 60UL * 1000UL)

#define AUTOSAVE_MS   MIN_TO_MS(SETTINGS_SAVE_MIN)
#define LANG_SAVE_MS  MIN_TO_MS(LANG_SAVE_MIN)

// Languages
// Языки
#define LANG_EN 0
#define LANG_RU 1

// Default static IP last octet
// Последний октет статичного IP по умолчанию
#define STATIC_IP_DEFAULT_OCTET 125