#include "SerialConsole.h"
#include "ClockService.h"
#include "Calendar.h"
#include "Character.h"
#include "NetworkService.h"
#include "AppState.h"
#include "Display.h"
#include "DailyPool.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>

namespace {
char line[96];
size_t length = 0;

void refreshCalendar() {
  Calendar::refresh();
  Character::calendarChanged();
}

void showStatus() {
  LocalDateTime dt = ClockService::localNow();
  Serial.printf("[STATUS] Modus: %s\n", ClockService::testMode() ? "TEST (virtuelle Uhr)" : "NORMAL (Systemuhr)");
  if (dt.valid) {
    Serial.printf("[STATUS] Datum/Uhrzeit: %04d-%02d-%02d %02d:%02d:%02d (Europe/Berlin)\n",
      dt.year,dt.month,dt.day,dt.hour,dt.minute,dt.second);
  } else {
    Serial.println("[STATUS] Uhrzeit nicht gesetzt. Nutze 'datetime YYYY-MM-DD HH:MM:SS'.");
  }
  Serial.printf("[STATUS] Kalender: %s", Calendar::active() ? "Advent" : "Ganzjahr");
  if (Calendar::active()) Serial.printf(" | Tag %u | %s", Calendar::day(),
    Calendar::opened() ? "geoeffnet" : (Calendar::locked() ? "gesperrt bis 07:00" : "bereit"));
  Serial.printf("[STATUS] Tagessprüche: %u | LittleFS: %s | WLAN: %s\n",
      DailyPool::count(), DailyPool::ready()?"bereit":"nicht verfuegbar", NetworkService::connected()?"verbunden":"getrennt");
  Serial.println();
}

void help() {
  Serial.println("\n--- Anti-Adventskalender: Serielle Konsole ---");
  Serial.println("help                     Befehle anzeigen");
  Serial.println("status                   Modus, Zeit, Kalenderstatus");
  Serial.println("test on                  Testmodus mit virtueller Uhr aktivieren");
  Serial.println("test off                 Testmodus beenden (echte Uhr)");
  Serial.println("date YYYY-MM-DD          Datum einstellen");
  Serial.println("time HH:MM[:SS]          Uhrzeit einstellen");
  Serial.println("datetime YYYY-MM-DD HH:MM[:SS]  Datum und Uhrzeit");
  Serial.println("door reset               Test-Tuerchen erneut schliessen");
  Serial.println("wifi reset               WLAN loeschen, Einrichtungs-AP starten");
  Serial.println("settings                 Einstellungsseite umschalten");
  Serial.println("Hinweis: Im Testmodus laeuft die simulierte Uhr weiter.");
  Serial.println("Ohne Testmodus kann NTP eine manuell gesetzte Uhr korrigieren.");
  Serial.println("Keine Persistenz fuer Testmodus / Uhrzeit nach Stromverlust.\n");
}

void handle(const char* command) {
  if (!strcmp(command,"help") || !strcmp(command,"?")) { help(); return; }
  if (!strcmp(command,"status")) { showStatus(); return; }
  if (!strcmp(command,"test on")) {
    ClockService::setTestMode(true);
    refreshCalendar();
    Serial.println("[TEST] Aktiviert. Zum Pruefen: date 2026-12-01 / time 06:59:00");
    showStatus();
    return;
  }
  if (!strcmp(command,"test off")) {
    ClockService::setTestMode(false);
    refreshCalendar();
    Serial.println("[TEST] Beendet. Echtzeit wieder aktiv.");
    showStatus();
    return;
  }
  if (!strcmp(command,"wifi reset")) {
    NetworkService::resetAndOpenPortal();
    Display::render();
    Serial.println("[WLAN] AP bereit. Infos auf dem Display in Einstellungen.");
    return;
  }
  if (!strcmp(command,"settings")) {
    app.settingsOpen = !app.settingsOpen;
    app.wifiResetConfirm = false;
    Display::render();
    return;
  }
  if (!strcmp(command,"door reset")) {
    if (!Calendar::resetTestDoor()) Serial.println("[FEHLER] door reset nur bei aktivem Testmodus erlaubt.");
    else { refreshCalendar(); Serial.println("[TEST] Test-Tuerchen wieder geschlossen."); }
    return;
  }
  int y=0,mo=0,d=0,h=0,mi=0,s=0,n=0;
  bool result = false;
  if (sscanf(command,"datetime %d-%d-%d %d:%d:%d%n",&y,&mo,&d,&h,&mi,&s,&n)==6 && command[n]=='\0') {
    result = ClockService::setDateTime(y,mo,d,h,mi,s);
  } else if (sscanf(command,"datetime %d-%d-%d %d:%d%n",&y,&mo,&d,&h,&mi,&n)==5 && command[n]=='\0') {
    result = ClockService::setDateTime(y,mo,d,h,mi,0);
  } else if (sscanf(command,"date %d-%d-%d%n",&y,&mo,&d,&n)==3 && command[n]=='\0') {
    result = ClockService::setDate(y,mo,d);
  } else if (sscanf(command,"time %d:%d:%d%n",&h,&mi,&s,&n)==3 && command[n]=='\0') {
    result = ClockService::setTime(h,mi,s);
  } else if (sscanf(command,"time %d:%d%n",&h,&mi,&n)==2 && command[n]=='\0') {
    result = ClockService::setTime(h,mi,0);
  } else {
    Serial.println("[FEHLER] Unbekannter Befehl oder Format. 'help' eingeben.");
    return;
  }
  if (!result) {
    Serial.println("[FEHLER] Ungueltiges Datum/Uhrzeit oder Systemuhr konnte nicht gesetzt werden.");
    return;
  }
  refreshCalendar();
  Serial.println("[UHR] Aktualisiert.");
  showStatus();
}
}

namespace SerialConsole {
void begin() {
  Serial.println("[KONSOLE] Bereit. 'help' fuer Befehle; Zeilenende: Newline.");
}
void poll() {
  // Maximal eine begrenzte Zahl Zeichen je loop()-Durchlauf verarbeiten.
  for (int i=0; i<64 && Serial.available(); ++i) {
    char c = (char)Serial.read();
    if (c=='\r' || c=='\n') {
      if (length) {
        line[length]='\0';
        handle(line);
        length=0;
      }
    } else if (c>=32 && c<=126) {
      if (length < sizeof(line)-1) line[length++]=c;
      else {
        length=0;
        Serial.println("[FEHLER] Befehl zu lang; verworfen.");
      }
    }
  }
}
}
