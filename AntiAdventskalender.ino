// Bitbengel – Anti-Adventskalender 1.0.0
// CYD ESP32-2432S028 (Dual USB), ST7789 und resistiver XPT2046
// Arduino IDE: ESP32 Core 3.3.12, TFT_eSPI 2.5.43
// WLAN-Zugangsdaten werden ueber WiFiManager eingerichtet

#include <Arduino.h>
#include "Config.h"
#include "ClockService.h"
#include "Calendar.h"
#include "Display.h"
#include "Touch.h"
#include "Character.h"
#include "SerialConsole.h"
#include "NetworkService.h"
#include "AppState.h"
#include "Messages.h"
#include "WebInterface.h"
#include "WifiOnScreen.h"
#include "DailyPool.h"
#include "UserSettings.h"

uint32_t lastCalendarCheck = 0;

void setup() {
  // Noch vor serieller Initialisierung Hintergrundlicht ausschalten.
  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, LOW);
  Serial.begin(115200);
  delay(150);
  randomSeed(esp_random());
  Serial.printf("\nAnti-Adventskalender v%s – Bitbengel.de\n", ANTI_ADVENT_VERSION);

  UserSettings::begin();
  if (!Display::begin()) {
    while (true) delay(1000);
  }
  Display::bootStep("Touchscreen initialisieren...");
  Touch::begin();
  Display::bootStep("WLAN verbinden / Portal bereitstellen...");
  NetworkService::begin();
  WifiOnScreen::begin();
  Display::bootStep("Uhrzeit synchronisieren...");
  ClockService::begin();
  if(NetworkService::offline() && !ClockService::localNow().valid) WifiOnScreen::openClockEditor();
  Display::bootStep("Sprüche laden...");
  Messages::begin();
  DailyPool::begin();
  if(DailyPool::ready()) Messages::migrateLegacyDaily();
  Display::bootStep("Kalender vorbereiten...");
  Calendar::begin();
  Character::begin();
  SerialConsole::begin();
  WebInterface::begin();
  if (WifiOnScreen::visible()) Display::render();
  lastCalendarCheck = millis();
}

void loop() {
  NetworkService::update();
  WifiOnScreen::update();
  WebInterface::update();
  ClockService::update(millis());
  Display::refreshBrightness();
  SerialConsole::poll();

  // Nach seriellen Befehlen frische Zeit benutzen: calendarChanged()
  // setzt lastInteraction auf millis(). Ein alter Zeitstempel in
  // Character::update() wuerde unsigned unterlaufen und sofort Schlaf ausloesen.
  uint32_t now = millis();

  // Datum / Uhrzeit nur jede Sekunde auslesen.
  if (now - lastCalendarCheck >= 1000UL) {
    lastCalendarCheck = now;
    if (Calendar::refresh()) Character::calendarChanged();
  }

  // Calendar::refresh() kann ebenfalls einen neuen Interaktionszeitpunkt
  // setzen. Fuer Touch und Ruhe-Timer deshalb erneut aktualisieren.
  now = millis();
  if (Touch::poll(now)) {
    const int16_t x = Touch::lastX();
    const int16_t y = Touch::lastY();
    if (WifiOnScreen::visible()) {
      WifiOnScreen::handleTouch(x,y);
      Display::render();
    } else {
    // Zahnrad oben rechts in beiden Ansichten erreichbar.
    if (!app.settingsOpen && x >= 272 && y <= 48) {
      app.settingsOpen = true;
      app.wifiResetConfirm = false;
      Display::brightness(BRIGHTNESS_AWAKE);
      Display::render();
    } else if (app.settingsOpen) {
      if (x >= 270 && y <= 48) {
        app.settingsOpen = false;
        app.wifiResetConfirm = false;
        Display::render();
      } else if (y >= 101 && y < 139) {
        app.wifiResetConfirm = false;
        if(x < 160) {
            WifiOnScreen::openNtpEditor();
        } else {
          WifiOnScreen::open();
        }
        Display::render();
      } else if (y >= 140 && y < 179) {
        app.wifiResetConfirm=false;
        WifiOnScreen::openClockEditor();
        Display::render();
      } else if (y >= 183 && y <= 220) {
        if (!app.wifiResetConfirm) {
          app.wifiResetConfirm = true;
          Display::render();
        } else {
          app.wifiResetConfirm = false;
          NetworkService::resetAndOpenPortal();
          WifiOnScreen::open();
          Display::render();
        }
      }
    } else {
      Character::touch(now);
    }
    }
  }
  // Auch waehrend Touch/Rendering kann Zeit vergehen.
  if (!app.settingsOpen && !WifiOnScreen::visible()) Character::update(millis());
  static bool wasWifiSetupVisible = false;
  bool isWifiSetupVisible = WifiOnScreen::visible();
  if (isWifiSetupVisible != wasWifiSetupVisible) {
    wasWifiSetupVisible = isWifiSetupVisible;
    if (!isWifiSetupVisible) Character::calendarChanged();
    Display::render();
  } else if (isWifiSetupVisible && WifiOnScreen::takeRedrawRequest()) {
    Display::render();
  }
  delay(20);
}
