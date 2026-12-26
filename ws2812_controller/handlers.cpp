#include "handlers.h"
#include "globals.h"
#include "web.h"
#include "storage.h"
#include <ESP8266WiFi.h>

// Active server pointer (main server or AP setup server)
// Указатель на активный сервер (основной или AP)
static ESP8266WebServer* activeServer = nullptr;

void handleRoot() { activeServer->send(200, "text/html", getHTML()); }
void handleMeta() { activeServer->send(200, "application/json", getEffectMetaJSON()); }

void handleEffect() {
  if (activeServer->hasArg("val")) {
    currentEffect = activeServer->arg("val").toInt();
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

void handleColor() {
  if (activeServer->hasArg("r") && activeServer->hasArg("g") && activeServer->hasArg("b")) {
    currentR = activeServer->arg("r").toInt();
    currentG = activeServer->arg("g").toInt();
    currentB = activeServer->arg("b").toInt();
    CRGB c(currentR, currentG, currentB);
    CHSV h = rgb2hsv_approximate(c);
    hue = h.h; sat = h.s; val = h.v;
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

void handleHSV() {
  if (activeServer->hasArg("h")) hue = constrain(activeServer->arg("h").toInt(), 0, 255);
  if (activeServer->hasArg("s")) sat = constrain(activeServer->arg("s").toInt(), 0, 255);
  if (activeServer->hasArg("v")) val = constrain(activeServer->arg("v").toInt(), 0, 255);
  CHSV hsv(hue, sat, val);
  CRGB c; hsv2rgb_rainbow(hsv, c);
  currentR = c.r; currentG = c.g; currentB = c.b;
  storageScheduleSave();
  activeServer->send(200, "text/plain", "OK");
}

void handleColorMode() {
  if (activeServer->hasArg("val")) {
    colorMode = activeServer->arg("val").toInt() ? 1 : 0;
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

void handlePalette() {
  if (activeServer->hasArg("val")) {
    paletteIndex = activeServer->arg("val").toInt();
    currentPalette = palettes[paletteIndex];
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

// Palette brightness (0..255), used only in palette mode
// Яркость палитры (0..255), используется только в режиме палитры
void handlePaletteBright() {
  if (activeServer->hasArg("val")) {
    paletteBrightness = constrain(activeServer->arg("val").toInt(), 0, 255);
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

void handleSpeed() {
  if (activeServer->hasArg("val")) {
    speed = constrain(activeServer->arg("val").toInt(), 1, 200);
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

void handleScale() {
  if (activeServer->hasArg("val")) {
    scale = constrain(activeServer->arg("val").toInt(), 1, 50);
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

void handleFade() {
  if (activeServer->hasArg("val")) {
    fadePercent = constrain(activeServer->arg("val").toInt(), 0, 100);
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

void handleDir() {
  if (activeServer->hasArg("val")) {
    direction = activeServer->arg("val").toInt() ? 1 : 0;
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

// Language switch: does NOT save to EEPROM immediately.
// Язык: НЕ сохраняется в EEPROM сразу.
// Language is saved after LANG_SAVE_MS of usage.
// Язык сохраняется через LANG_SAVE_MS использования.
void handleLang() {
  if (activeServer->hasArg("val")) {
    uint8_t newLang = activeServer->arg("val").toInt() ? 1 : 0;
    if (newLang != language) {
      language = newLang;
      langDirty = true;
      langChangeMs = millis();
    }
  }
  activeServer->send(200, "text/plain", "OK");
}

// Change number of LEDs at runtime
// Изменить количество светодиодов на лету
void handleLeds() {
  if (activeServer->hasArg("val")) {
    int v = activeServer->arg("val").toInt();
    if (v < LEDS_MIN) v = LEDS_MIN;
    if (v > LEDS_MAX) v = LEDS_MAX;
    numLeds = (uint16_t)v;
    // Clear LEDs beyond new count to avoid stale colors
    // Очистить светодиоды за новым пределом, чтобы не оставалось старых цветов
    for (int i = numLeds; i < LEDS_MAX; i++) {
      leds[i] = CRGB::Black;
    }
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

// Change static IP last octet at runtime
// Изменить последний октет статичного IP на лету
void handleStaticIp() {
  if (activeServer->hasArg("val")) {
    int v = activeServer->arg("val").toInt();
    if (v < 1) v = 1;
    if (v > 254) v = 254;
    staticIpLastOctet = (uint8_t)v;
    storageScheduleSave();
  }
  activeServer->send(200, "text/plain", "OK");
}

void handleWifiPage() { activeServer->send(200, "text/html", getWifiPageHTML()); }

void handleWifiList() {
  String s = "[";
  uint8_t c = storageWifiCount();
  for (uint8_t i = 0; i < c; i++) {
    WifiCred w = storageGetWifi(i);
    if (i) s += ",";
    s += "{\"ssid\":\"" + w.ssid + "\"}";
  }
  s += "]";
  activeServer->send(200, "application/json", s);
}

void handleWifiAdd() {
  String s = activeServer->arg("ssid");
  String p = activeServer->arg("pass");
  if (s.length() == 0) { activeServer->send(400, "text/plain", "empty"); return; }
  // Update existing network or add new
  // Обновить существующую сеть или добавить новую
  storageUpdateWifi(s, p);
  activeServer->send(200, "text/plain", "OK");
}

void handleWifiRemove() {
  if (activeServer->hasArg("i")) {
    uint8_t i = activeServer->arg("i").toInt();
    storageRemoveWifi(i);
  }
  activeServer->send(200, "text/plain", "OK");
}

void handleWifiScan() {
  int n = WiFi.scanNetworks();
  String s = "[";
  for (int i = 0; i < n; i++) {
    if (i) s += ",";
    s += "{\"ssid\":\"" + WiFi.SSID(i) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  s += "]";
  activeServer->send(200, "application/json", s);
}

void handlersRegister(ESP8266WebServer* srv) {
  activeServer = srv;
  srv->on("/", handleRoot);
  srv->on("/meta", handleMeta);
  srv->on("/effect", handleEffect);
  srv->on("/color", handleColor);
  srv->on("/hsv", handleHSV);
  srv->on("/colorMode", handleColorMode);
  srv->on("/palette", handlePalette);
  srv->on("/paletteBright", handlePaletteBright);
  srv->on("/speed", handleSpeed);
  srv->on("/scale", handleScale);
  srv->on("/fade", handleFade);
  srv->on("/dir", handleDir);
  srv->on("/lang", handleLang);
  srv->on("/leds", handleLeds);
  srv->on("/staticip", handleStaticIp);
  srv->on("/wifi", handleWifiPage);
  srv->on("/wifi/list", handleWifiList);
  srv->on("/wifi/add", handleWifiAdd);
  srv->on("/wifi/remove", handleWifiRemove);
  srv->on("/wifi/scan", handleWifiScan);
}