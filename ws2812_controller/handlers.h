#pragma once
#include <ESP8266WebServer.h>

// Register all handlers on the given server (main or AP setup)
// Зарегистрировать все обработчики на переданном сервере (основной или AP)
void handlersRegister(ESP8266WebServer* srv);

void handleRoot();
void handleMeta();
void handleEffect();
void handleColor();
void handleHSV();
void handleColorMode();
void handlePalette();
void handlePaletteBright();
void handleSpeed();
void handleScale();
void handleFade();
void handleDir();
void handleLang();
void handleLeds();
void handleStaticIp();

void handleWifiPage();
void handleWifiList();
void handleWifiAdd();
void handleWifiRemove();
void handleWifiScan();