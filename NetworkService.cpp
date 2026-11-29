#include "NetworkService.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <Preferences.h>

namespace {
WiFiManager wm;
char ssid[32] = {};
bool portal = false;
bool offlineMode = false;
bool previousConnection = false;
uint32_t lastReconnect = 0;
uint32_t lastPortalCheck = 0;

void onPortal(WiFiManager* manager) {
  portal = true;
  Serial.printf("[WLAN] Konfigurationsportal: %s / http://192.168.4.1\n", ssid);
}
}
namespace NetworkService {
void begin() {
  Preferences p;
  if(p.begin("network",true)) {offlineMode=p.getBool("offline",false);p.end();}
  if(offlineMode) {WiFi.mode(WIFI_OFF);portal=false;Serial.println("[WLAN] Offlinebetrieb aktiv");return;}
  uint32_t id = (uint32_t)(ESP.getEfuseMac() & 0xFFFFFFUL);
  snprintf(ssid, sizeof(ssid), "AntiAdvent-%06lX", (unsigned long)id);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  wm.setAPCallback(onPortal);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(0); // Offen, bis WLAN eingerichtet ist
  wm.setConnectTimeout(12);
  wm.setConnectRetries(1);
  wm.autoConnect(ssid); // absichtlich offener Einrichtungs-AP
  portal = (WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA);
  previousConnection = WiFi.status() == WL_CONNECTED;
  Serial.printf("[WLAN] Offener Einrichtungs-AP bei Bedarf: %s\n", ssid);
}
void update() {
  if(offlineMode) return;
  wm.process();
  const bool nowConnected = WiFi.status() == WL_CONNECTED;
  if (nowConnected != previousConnection) {
    previousConnection = nowConnected;
    Serial.println(nowConnected ? "[WLAN] Verbunden" : "[WLAN] Nicht verbunden");
  }
  // Portalstatus pruefen, nicht nur den Start-Callback verwenden.
  if (millis()-lastPortalCheck >= 1000) {
    lastPortalCheck=millis();
    wifi_mode_t mode = WiFi.getMode();
    portal = (mode == WIFI_AP || mode == WIFI_AP_STA);
  }
  if (!nowConnected && !portal && millis()-lastReconnect >= 30000UL) {
    lastReconnect=millis();
    WiFi.reconnect();
  }
}
bool connected() { return !offlineMode && WiFi.status()==WL_CONNECTED; }
bool offline() {return offlineMode;}
void setOffline(bool enabled) {
  Preferences p;
  if(p.begin("network",false)) {p.putBool("offline",enabled);p.end();}
  offlineMode=enabled;
  if(enabled) {wm.stopConfigPortal();portal=false;WiFi.disconnect(true,false);WiFi.mode(WIFI_OFF);}
  Serial.printf("[WLAN] Offlinebetrieb: %s\n",enabled?"aktiv":"aus");
}
String currentIp() { return connected() ? WiFi.localIP().toString() : String("Keine IP"); }

bool portalActive() { return portal; }
const char* apName() { return ssid; }
void openPortal() {
  if(offlineMode) setOffline(false);
  WiFi.mode(WIFI_STA);
  wm.startConfigPortal(ssid);
  portal = true;
}
bool connectFromDisplay(const char* wifiSsid, const char* wifiPassword) {
  if (!wifiSsid || !*wifiSsid) return false;
  if(offlineMode) setOffline(false);
  wm.stopConfigPortal();
  portal = false;
  WiFi.mode(WIFI_STA);
  WiFi.persistent(true);
  WiFi.begin(wifiSsid, wifiPassword ? wifiPassword : "");
  Serial.printf("[WLAN] Verbindung zu %s ueber Display gestartet\n", wifiSsid);
  return true;
}
void clearSavedCredentials() {
  wm.resetSettings();
  WiFi.disconnect(true,true);
}
void resetAndOpenPortal() {
  if(offlineMode) setOffline(false);
  Serial.println("[WLAN] WLAN-Zugangsdaten werden geloescht");
  wm.resetSettings();
  WiFi.disconnect(true, true);
  WiFi.mode(WIFI_STA);
  wm.startConfigPortal(ssid); // offener AP auch nach WLAN-Reset
  portal = true;
}
}
