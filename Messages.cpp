#include "Messages.h"
#include "DailyPool.h"
#include <stdio.h>
#include <cstring>
#include <Preferences.h>

namespace {
const char* const normal[] = {
  "Was willst du?", "Nicht schon wieder.",
  "Such dir ein Hobby.", "Das wird nichts.",
  "Lass mich in Ruhe.", "Du schon wieder?",
  "Erwarte nicht zu viel.", "Heute wird auch nichts.",
  "Versuch es morgen.", "Ich bin enttäuscht.",
  "Das war vorhersehbar.", "Du hast Zeit dafür?",
  "Interessiert mich nicht.", "Na, immer noch hier?",
  "Das hätte besser laufen können."
};
const char* const shortClicks[] = {
  "Einmal reicht dir wohl nicht?",
  "Hat es beim ersten Mal nicht geklappt?",
  "Du bist ja hartnäckig.",
  "Mehrfaches Drücken macht es nicht besser.",
  "Zweimal nerven ist auch nerven."
};
const char* const mediumClicks[] = {
  "Du gibst wirklich nicht auf, oder?",
  "So viel Einsatz für so wenig Ergebnis.",
  "Ich bewundere deine sinnlose Ausdauer.",
  "Vielleicht solltest du etwas Sinnvolles tun.",
  "Und was genau erwartest du jetzt?"
};
const char* const longClicks[] = {
  "Erhoffst du dir wirklich etwas davon?",
  "Du hast mich oft genug belästigt.",
  "Du kannst offenbar nicht loslassen.",
  "Das ist inzwischen etwas peinlich.",
  "Du solltest dringend ein Hobby suchen.",
  "So hartnäckig und trotzdem erfolglos.",
  "Beeindruckend. Absolut sinnlos, aber beeindruckend."
};
const char* const waking[] = {
  "Ach. Du wieder. Es war gerade so schön ruhig.",
  "Ich habe geschlafen. Betonung auf HABE.",
  "War das wirklich notwendig?",
  "Nicht mal schlafen darf man hier.",
  "Ich hatte einen schönen Traum. Du warst nicht drin.",
  "Du bist der Grund, warum ich müde bin.",
  "Herzlichen Glückwunsch. Ich bin wach. Leider."
};
const char* const early[] = {
  "Nicht so gierig! Erst wird geschlafen.",
  "Es ist vor sieben. Geh wieder ins Bett.",
  "Ich bin kein Frühstücksbuffet. Warte bis sieben.",
  "Zu früh. Weihnachtsfreude hat Sprechzeiten.",
  "Vor sieben gibt es hier gar nichts."
};
const char* const advent[] = {
  "Tag 1: Keine Schokolade. Nur Enttäuschung.",
  "Tag 2: Dein Geschenk? Noch ein Tag weniger.",
  "Tag 3: Du hast wieder nichts gewonnen.",
  "Tag 4: Weihnachten wird auch überbewertet.",
  "Tag 5: Ein Lichtblick? Leider ausverkauft.",
  "Tag 6: Nikolaus war da. Er ist weitergegangen.",
  "Tag 7: Du hättest ausschlafen können.",
  "Tag 8: Dieses Türchen enthält Luft.",
  "Tag 9: Deine Vorfreude ist bemerkenswert naiv.",
  "Tag 10: Heute gibt es exakt nichts.",
  "Tag 11: Das Beste kommt später. Vielleicht.",
  "Tag 12: Halbzeit. Es bleibt enttäuschend.",
  "Tag 13: Pech. Aber wenigstens konsequent.",
  "Tag 14: Dein Optimismus ist unbelehrbar.",
  "Tag 15: Eine Überraschung! Nein, doch nicht.",
  "Tag 16: Der Aufwand hat sich nicht gelohnt.",
  "Tag 17: Selbst der Kalender ist müde.",
  "Tag 18: Nur noch sechs weitere Enttäuschungen.",
  "Tag 19: Du machst das freiwillig, oder?",
  "Tag 20: Endspurt ins Nichts.",
  "Tag 21: Das Jahr hat dich auch nicht gefragt.",
  "Tag 22: Zwei Tage bis zur großen Ernüchterung.",
  "Tag 23: Morgen wird alles besser. Haha.",
  "Tag 24: Frohes Fest. Das war's. Mehr gibt's nicht.",
  "Endlich vorbei"
};


// Allgemeine Tagesgemeinheiten: werden jedes Jahr neu auf die
// nicht fest reservierten Dezembertage verteilt (ohne Wiederholungen).
const char* const flexibleDaily[] = {
  "Zweifle nie an deinen Fähigkeiten. Du kannst wirklich nichts.",
  "Heute ist dein Glückstag. Für irgendjemanden bestimmt.",
  "Gib niemals auf. Außer es wird schwierig.",
  "Du bist einzigartig. Wie jeder andere auch.",
  "Glaub an dich. Irgendwer muss es ja tun.",
  "Wenn du ganz unten bist: Es gibt noch einen Keller.",
  "Deine Mühe war nicht umsonst. Sie war völlig sinnlos.",
  "Heute könnte dein Tag sein. Ist er aber nicht.",
  "Kopf hoch! Dann siehst du dein Scheitern besser.",
  "Du hast Potenzial. Es bleibt nur gut versteckt.",
  "Man lernt aus Fehlern. Du musst ein Genie sein.",
  "Es kann nur besser werden. Theoretisch.",
  "Gute Nachrichten: Der Tag geht irgendwann vorbei.",
  "Du schaffst alles. Nur nicht unbedingt heute.",
  "Deine Zukunft ist rosig. Vielleicht ist es Schimmel.",
  "Träume groß. Die Enttäuschung lohnt sich sonst nicht.",
  "Sei du selbst. Das irritiert die anderen genug.",
  "Du hast dein Bestes gegeben. Das erklärt einiges.",
  "Heute wird ein toller Tag. Für die Konkurrenz.",
  "Vertraue deinem Bauchgefühl. Es irrt sich auch gern.",
  "Erfolg ist nur eine Frage der Zeit. Viel Zeit.",
  "Denk positiv! Die Realität erledigt den Rest.",
  "Kleine Schritte führen auch in die falsche Richtung.",
  "Jeder Tag ist eine neue Chance, sich zu blamieren.",
  "Du kannst stolz sein. Auf irgendwas. Bestimmt.",
  "Lächle! Schlimmer geht immer.",
  "Dein Einsatz wird gesehen. Leider auch das Ergebnis.",
  "Manche schaffen alles. Du bist nicht manche.",
  "Heute ist ein guter Tag zum Nichtstun. Wie gestern.",
  "Deine Ziele laufen nicht weg. Sie haben längst aufgegeben.",
  "Aus Fehlern wird man klug. Irgendwann.",
  "Du bist auf dem richtigen Weg. Zur nächsten Umleitung."
};
constexpr uint8_t FLEX_COUNT = sizeof(flexibleDaily) / sizeof(flexibleDaily[0]);

const char* const holidayDefaults[] = {
  "Sprengstoff und Alkohol. Tolle Kombi.",
  "Blöörgh... Nie wieder...",
  "Du schon wieder? Ich hatte auf jemand anderen gehofft.",
  "Heute bin ich nett zu dir. April, April.",
  "Buh. Mehr Mühe warst du mir nicht wert.",
  "Nicht mal Schokolade gibt's hier."
};
const char* const ambient[] = {
  "Zum Glück bin ich allein.",
  "Was für eine herrliche Ruhe.",
  "Niemand da? Endlich.",
  "Ich sollte mich krankmelden.",
  "Hoffentlich bleibt das so.",
  "Warum bin ich eigentlich an?"
};

// NVS-Schluessel maximal 15 Zeichen: a<kategorie>_<index>
Preferences phrasePrefs;
String overrides[9][32];
const char* const categoryNames[] = {"Alltag", "2-3 Klicks", "4-6 Klicks", "7-10 Klicks", "Aufwachen", "Datumstexte", "Selbstgespräche", "Feiertage", "Freie Tagessprüche"};
const uint8_t counts[] = {15,5,5,7,7,25,6,6,FLEX_COUNT};
const char* defaultEntry(uint8_t cat, uint8_t index) {
  if (cat >= 9 || index >= counts[cat]) return "";
  switch(cat) {
    case 0: return normal[index];
    case 1: return shortClicks[index];
    case 2: return mediumClicks[index];
    case 3: return longClicks[index];
    case 4: return waking[index];
    case 5: return advent[index];
    case 6: return ambient[index];
    case 7: return holidayDefaults[index];
    default: return flexibleDaily[index];
  }
}
const char* getEntry(uint8_t cat, uint8_t index) {
  if (cat >= 9 || index >= counts[cat]) return "";
  return overrides[cat][index].isEmpty() ? defaultEntry(cat,index) : overrides[cat][index].c_str();
}
// Gemeinsame Wiederholungssperre fuer zufaellig ausgewaehlte Sprueche.
// Die bis zu 20 zuletzt gezeigten Eintraege werden nur im RAM gehalten.
Preferences settingsPrefs;
uint8_t repeatLimit = 5;
uint16_t history[20] = {};
uint8_t historySize = 0;

const char* anyEntry(uint8_t cat) {
  const uint8_t n = counts[cat];
  if (!n) return "";
  bool forbidden[32] = {};
  // Die letzten N unterschiedlichen/gleichen Eintraege je Kategorie
  // beachten. Wenn der Pool zu klein ist, aelteste Sperren lockern.
  uint8_t blocked = 0;
  for (int k = (int)historySize - 1; k >= 0; --k) {
    uint16_t token = history[k];
    if ((token >> 8) != cat) continue;
    uint8_t index = token & 255;
    if (index < n && !forbidden[index] && blocked < n - 1) {
      forbidden[index] = true;
      ++blocked;
    }
    if (blocked >= repeatLimit) break;
  }
  uint8_t candidates[32];
  uint8_t available = 0;
  for (uint8_t i = 0; i < n; ++i)
    if (!forbidden[i]) candidates[available++] = i;
  const uint8_t selected = candidates[random(available)];
  if (repeatLimit) {
    const uint16_t token = ((uint16_t)cat << 8) | selected;
    if (historySize >= repeatLimit) {
      memmove(history, history + 1, (historySize - 1) * sizeof(history[0]));
      --historySize;
    }
    history[historySize++] = token;
  }
  return getEntry(cat, selected);
}

template <size_t N>
const char* choose(const char* const (&arr)[N]) {
  return arr[random(static_cast<long>(N))];
}
} // namespace

namespace Messages {
void begin() {
  settingsPrefs.begin("phrasecfg", false);
  repeatLimit = constrain((int)settingsPrefs.getUChar("repeat", 5), 0, 20);
  phrasePrefs.begin("phrases", false);
  for (uint8_t c=0;c<9;c++) for (uint8_t i=0;i<counts[c];i++) {
    char key[12]; snprintf(key,sizeof(key),"a%u_%u",c,i);
    overrides[c][i] = phrasePrefs.getString(key, "");
  }
}
uint8_t repetitionLimit() { return repeatLimit; }
bool setRepetitionLimit(uint8_t count) {
  if (count > 20) return false;
  if (settingsPrefs.putUChar("repeat", count) != 1) return false;
  repeatLimit = count;
  historySize = 0;
  return true;
}
uint8_t categoryCount() { return 8; }
const char* categoryName(uint8_t c) { return c < 9 ? categoryNames[c] : "?"; }
uint8_t entryCount(uint8_t c) { return c < 9 ? counts[c] : 0; }
const char* entry(uint8_t c, uint8_t i) { return getEntry(c,i); }
bool setEntry(uint8_t c, uint8_t i, const String& value) {
  if(c>=9 || i>=counts[c] || value.length()==0 || value.length()>220) return false;
  String clean=value;
  clean.trim();
  if(clean.isEmpty()) return false;
  // Verhindert unlesbar lange Einzelwoerter im kleinen Display.
  int maxWord=0, word=0;
  for(unsigned int j=0;j<clean.length();j++) {
    if(clean[j]==' ' || clean[j]=='\n') { maxWord=max(maxWord,word); word=0; }
    else word++;
  }
  if(max(maxWord,word)>38) return false;
  char key[12]; snprintf(key,sizeof(key),"a%u_%u",c,i);
  if(phrasePrefs.putString(key,clean)==0) return false;
  overrides[c][i]=clean;
  return true;
}
bool resetEntry(uint8_t c, uint8_t i) {
  if(c>=9 || i>=counts[c]) return false;
  char key[12]; snprintf(key,sizeof(key),"a%u_%u",c,i);
  phrasePrefs.remove(key);
  overrides[c][i]="";
  return true;
}
bool isOverridden(uint8_t c,uint8_t i) {return c<8 && i<counts[c] && !overrides[c][i].isEmpty();}
void migrateLegacyDaily() {
  // Geaenderte freie Tagessprueche aus Versionen vor 2.7.0 bleiben erhalten.
  Preferences migration;
  if(!migration.begin("migration",false)) return;
  if(migration.getBool("daily27",false)) {migration.end();return;}
  bool success=true;
  for(uint8_t i=0;i<FLEX_COUNT;i++) {
    if(!overrides[8][i].isEmpty()) {
      if(!DailyPool::add("Aus älterer Firmware",overrides[8][i])) {success=false;break;}
    }
  }
  if(success) migration.putBool("daily27",true);
  migration.end();
}
void resetAll() {
  phrasePrefs.clear();
  settingsPrefs.clear();
  for(uint8_t c=0;c<9;c++) for(uint8_t i=0;i<counts[c];i++) overrides[c][i]="";
  repeatLimit=5;historySize=0;
}
const char* randomAmbient() { return anyEntry(6); }
const char* holidayMessage(uint8_t index) { return getEntry(7,index); }

const char* randomNormal() { return anyEntry(0); }
const char* randomWake() { return anyEntry(4); }
const char* randomTooEarly() { return choose(early); }
void tooEarlyForTime(int hour, int minute, char* output, size_t capacity) {
  if (!output || capacity == 0) return;
  // Zeit bis 07:00 auf volle Minuten genau berechnen.
  int remaining = 7 * 60 - (hour * 60 + minute);
  if (remaining <= 0) {
    snprintf(output, capacity, "Die Luke ist jetzt offen. Leider.");
    return;
  }

  // Jeder zweite Kommentar bezieht sich auf die verbleibende Zeit.
  if (random(100) < 50) {
    snprintf(output, capacity, "%s", randomTooEarly());
    return;
  }

  const int hours = remaining / 60;
  const int minutes = remaining % 60;
  char timeText[72];
  if (hours > 0 && minutes > 0) {
    snprintf(timeText, sizeof(timeText), "%d %s und %d %s",
      hours, hours == 1 ? "Stunde" : "Stunden",
      minutes, minutes == 1 ? "Minute" : "Minuten");
  } else if (hours > 0) {
    snprintf(timeText, sizeof(timeText), "%d %s",
      hours, hours == 1 ? "Stunde" : "Stunden");
  } else {
    snprintf(timeText, sizeof(timeText), "%d %s",
      minutes, minutes == 1 ? "Minute" : "Minuten");
  }

  switch (random(4)) {
    case 0:
      snprintf(output, capacity,
        "Du weißt schon, dass du noch %s warten musst, oder?", timeText);
      break;
    case 1:
      snprintf(output, capacity,
        "Noch %s. Nein, schneller tippen hilft nicht.", timeText);
      break;
    case 2:
      snprintf(output, capacity,
        "In %s darfst du wieder nerven.", timeText);
      break;
    default:
      snprintf(output, capacity,
        "Geduld. Es sind nur noch %s. Leider.", timeText);
      break;
  }
}
bool hasAdventOverride(uint8_t day) {
  if (day < 1 || day > 25) return false;
  return !overrides[5][day - 1].isEmpty();
}
uint16_t flexibleDailyCount() { return DailyPool::count(); }
const char* flexibleDailyMessage(uint16_t index) {
  return DailyPool::text(index);
}
const char* adventMessage(uint8_t day) {
  if (day < 1 || day > 25) return "Heute kein Türchen.";
  return getEntry(5, day - 1);
}
const char* randomClickComment(uint8_t clicks) {
  if (clicks <= 3) return anyEntry(1);
  if (clicks <= 6) return anyEntry(2);
  return anyEntry(3);
}
uint8_t randomClickGoal() {
  const long roll = random(100);
  if (roll < 45) return 1;
  if (roll < 70) return 2;
  if (roll < 90) return 3;
  if (roll < 97) return static_cast<uint8_t>(random(4, 7));
  return static_cast<uint8_t>(random(7, 11));
}
} // namespace Messages
