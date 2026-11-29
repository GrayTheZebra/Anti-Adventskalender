# Checkliste für GitHub-Release 1.0.0

- [x] Versionsnummer im Sketch und im README/Changelog auf 1.0.0 gesetzt
- [x] Quellen, Standard-Sprüche-CSV, Konfigurationsreferenz, GitHub-Dateien vorhanden
- [x] Keine privaten WLAN-Zugangsdaten als Konstanten im Quellcode eingetragen (statische Sichtprüfung)
- [ ] **Lizenz bewusst festlegen und LICENSE-Datei hinzufügen**, falls externe Nutzung/Nachbau erlaubt werden soll
- [ ] Arduino IDE: esp32 Core 3.3.12, TFT_eSPI 2.5.43; Sketch kompilieren
- [ ] Passendes Flash-Partitionsschema mit LittleFS-Datenpartition auswählen und testen
- [ ] Hardwaretest Display, Touch, Helligkeit, erster Bootvorgang
- [ ] Erststart ohne WLAN, WLAN-Einrichtung und Rückkehr in Offlinebetrieb testen
- [ ] NTP, manuelle Uhr, Sommer-/Winterzeit und Zeitsperre 06:59 → 07:00 testen
- [ ] Adventstürchen 1, 6, 24, 25 und Feiertage 31.12./01.01. testen
- [ ] Touch-Entprellung, Schlafmodus, Aufwecken, Tagesspruch-Rückkehr testen
- [ ] CSV-Import/Export, neuen Spruch anlegen/löschen, Backup und Wiederherstellung testen
- [ ] WebUI nicht über das Internet freigeben; sichere Netzumgebung für Konfiguration dokumentieren
- [ ] Falls gewünscht Screenshots/Projektfotos hinzufügen (keine fremden Bildrechte verletzen)
- [ ] GitHub-Repository erstellen, Quellen hochladen, Tag `v1.0.0` und Release anlegen

## Beispiel für Git-Kommandos

Im Ordner `AntiAdventskalender/` ausführen:

```bash
git init
git add .
git commit -m "Release 1.0.0"
git branch -M main
# Danach Repository auf GitHub erstellen und die echte URL verwenden:
git remote add origin https://github.com/DEIN-ACCOUNT/DEIN-REPO.git
git push -u origin main
git tag -a v1.0.0 -m "Anti-Adventskalender 1.0.0"
git push origin v1.0.0
```

Die Platzhalteradresse ist **kein vorhandenes Repository**.
