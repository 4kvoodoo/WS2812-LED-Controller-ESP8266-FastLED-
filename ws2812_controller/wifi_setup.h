#pragma once
#include <Arduino.h>

// Start AP mode and captive portal
// Запустить режим AP и captive portal
void wifiSetupBegin();

// Process captive portal requests
// Обработать запросы captive portal
void wifiSetupLoop();

// Check if AP mode is active
// Проверить, активен ли режим AP
bool wifiSetupIsActive();