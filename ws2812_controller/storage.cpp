#include "storage.h"
#include "globals.h"
#include <EEPROM.h>

// EEPROM layout (1024 bytes)
// Раскладка EEPROM (1024 байта)
#define OFF_MAGIC      0
#define OFF_WIFI_COUNT 4
#define OFF_WIFI_BASE  5
#define WIFI_ENTRY_SIZE 120

#define OFF_EFFECT     610
#define OFF_HUE        611
#define OFF_SAT        612
#define OFF_VAL        613
#define OFF_SPEED      614
#define OFF_DIR        615
#define OFF_SCALE      616
#define OFF_FADE       617
#define OFF_PALETTE    618
#define OFF_CMODE      619
#define OFF_R          620
#define OFF_G          621
#define OFF_B          622
#define OFF_LANG       623
#define OFF_NUMLEDS_LO 624
#define OFF_NUMLEDS_HI 625
#define OFF_STATIC_IP  626
#define OFF_PAL_BRIGHT 627
#define OFF_LAST_WIFI  628

void storageBegin() {
  EEPROM.begin(EEPROM_SIZE);
}

// Read null-terminated string from EEPROM
// Прочитать строку с нулевым окончанием из EEPROM
static void readString(int off, char* buf, int len) {
  for (int i = 0; i < len; i++) {
    buf[i] = EEPROM.read(off + i);
    if (buf[i] == 0) break;
  }
  buf[len - 1] = 0;
}

// Write null-terminated string to EEPROM
// Записать строку с нулевым окончанием в EEPROM
static void writeString(int off, const String& s, int len) {
  for (int i = 0; i < len; i++) {
    EEPROM.write(off + i, i < (int)s.length() ? s[i] : 0);
  }
}

void storageLoad() {
  uint32_t magic = 0;
  EEPROM.get(OFF_MAGIC, magic);
  if (magic != EEPROM_MAGIC) {
    Serial.println("EEPROM: no valid data");
    return;
  }

  currentEffect = EEPROM.read(OFF_EFFECT);
  hue           = EEPROM.read(OFF_HUE);
  sat           = EEPROM.read(OFF_SAT);
  val           = EEPROM.read(OFF_VAL);
  speed         = EEPROM.read(OFF_SPEED);
  direction     = EEPROM.read(OFF_DIR);
  scale         = EEPROM.read(OFF_SCALE);
  fadePercent   = EEPROM.read(OFF_FADE);
  paletteIndex  = EEPROM.read(OFF_PALETTE);
  colorMode     = EEPROM.read(OFF_CMODE);
  currentR      = EEPROM.read(OFF_R);
  currentG      = EEPROM.read(OFF_G);
  currentB      = EEPROM.read(OFF_B);
  language      = EEPROM.read(OFF_LANG);

  uint16_t nl = (uint16_t)EEPROM.read(OFF_NUMLEDS_LO)
              | ((uint16_t)EEPROM.read(OFF_NUMLEDS_HI) << 8);
  if (nl >= LEDS_MIN && nl <= LEDS_MAX) numLeds = nl;

  uint8_t oct = EEPROM.read(OFF_STATIC_IP);
  if (oct >= 1 && oct <= 254) staticIpLastOctet = oct;

  uint8_t pb = EEPROM.read(OFF_PAL_BRIGHT);
  if (pb > 0) paletteBrightness = pb;

  // Read last connected WiFi index
  // Прочитать индекс последней подключённой WiFi сети
  uint8_t lw = EEPROM.read(OFF_LAST_WIFI);
  uint8_t wc = EEPROM.read(OFF_WIFI_COUNT);
  if (wc > MAX_WIFI_NETWORKS) wc = MAX_WIFI_NETWORKS;
  if (lw < wc) lastWifiIndex = lw;
  else lastWifiIndex = 0;

  if (currentEffect >= NUM_EFFECTS) currentEffect = 0;
  if (paletteIndex >= 7) paletteIndex = 0;
  if (colorMode > 1) colorMode = 0;
  if (speed < 1) speed = 1;
  if (speed > 200) speed = 200;
  if (scale < 1) scale = 1;
  if (scale > 50) scale = 50;
  if (fadePercent > 100) fadePercent = 50;
  if (language > 1) language = LANG_EN;
}

// Save effect settings only (not language)
// Сохранить только настройки эффектов (не язык)
void storageSaveSettings() {
  EEPROM.write(OFF_EFFECT, currentEffect);
  EEPROM.write(OFF_HUE, hue);
  EEPROM.write(OFF_SAT, sat);
  EEPROM.write(OFF_VAL, val);
  EEPROM.write(OFF_SPEED, speed);
  EEPROM.write(OFF_DIR, direction);
  EEPROM.write(OFF_SCALE, scale);
  EEPROM.write(OFF_FADE, fadePercent);
  EEPROM.write(OFF_PALETTE, paletteIndex);
  EEPROM.write(OFF_CMODE, colorMode);
  EEPROM.write(OFF_R, currentR);
  EEPROM.write(OFF_G, currentG);
  EEPROM.write(OFF_B, currentB);

  EEPROM.write(OFF_NUMLEDS_LO, numLeds & 0xFF);
  EEPROM.write(OFF_NUMLEDS_HI, (numLeds >> 8) & 0xFF);

  EEPROM.write(OFF_STATIC_IP, staticIpLastOctet);
  EEPROM.write(OFF_PAL_BRIGHT, paletteBrightness);

  uint32_t magic = EEPROM_MAGIC;
  EEPROM.put(OFF_MAGIC, magic);
  EEPROM.commit();
  settingsDirty = false;
  Serial.println("Settings saved");
}

// Save language only
// Сохранить только язык
void storageSaveLanguage() {
  EEPROM.write(OFF_LANG, language);
  uint32_t magic = EEPROM_MAGIC;
  EEPROM.put(OFF_MAGIC, magic);
  EEPROM.commit();
  langDirty = false;
  Serial.println("Language saved");
}

uint8_t storageWifiCount() {
  uint32_t magic = 0;
  EEPROM.get(OFF_MAGIC, magic);
  if (magic != EEPROM_MAGIC) return 0;
  uint8_t c = EEPROM.read(OFF_WIFI_COUNT);
  if (c > MAX_WIFI_NETWORKS) c = MAX_WIFI_NETWORKS;
  return c;
}

WifiCred storageGetWifi(uint8_t i) {
  WifiCred w;
  if (i >= storageWifiCount()) return w;
  int base = OFF_WIFI_BASE + i * WIFI_ENTRY_SIZE;
  char sbuf[60], pbuf[60];
  readString(base, sbuf, 60);
  readString(base + 60, pbuf, 60);
  w.ssid = String(sbuf);
  w.password = String(pbuf);
  return w;
}

bool storageAddWifi(const String& ssid, const String& password) {
  uint8_t c = storageWifiCount();
  if (c >= MAX_WIFI_NETWORKS) return false;
  int base = OFF_WIFI_BASE + c * WIFI_ENTRY_SIZE;
  writeString(base, ssid, 60);
  writeString(base + 60, password, 60);
  EEPROM.write(OFF_WIFI_COUNT, c + 1);
  uint32_t magic = EEPROM_MAGIC;
  EEPROM.put(OFF_MAGIC, magic);
  EEPROM.commit();
  return true;
}

// Update existing WiFi password or add new if not found
// Обновить пароль существующей сети или добавить новую, если не найдена
bool storageUpdateWifi(const String& ssid, const String& password) {
  uint8_t c = storageWifiCount();
  for (uint8_t i = 0; i < c; i++) {
    WifiCred w = storageGetWifi(i);
    if (w.ssid == ssid) {
      int base = OFF_WIFI_BASE + i * WIFI_ENTRY_SIZE;
      writeString(base + 60, password, 60);
      uint32_t magic = EEPROM_MAGIC;
      EEPROM.put(OFF_MAGIC, magic);
      EEPROM.commit();
      return true;
    }
  }
  return storageAddWifi(ssid, password);
}

bool storageRemoveWifi(uint8_t i) {
  uint8_t c = storageWifiCount();
  if (i >= c) return false;
  for (uint8_t k = i; k < c - 1; k++) {
    int src = OFF_WIFI_BASE + (k + 1) * WIFI_ENTRY_SIZE;
    int dst = OFF_WIFI_BASE + k * WIFI_ENTRY_SIZE;
    for (int j = 0; j < WIFI_ENTRY_SIZE; j++) {
      EEPROM.write(dst + j, EEPROM.read(src + j));
    }
  }
  int last = OFF_WIFI_BASE + (c - 1) * WIFI_ENTRY_SIZE;
  for (int j = 0; j < WIFI_ENTRY_SIZE; j++) EEPROM.write(last + j, 0);
  EEPROM.write(OFF_WIFI_COUNT, c - 1);

  // Adjust lastWifiIndex if removed network was the last used one
  // Скорректировать lastWifiIndex, если удалена последняя использованная сеть
  uint8_t lw = EEPROM.read(OFF_LAST_WIFI);
  if (i < lw) {
    EEPROM.write(OFF_LAST_WIFI, lw - 1);
  } else if (i == lw) {
    EEPROM.write(OFF_LAST_WIFI, 0);
  }

  EEPROM.commit();
  return true;
}

void storageClearWifi() {
  for (int i = 0; i < MAX_WIFI_NETWORKS * WIFI_ENTRY_SIZE; i++) {
    EEPROM.write(OFF_WIFI_BASE + i, 0);
  }
  EEPROM.write(OFF_WIFI_COUNT, 0);
  EEPROM.write(OFF_LAST_WIFI, 0);
  EEPROM.commit();
}

// Get last connected WiFi index
// Получить индекс последней подключённой WiFi сети
uint8_t storageGetLastWifi() {
  uint32_t magic = 0;
  EEPROM.get(OFF_MAGIC, magic);
  if (magic != EEPROM_MAGIC) return 0;
  return EEPROM.read(OFF_LAST_WIFI);
}

// Set last connected WiFi index (saved immediately)
// Установить индекс последней подключённой WiFi сети (сохраняется сразу)
void storageSetLastWifi(uint8_t i) {
  EEPROM.write(OFF_LAST_WIFI, i);
  uint32_t magic = EEPROM_MAGIC;
  EEPROM.put(OFF_MAGIC, magic);
  EEPROM.commit();
}

void storageScheduleSave() {
  settingsDirty = true;
  lastChangeMs = millis();
}

// Tick: check settings autosave and language save
// Тик: проверить автосохранение настроек и сохранение языка
void storageTick() {
  if (settingsDirty && millis() - lastChangeMs > AUTOSAVE_MS) {
    storageSaveSettings();
  }
  if (langDirty && millis() - langChangeMs > LANG_SAVE_MS) {
    storageSaveLanguage();
  }
}