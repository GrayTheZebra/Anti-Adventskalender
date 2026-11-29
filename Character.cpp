#include "Character.h"
#include "AppState.h"
#include "Calendar.h"
#include "Config.h"
#include "Display.h"
#include "Messages.h"
#include "ClockService.h"
#include "Holiday.h"

namespace {
uint32_t lastDoorFrame = 0;

// Normalanzeige an einem Datum: Feiertage haben Vorrang,
// ansonsten der Tages-Demotivationsspruch.
const char* baseMessage() {
  if (Calendar::opened()) return Calendar::dailyMessage();
  const Holiday::Type holiday = Holiday::identify(ClockService::localNow());
  if (holiday != Holiday::NONE)
    return Messages::holidayMessage(Holiday::messageIndex(holiday));
  return Calendar::clockValid() ? Calendar::dailyMessage() : nullptr;
}

void resetClicks() {
  app.clickCount = 0;
  app.clickGoal = Messages::randomClickGoal();
  app.lastClick = 0;
  Serial.printf("[TOUCH] Naechstes Klickziel: %u\n", app.clickGoal);
}

void stopDoorEffect() {
  app.doorEffect = DOOR_NONE;
  app.doorEffectSince = 0;
  app.hatchMessage = nullptr;
}

void clearNotice() {
  app.noticeText = nullptr;
  app.noticeStarted = 0;
}

void message(const char* text, const char* reason, int expression = -1) {
  app.displayedText = text;
  app.expression = expression >= 0 ? expression : random(9);
  app.blinking = false;
  app.lastMessage = millis();
  app.lastBlink = app.lastMessage;
  // Bei bereits geoeffnetem Tuerchen sind Klick- und Aufwachantworten
  // nur temporaer. Der Tagesspruch kehrt automatisch zurueck.
  const char* base = baseMessage();
  app.dailyOverrideActive = base != nullptr && text != base;
  app.dailyOverrideSince = app.dailyOverrideActive ? app.lastMessage : 0;
  clearNotice();
  Serial.printf("[%s] %s\n", reason, text ? text : "(leer)");
  Display::render();
}

void wake(uint32_t now) {
  app.mood = AWAKE;
  app.lastInteraction = now;
  app.ambientText = nullptr;
  Display::brightness(BRIGHTNESS_AWAKE);
  resetClicks();
  if (Calendar::pending()) {
    Display::render();
  } else {
    if (Holiday::identify(ClockService::localNow()) == Holiday::NEWYEAR) {
      message("Hrrrbl... Bitte nicht so laut...", "KATER-AUFWACHEN", 3);
    } else {
      message(Messages::randomWake(), "AUFWACHEN", 1);
    }
  }
}

void processClick(uint32_t now) {
  if (Holiday::identify(ClockService::localNow()) == Holiday::NEWYEAR) {
    const char* babble[] = {"Hrrrbl... örgh...", "Bllööörgh!", "Waaas... wo bin ich?", "Nie wieder Sekt...", "Brrgl... nicht schütteln!"};
    message(babble[random(5)], "NEUJAHRSKATER", 3);
    resetClicks();
    return;
  }
  if (app.clickCount && now - app.lastClick >= CLICK_TIMEOUT_MS) resetClicks();
  ++app.clickCount;
  app.lastClick = now;
  Serial.printf("[TOUCH] Klick %u/%u\n", app.clickCount, app.clickGoal);
  if (app.clickCount < app.clickGoal) return;
  uint8_t clicks = app.clickGoal;
  resetClicks();
  if (clicks == 1) message(Messages::randomNormal(), "EINZELKLICK");
  else message(Messages::randomClickComment(clicks), "MEHRFACHKLICK", random(3,9));
}

void startHatch(uint32_t now) {
  app.doorEffect = DOOR_HATCH;
  app.doorEffectSince = now;
  const LocalDateTime clock = ClockService::localNow();
  Messages::tooEarlyForTime(clock.hour, clock.minute,
                            app.hatchMessageBuffer,
                            sizeof(app.hatchMessageBuffer));
  app.hatchMessage = app.hatchMessageBuffer;
  lastDoorFrame = now;
  app.blinking = false;
  Serial.printf("[KALENDER] Luke: %s\n", app.hatchMessage);
  Display::render();
}

void startOpening(uint32_t now) {
  if (!Calendar::openToday()) return;
  app.doorEffect = DOOR_OPENING;
  app.doorEffectSince = now;
  lastDoorFrame = now;
  app.hatchMessage = nullptr;
  app.displayedText = Calendar::dailyMessage();
  app.dailyOverrideActive = false;
  app.dailyOverrideSince = 0;
  app.expression = 1;
  app.blinking = false;
  app.lastMessage = now;
  app.lastBlink = now;
  app.mood = AWAKE;
  Display::brightness(BRIGHTNESS_AWAKE);
  Serial.println("[KALENDER] Tuer oeffnet sich");
  Display::render();
}
}

namespace Character {
void begin() {
  uint32_t now = millis();
  app.lastInteraction = now;
  app.lastAmbient = now;
  app.lastMessage = now;
  app.lastBlink = now;
  app.blinkInterval = random(3500, 9000);
  const Holiday::Type special = Holiday::identify(ClockService::localNow());
  if (Calendar::opened()) app.displayedText = Calendar::dailyMessage();
  else if (special != Holiday::NONE) app.displayedText = Messages::holidayMessage(Holiday::messageIndex(special));
  else if (Calendar::clockValid()) app.displayedText = Calendar::dailyMessage();
  else app.displayedText = "Uhrzeit fehlt. WLAN prüfen.";
  app.dailyOverrideActive = false;
  app.dailyOverrideSince = 0;
  resetClicks();
  Display::render();
}

void touch(uint32_t now) {
  app.lastInteraction = now;
  app.ambientText = nullptr;

  // Solange eine Animation laeuft, weitere Beruehrungen ignorieren.
  if (app.doorEffect != DOOR_NONE) return;

  // Das geschlossene Adventstuerchen ist IMMER sichtbar und direkt bedienbar,
  // selbst wenn der Charakter zuvor entspannt oder eingeschlafen war.
  if (Calendar::pending()) {
    if (app.mood != AWAKE) {
      app.mood = AWAKE;
      Display::brightness(BRIGHTNESS_AWAKE);
    }
    resetClicks();
    if (Calendar::locked()) startHatch(now);
    else startOpening(now);
    return;
  }

  if (app.mood != AWAKE) { wake(now); return; }
  processClick(now);
}

void calendarChanged() {
  stopDoorEffect();
  resetClicks();
  clearNotice();
  app.mood = AWAKE;
  app.blinking = false;
  app.lastInteraction = millis();
  app.lastAmbient = millis();
  app.ambientText = nullptr;
  Display::brightness(BRIGHTNESS_AWAKE);
  const Holiday::Type special = Holiday::identify(ClockService::localNow());
  if (Calendar::opened()) app.displayedText = Calendar::dailyMessage();
  else if (special != Holiday::NONE) app.displayedText = Messages::holidayMessage(Holiday::messageIndex(special));
  else if (Calendar::clockValid()) app.displayedText = Calendar::dailyMessage();
  else app.displayedText = "Uhrzeit fehlt. WLAN prüfen.";
  app.dailyOverrideActive = false;
  app.dailyOverrideSince = 0;
  app.lastMessage = millis();
  app.lastBlink = app.lastMessage;
  Display::render();
}

void update(uint32_t now) {
  // Luke faehrt auf, bleibt mit Sprechblase offen und faehrt zu.
  if (app.doorEffect == DOOR_HATCH) {
    if (now - app.doorEffectSince >= HATCH_DURATION_MS) {
      stopDoorEffect();
      Display::render();
      Serial.println("[KALENDER] KLACK! Schiebeluke geschlossen");
    } else if (now - lastDoorFrame >= HATCH_FRAME_MS) {
      lastDoorFrame = now;
      Display::render();
    }
    return;
  }

  // Animation: Das Tuerblatt schwingt auf und enthuellt den Smiley.
  if (app.doorEffect == DOOR_OPENING) {
    if (now - app.doorEffectSince >= DOOR_OPEN_DURATION_MS) {
      stopDoorEffect();
      app.lastMessage = now;
      app.lastBlink = now;
      Display::render();
      Serial.println("[KALENDER] Tuer offen");
    } else if (now - lastDoorFrame >= DOOR_FRAME_MS) {
      lastDoorFrame = now;
      Display::render();
    }
    return;
  }

  if (app.clickCount && now - app.lastClick >= CLICK_TIMEOUT_MS) {
    Serial.println("[TOUCH] Serie nach 10 Sekunden verworfen");
    resetClicks();
  }

  // Vor dem Oeffnen ist das Tuerchen das Hauptmotiv.
  // Keine Smiley-Schlafanimation, kein Wechsel zum Schild.
  if (Calendar::pending()) return;

  // Nach einem Spruch durch Touch oder Aufwecken zum Tagesmotto zurueck.
  // Auch waehrend der Ruhephasen wird die Rueckkehr intern erledigt;
  // der entspannte/schlafende Charakter behaelt trotzdem seinen eigenen
  // (bzw. leeren) Zettel, bis er wieder wach wird.
  if (Calendar::clockValid() && app.dailyOverrideActive &&
      now - app.dailyOverrideSince >= DAILY_MESSAGE_RETURN_MS) {
    app.displayedText = baseMessage();
    app.dailyOverrideActive = false;
    app.dailyOverrideSince = 0;
    app.lastMessage = now;
    Serial.println("[KALENDER] Tagesspruch wiederhergestellt");
    if (app.mood == AWAKE) Display::render();
  }

  if (app.ambientText && now - app.ambientSince >= 4000UL) {
    app.ambientText = nullptr;
    if (app.mood == AWAKE) Display::render();
  }
  // Kleine separate Sprechblase, ohne das taegliche Schild zu ersetzen.
  if (app.mood == AWAKE && !app.ambientText &&
      now - app.lastInteraction >= 35000UL &&
      now - app.lastAmbient >= 55000UL) {
    app.ambientText = Messages::randomAmbient();
    app.ambientSince = now;
    app.lastAmbient = now;
    Display::render();
  }

  if (app.noticeText && now - app.noticeStarted >= NOTICE_DURATION_MS) {
    clearNotice();
    if (app.mood == AWAKE) Display::render();
  }

  uint32_t idle = now - app.lastInteraction;
  if (app.mood != SLEEPING && idle >= SLEEP_AFTER_MS) {
    app.ambientText = nullptr;
    app.mood = SLEEPING;
    app.blinking = false;
    resetClicks();
    Display::render();  // Zettel leer
    Display::brightness(BRIGHTNESS_SLEEP);
    Serial.println("[SMILEY] Schlaeft; Schild leer");
    return;
  }
  if (app.mood == AWAKE && idle >= RELAX_AFTER_MS) {
    app.ambientText = nullptr;
    app.mood = RELAXED;
    app.blinking = false;
    resetClicks();
    Display::render();  // Endlich Ruhe.
    Display::brightness(BRIGHTNESS_RELAX);
    Serial.println("[SMILEY] Entspannt");
    return;
  }
  if (app.mood != AWAKE) return;

  // Im Advent bleibt der Tagesspruch die Standardanzeige.
  // Spontane Sprueche werden nur durch Beruehrung ausgeloest.
  const bool specialDay = Holiday::identify(ClockService::localNow()) != Holiday::NONE;
  // Bei gueltiger Uhrzeit bleibt auch ausserhalb Dezember der
  // Tagesspruch stehen. Kurzzeitige Klickantworten laufen nach
  // DAILY_MESSAGE_RETURN_MS ab. Ohne Uhr gilt der alte Normalmodus.
  if (!Calendar::clockValid() && !specialDay && !app.noticeText &&
      now - app.lastMessage >= MESSAGE_INTERVAL_MS) {
    message(Messages::randomNormal(), "AUTOMATIK");
  }
  if (!app.blinking && now - app.lastBlink >= app.blinkInterval) {
    app.blinking = true;
    app.blinkStarted = now;
    Display::render();
  } else if (app.blinking && now - app.blinkStarted >= BLINK_DURATION_MS) {
    app.blinking = false;
    app.lastBlink = now;
    app.blinkInterval = random(3500, 9000);
    Display::render();
  }
}
}
