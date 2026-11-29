# Changelog

Alle relevanten Änderungen an veröffentlichten Versionen werden hier festgehalten.

## [1.0.1] – 2026-11-29

- WebUI: Umfangreiche Sprüche-Seiten werden in kleinen HTTP-Abschnitten gesendet, statt als komplette HTML-Seite im RAM aufgebaut zu werden.
- Reduzierter temporärer RAM-Bedarf bei `/` und `/daily`; behebt die beobachteten langsamen bzw. unvollständig geladenen Seiten.
- Auf dem CYD vom Projektentwickler getestet und als funktionierend bestätigt.
- Sonstige Kalender- und Sprüchefunktionen unverändert.

## [1.0.0] – 2026-11-26

Erster für GitHub vorbereiteter Versionsstand, basierend auf dem bisherigen Entwicklungsstand **2.8.0**. Die Versionsnummer wurde auf `1.0.0` vereinheitlicht; keine beabsichtigte Änderung an der Laufzeitlogik.

Enthalten:
- Adventskalender (1.–25. Dezember) mit animierter Tür und 7-Uhr-Sperre
- Genervter Smiley, Feiertagsszenen, Ruhe-/Schlafzustände
- 500 Tagessprüche und Sprücheverwaltung über Touch/WebUI
- WLAN-Einrichtung oder Offlinebetrieb mit manueller Uhr
- NTP, Sommer-/Winterzeit, Backup, CSV-Import/Export, Helligkeit/Nachtmodus

**Getestet:** Ich habe die Firmware auf meinem CYD im Rahmen der Entwicklung praktisch getestet. Zusätzlich wurden Dateistruktur und Versionsangaben geprüft.

**Lizenz:** PolyForm Noncommercial 1.0.0 für die eigenen Projektbestandteile.
