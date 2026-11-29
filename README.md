# Anti-Adventskalender

Ein digitales Tischgerät, das dich nicht motivieren möchte. Der **Bitbengel Anti-Adventskalender** läuft auf dem günstigen CYD (ESP32 mit 2,8-Zoll-Touchscreen): Ein genervter Smiley hält einen Zettel mit Demotivationssprüchen hoch. Im Dezember öffnest du täglich ein digitales Türchen – vor 7 Uhr gibt es stattdessen eine unfreundliche Ansage aus der Schiebeluke.

**Version:** `1.0.0` · **Projektseite:** [bitbengel.de](https://bitbengel.de) · **Status:** Version 1.0.0 (vom Projektentwickler auf der Zielhardware nach bestem Wissen getestet; kein vollständiger automatisierter Regressionstest)

## Funktionen

- 500 deutschsprachige freie Tagessprüche aus dem mitgelieferten CSV-Bestand; jährlich stabile, wechselnde Zuordnung zu Tagen.
- Adventstürchen **1.–25. Dezember**: Mitternacht neuer Tag, Öffnen erst ab **07:00 Uhr**, vorher animierte Schiebeluke mit Kommentar.
- Genervter Smiley mit wechselnden Gesichtsausdrücken, schwebenden Händen, Blinzeln, Ruhe- und Schlafzustand sowie seltenen Zusatzsprechblasen.
- Sonderaktionen unter anderem für Nikolaus, Weihnachten, Silvester und Neujahr.
- Einstellbare Wiederholungssperre für zufällige Sprüche; feste Tagessprüche bleiben hiervon unberührt.
- WLAN-Einrichtung direkt am Display oder über einen **offenen** WiFiManager-Access-Point; alternativ vollständig offline nutzbar.
- Datum und Uhrzeit per Touch oder seriell setzen; NTP-Zeitabgleich, automatische Sommer-/Winterzeit für Deutschland, sichere Sperre bei ungültiger Uhrzeit.
- WebUI für Sprüche, CSV-Import/Export, Backup/Wiederherstellung, Displayhelligkeit und Nachtmodus.

## Hardware

| Bestandteil | Ausführung |
| --- | --- |
| Displayboard | **ESP32-2432S028 Dual-USB** (USB-C und Micro-USB) |
| Display | ST7789, 320 × 240, Querformat |
| Touch | XPT2046, resistiv |
| Stromversorgung | USB, ausreichend stabil |
| Optional | 3D-gedrucktes Gehäuse |

**Achtung:** Andere CYD-Revisionen können andere Displaycontroller oder Pins besitzen. Die enthaltene Konfiguration bezieht sich auf die im Projekt verwendete Dual-USB-Variante.

## Benötigte Software

- [Arduino IDE](https://www.arduino.cc/en/software)
- **esp32** von Espressif Systems, Boardpaket **3.3.12**; Board **ESP32 Dev Module**
- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) **2.5.43** (Bodmer)
- [XPT2046_Touchscreen](https://github.com/PaulStoffregen/XPT2046_Touchscreen) (Paul Stoffregen)
- [WiFiManager](https://github.com/tzapu/WiFiManager) (tzapu)
- ESP32-Arduino mit `WiFi`, `WebServer`, `Preferences` und `LittleFS` (im Boardpaket enthalten)

Die Bibliotheksversionen für XPT2046_Touchscreen und WiFiManager wurden nicht separat fixiert. Abweichende Versionen vor einer Veröffentlichung testen.

## Installation in der Arduino IDE

1. Repository herunterladen oder klonen. **Den Ordner `AntiAdventskalender` unverändert lassen.**
2. ESP32-Boardpaket und die drei oben genannten Bibliotheken installieren.
3. Die Displaykonfiguration aus [`TFT_eSPI_User_Setup_Referenz.txt`](TFT_eSPI_User_Setup_Referenz.txt) in die `User_Setup.h` der installierten TFT_eSPI-Bibliothek übertragen. **Eine bereits funktionierende CYD-Konfiguration nicht unnötig ändern.** Darauf achten, dass genau ein Displaytreiber aktiv ist.
4. In der Arduino IDE `AntiAdventskalender.ino` öffnen, **ESP32 Dev Module** auswählen und den richtigen seriellen Port setzen.
5. Ein **Partitionsschema mit Datenpartition** (SPIFFS/LittleFS, z. B. ca. 1,2 MB) auswählen. Sonst kann die Sprücheverwaltung Änderungen nicht speichern.
6. Kompilieren und auf das CYD hochladen. Im seriellen Monitor **115200 Baud** und Zeilenende `Newline` wählen.
7. Netzwerk direkt am Display einrichten – oder **Offline** auswählen und Datum/Uhrzeit per Touch setzen.

Die 500 Standardsprüche sind bereits in `DailyDefaults.h` eingebaut: **Es ist kein gesonderter LittleFS-Dateiupload nötig.** Die Datei in `data/` dient als lesbare und importierbare Referenz.

## Erststart und Bedienung

- Beim ersten Start ist der WiFiManager-Einrichtungs-AP bei Bedarf **offen (ohne Passwort)**. SSID und Netzwerkinformation erscheinen auf dem Gerät bzw. in der seriellen Ausgabe. Alternativ WLAN-Daten über die Touch-Tastatur eingeben.
- Wer kein WLAN möchte, wählt **Offline** und setzt Datum/Uhrzeit direkt am Display. Ohne externe Echtzeituhr (RTC) muss dies **nach vollständigem Stromverlust** erneut geschehen; bis dahin bleibt die Türchenfreigabe gesperrt.
- Das kleine Zahnrad oben rechts öffnet die Geräteeinstellungen (WLAN, IP, NTP und Datum/Uhrzeit).
- Außerhalb des Advents zeigt das Gerät täglich einen anderen Demotivationsspruch. Bei Berührungen erscheinen kurzzeitig zusätzliche Kommentare; danach kehrt der Tagesspruch zurück.
- Nach etwa zwei Minuten ohne Berührung entspannt sich der Smiley; nach etwa fünf Minuten schläft er mit leerem Zettel ein. Antippen weckt ihn.

## Weboberfläche

Bei bestehender WLAN-Verbindung im **vertrauenswürdigen lokalen Netz** aufrufen: `http://<IP-DES-ESP32>/`.

| Pfad | Inhalt |
| --- | --- |
| `/` | Sprücheverwaltung der festen Kategorien |
| `/daily` | Freie Tagessprüche: bearbeiten, ergänzen, löschen, CSV-Download/-Upload |
| `/settings` | NTP-Server, Helligkeiten, Nachtmodus, Wiederholungssperre |
| `/backup` | Datensicherung, Wiederherstellung und Rücksetzen |

**Wichtig:** Das WebUI ist derzeit nicht durch eine Anmeldung geschützt. **Nicht ins Internet weiterleiten, keine Portfreigabe einrichten.** Der Einrichtungs-AP ist absichtlich offen; die Einrichtung nur in einem vertrauenswürdigen Umfeld durchführen. Backups enthalten keine WLAN-Passwörter. Vor CSV-Importen und Werksreset unbedingt ein Backup erstellen.

## Serieller Testmodus

Im seriellen Monitor (115200 Baud, `Newline`) sind unter anderem folgende Befehle verfügbar:

```text
help
status
test on
datetime 2026-12-06 06:59:50
door reset
time 07:00:00
test off
```

`test on` verwendet eine virtuelle Uhr. `door reset` funktioniert **nur im Testmodus**. Testweise und reale Türchenstände sind getrennt gespeichert. Weitere Befehle zeigt `help`.

## Projektstruktur

```text
AntiAdventskalender/
├── AntiAdventskalender.ino      # Einstieg, Initialisierung, Hauptschleife
├── Config.h                    # Hardware-Pins und Standardwerte
├── Display.* / Touch.*         # Grafik, Touch-Eingabe
├── Character.* / Calendar.*    # Mimik und Türchenlogik
├── ClockService.*              # Uhrzeit, NTP, Testzeit
├── NetworkService.*            # WLAN und WiFiManager
├── WifiOnScreen.*              # WLAN-/Zeit-Eingabe am Display
├── DailyPool.* / DailyDefaults.h # 500 Tagessprüche und Speicherung
├── Messages.* / Holiday.*      # Sprüche, Sondertage
├── WebInterface.*              # Weboberfläche
├── UserSettings.* / BackupService.* # Einstellungen und Backups
├── SerialConsole.*             # Testbefehle
├── data/Original_500_Sprueche.csv
├── docs/                       # Ergänzende Dokumentation
└── .github/                    # GitHub-Vorlagen
```

## Bekannte Einschränkungen

- Der Projektentwickler hat die Funktionen auf seinem CYD soweit möglich praktisch getestet. Ein vollständiger automatisierter Regressionstest oder unabhängiger Hardwaretest ist nicht dokumentiert.
- Keine RTC: Nach stromlosem Neustart offline ist die Uhrzeit nicht verlässlich.
- Die 500 Tagessprüche werden für schnelle Auswahl im RAM gehalten; Speicherbedarf ist für das angegebene CYD ausgelegt.
- Bei fehlender/falscher Flash-Datenpartition sind persistente Änderungen an Sprüchen gegebenenfalls nicht verfügbar.
- Der Webserver hat keine Authentifizierung und ist nur für ein vertrauenswürdiges Heimnetz vorgesehen.

## Mitmachen und Veröffentlichung

Fehlerberichte, Hardware-Revision und Reproduktionsschritte sind willkommen (siehe [`CONTRIBUTING.md`](CONTRIBUTING.md)). Versionshistorie: [`CHANGELOG.md`](CHANGELOG.md). Vor dem ersten öffentlichen GitHub-Release bitte [`docs/RELEASE_CHECKLIST.md`](docs/RELEASE_CHECKLIST.md) durchgehen.

**Lizenz:** [PolyForm Noncommercial 1.0.0](LICENSE): private und sonstige nichtkommerzielle Nutzung, Änderung und Weitergabe nach Lizenzbedingungen erlaubt; kommerzielle Nutzung benötigt eine gesonderte Erlaubnis. Die Bibliotheken Dritter haben eigene Lizenzen. Erläuterung: [`docs/LIZENZ.md`](docs/LIZENZ.md).
