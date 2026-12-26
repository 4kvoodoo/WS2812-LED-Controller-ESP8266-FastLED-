#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <FastLED.h>

#include "config.h"
#include "globals.h"
#include "palettes.h"
#include "helpers.h"
#include "effects.h"
#include "handlers.h"
#include "storage.h"
#include "wifi_setup.h"

// Try to fix the last octet to staticIpLastOctet after DHCP.
// If busy - fallback to DHCP.
// Попытаться закрепить последний октет staticIpLastOctet после DHCP.
// Если занят - вернуться к DHCP.
bool tryStaticIp() {
  IPAddress ip = WiFi.localIP();
  IPAddress gw = WiFi.gatewayIP();
  IPAddress mask = WiFi.subnetMask();
  IPAddress dns = WiFi.dnsIP();

  IPAddress wanted(ip[0], ip[1], ip[2], staticIpLastOctet);
  Serial.print("Trying static IP: ");
  Serial.println(wanted);

  WiFi.config(wanted, gw, mask, dns);
  WiFi.reconnect();

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(250);
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Static IP OK: ");
    Serial.println(WiFi.localIP());
    return true;
  }

  Serial.println("Static IP failed, falling back to DHCP");
  WiFi.config(IPAddress(0,0,0,0), IPAddress(0,0,0,0), IPAddress(0,0,0,0));
  WiFi.reconnect();
  attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(250);
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("DHCP IP: ");
    Serial.println(WiFi.localIP());
  }
  return false;
}

// Try to connect to any saved WiFi network
// Попытаться подключиться к любой сохранённой WiFi сети
bool tryConnectSaved() {
  uint8_t c = storageWifiCount();
  for (uint8_t i = 0; i < c; i++) {
    WifiCred w = storageGetWifi(i);
    if (w.ssid.length() == 0) continue;
    Serial.print("Trying WiFi: ");
    Serial.println(w.ssid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(w.ssid.c_str(), w.password.c_str());
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
      delay(500);
      Serial.print(".");
      attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\nConnected! DHCP IP: " + WiFi.localIP().toString());
      tryStaticIp();
      return true;
    }
  }
  Serial.println("\nNo saved WiFi connected");
  return false;
}

// Render one frame of the current effect
// Отрисовать один кадр текущего эффекта
void renderFrame(float dtMs) {
  // Palette shift for moving effects
  // Сдвиг палитры для подвижных эффектов
  if (colorMode == 1) {
    static float paletteAcc = 0;
    paletteAcc += 30.0f * (dtMs / 1000.0f) * (speed / 100.0f);
    paletteShift = (uint16_t)paletteAcc;
  }

  switch (currentEffect) {
    case 0:  effectSolid(dtMs);        break;
    case 1:  effectPendulum(dtMs);     break;
    case 2:  effectBreath(dtMs);       break;
    case 3:  effectWave(dtMs);         break;
    case 4:  effectCenterPulse(dtMs);  break;
    case 5:  effectColorWave(dtMs);    break;
    case 6:  effectSpectrum(dtMs);     break;
    case 7:  effectFire(dtMs);         break;
    case 8:  effectMatrix(dtMs);       break;
    case 9:  effectPlasma(dtMs);       break;
    case 10: effectFireflies(dtMs);    break;
    default: effectSolid(dtMs);        break;
  }

  FastLED.show();
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // LEDs init. Array size is LEDS_MAX, actual count is numLeds.
  // Инициализация светодиодов. Размер массива LEDS_MAX, реальное количество numLeds.
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, LEDS_MAX);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 3000);

  // Storage and palettes
  // Хранилище и палитры
  storageBegin();
  storageLoad();
  initPalettes();

  // Connect to WiFi or start AP portal
  // Подключиться к WiFi или запустить AP-портал
  if (!tryConnectSaved()) {
    Serial.println("Starting AP portal...");
    wifiSetupBegin();
    lastFrameMs = millis();
    return;
  }

  // Register main handlers
  // Зарегистрировать основные обработчики
  handlersRegister(&server);
  server.begin();
  Serial.println("HTTP server started");

  lastFrameMs = millis();
}

void loop() {
  // Handle AP portal if active, but do not skip LED rendering
  // Обработать AP-портал, если активен, но не пропускать отрисовку ленты
  if (wifiSetupIsActive()) {
    wifiSetupLoop();
  } else {
    server.handleClient();
  }

  storageTick();

  uint32_t now = millis();
  float dtMs = (float)(now - lastFrameMs);
  if (dtMs < 1.0f) return;
  lastFrameMs = now;

  renderFrame(dtMs);
}