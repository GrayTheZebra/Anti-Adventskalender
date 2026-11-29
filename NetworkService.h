#pragma once
#include <Arduino.h>
namespace NetworkService {
 void begin();
 bool offline();
 void setOffline(bool enabled);
 void update();
 bool connected();
 String currentIp();
 bool portalActive();
 const char* apName();
 void resetAndOpenPortal();
 void clearSavedCredentials();
 void openPortal();
 bool connectFromDisplay(const char* wifiSsid, const char* wifiPassword);
}
