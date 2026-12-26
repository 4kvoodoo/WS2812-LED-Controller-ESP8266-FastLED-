#pragma once
#include <Arduino.h>

// WiFi credentials structure
// Структура учётных данных WiFi
struct WifiCred {
  String ssid;
  String password;
};

void storageBegin();
void storageLoad();
void storageSaveSettings();
void storageSaveLanguage();

uint8_t storageWifiCount();
WifiCred storageGetWifi(uint8_t i);
bool storageAddWifi(const String& ssid, const String& password);
bool storageUpdateWifi(const String& ssid, const String& password);
bool storageRemoveWifi(uint8_t i);
void storageClearWifi();

void storageScheduleSave();
void storageTick();