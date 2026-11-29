#include "Display.h"
#include "AppState.h"
#include "Calendar.h"
#include "Config.h"
#include "Messages.h"
#include "NetworkService.h"
#include "ClockService.h"
#include "Holiday.h"
#include "WifiOnScreen.h"
#include "UserSettings.h"
#include "Utf8Ui.h"
#include <TFT_eSPI.h>

namespace {
TFT_eSPI tft;
TFT_eSprite canvas(&tft);
uint16_t bg, face, ink, paper, border;

constexpr int PAPER_X=27, PAPER_Y=143, PAPER_W=266, PAPER_H=80;
constexpr int TEXT_W=244, TEXT_H=68, TEXT_CENTER_X=160, TEXT_CENTER_Y=183;
constexpr uint8_t MAX_LINES=8;

// TFT_eSPI Standard-Schriften besitzen nicht auf allen CYD-Varianten
// Umlaute. Ein kleiner UTF-8-fähiger 5x7-Rasterzeichner bietet
// ÄÖÜäöüß unabhängig von zusätzlichen Fontdateien.
uint32_t nextChar(const char*& p) {
  const uint8_t c = (uint8_t)*p++;
  if (c < 0x80) return c;
  if ((c & 0xE0) == 0xC0 && *p) {
    uint32_t result = ((uint32_t)(c & 0x1F) << 6) | ((uint8_t)*p++ & 0x3F);
    return result;
  }
  if ((c & 0xF0) == 0xE0 && p[0] && p[1]) {
    uint32_t result = ((uint32_t)(c & 0x0F) << 12) |
      (((uint8_t)p[0] & 0x3F) << 6) | ((uint8_t)p[1] & 0x3F);
    p += 2;
    return result;
  }
  return '?';
}

int glyphCount(const String& text) {
  const char* p = text.c_str();
  int n = 0;
  while (*p) { nextChar(p); ++n; }
  return n;
}

// Zeilen der Sonderzeichen als 5 Pixel breite Bitmasken, oben zuerst.
const uint8_t* specialGlyph(uint32_t c) {
  static const uint8_t ae[] = {0x0A,0x00,0x0E,0x11,0x1F,0x11,0x11,0x00};
  static const uint8_t oe[] = {0x0A,0x00,0x0E,0x11,0x11,0x11,0x0E,0x00};
  static const uint8_t ue[] = {0x0A,0x00,0x11,0x11,0x11,0x13,0x0D,0x00};
  static const uint8_t AE[] = {0x0A,0x00,0x0E,0x11,0x1F,0x11,0x11,0x00};
  static const uint8_t OE[] = {0x0A,0x00,0x0E,0x11,0x11,0x11,0x0E,0x00};
  static const uint8_t UE[] = {0x0A,0x00,0x11,0x11,0x11,0x11,0x0E,0x00};
  static const uint8_t eszett[] = {0x0E,0x11,0x12,0x1C,0x12,0x11,0x16,0x00};
  switch(c) {
    case 0xE4: return ae; case 0xF6: return oe; case 0xFC: return ue;
    case 0xC4: return AE; case 0xD6: return OE; case 0xDC: return UE;
    case 0xDF: return eszett;
    default: return nullptr;
  }
}

void textLine(const String& text, int centerX, int topY, uint8_t size,
              uint16_t fg, uint16_t background) {
  int x = centerX - glyphCount(text) * 6 * size / 2;
  const char* p = text.c_str();
  while (*p) {
    uint32_t cp = nextChar(p);
    const uint8_t* glyph = specialGlyph(cp);
    if (glyph) {
      for (int row=0;row<8;row++) for(int col=0;col<5;col++) {
        if (glyph[row] & (0x10 >> col))
          canvas.fillRect(x+col*size, topY+row*size, size, size, fg);
      }
    } else if (cp >= 32 && cp <= 126) {
      canvas.drawChar(x, topY, (uint16_t)cp, fg, background, size);
    } else {
      canvas.drawChar(x, topY, '?', fg, background, size);
    }
    x += 6 * size;
  }
}

bool wrapUtf8(const char* text, int width, int height, uint8_t size,
              String lines[], int& count) {
  count=0;
  if (!text || !*text) return false;
  String remaining(text);
  remaining.trim();
  const int maxChars = width / (6*size);
  if (maxChars <= 0) return false;
  while (remaining.length()) {
    if (count >= MAX_LINES) return false;
    String line;
    while (remaining.length()) {
      int pos = remaining.indexOf(' ');
      String word = pos < 0 ? remaining : remaining.substring(0,pos);
      String test = line.length() ? line + " " + word : word;
      if (glyphCount(test) > maxChars) {
        if (!line.length()) return false;
        break;
      }
      line = test;
      remaining = pos < 0 ? "" : remaining.substring(pos+1);
      remaining.trim();
    }
    if (!line.length()) return false;
    lines[count++] = line;
    if (count*9*size > height) return false;
  }
  return count > 0;
}

void fittedText(const char* text, int centerX, int centerY,
                int width, int height, uint16_t fg, uint16_t background) {
  if (!text || !*text) return;
  String lines[MAX_LINES]; int count=0;
  for (int size=4;size>=1;size--) {
    if (!wrapUtf8(text,width,height,size,lines,count)) continue;
    int lineHeight=9*size;
    int top=centerY-(count*lineHeight)/2;
    for(int i=0;i<count;i++)
      textLine(lines[i],centerX,top+i*lineHeight,(uint8_t)size,fg,background);
    return;
  }
  Serial.println("[DISPLAY] Text ist zu lang");
}

void textOnPaper(const char* value) {
  fittedText(value,TEXT_CENTER_X,TEXT_CENTER_Y,TEXT_W,TEXT_H,ink,paper);
}

// Nikolaus: am 6. Dezember bekommt der Smiley eine Weihnachtsmuetze.
// Die Muetze liegt ueber der Stirn, verdeckt aber weder Augen noch Schild.
void nikolausHat() {
  if (!Calendar::active() || !Calendar::opened() || Calendar::day() != 6) return;
  const uint16_t red = tft.color565(186, 40, 39);
  const uint16_t redShadow = tft.color565(133, 25, 27);
  const uint16_t white = tft.color565(246, 239, 221);
  // Zipfel leicht nach rechts umgelegt
  canvas.fillTriangle(106, 47, 152, 4, 208, 48, red);
  canvas.fillTriangle(151, 5, 194, 18, 224, 40, red);
  canvas.drawLine(152, 8, 218, 39, redShadow);
  canvas.fillCircle(224, 41, 11, white);
  canvas.fillRoundRect(106, 39, 104, 16, 7, white);
}

void head() {
  canvas.fillCircle(160, 78, 59, face);
  nikolausHat();
  const Holiday::Type holiday = Holiday::identify(ClockService::localNow());
  if(holiday == Holiday::NEWYEAR) {
    // Am Neujahrstag wirkt er krank und hat verdrehte Augen.
    canvas.fillCircle(137,65,10,TFT_WHITE);
    canvas.fillCircle(183,65,10,TFT_WHITE);
    canvas.fillCircle(132,71,4,ink);
    canvas.fillCircle(188,58,4,ink);
    canvas.fillEllipse(160,106,13,8,ink);
    canvas.fillRoundRect(154,108,12,12,3,tft.color565(94,164,76));
    return;
  }
  if (app.mood == SLEEPING) {
    canvas.drawLine(124, 67, 144, 67, ink);
    canvas.drawLine(176, 67, 196, 67, ink);
    canvas.drawLine(147, 104, 173, 104, ink);
    canvas.setTextFont(2); canvas.setTextSize(1);
    canvas.setTextDatum(TL_DATUM);
    canvas.setTextColor(face, bg);
    canvas.drawString("Z", 215, 25);
    canvas.drawString("z", 229, 14);
    canvas.drawString("z", 239, 5);
    return;
  }
  if (app.mood == RELAXED) {
    canvas.drawLine(125,68,145,72,ink);
    canvas.drawLine(175,72,195,68,ink);
    canvas.drawLine(145,101,153,105,ink);
    canvas.drawLine(153,105,167,105,ink);
    canvas.drawLine(167,105,175,101,ink);
    return;
  }
  // 25. Dezember: Das erste Mal wirklich froh. Das Adventsfinale!
  // Auch nach Beruehrungen bleibt der wache Smiley freundlich.
  if (Calendar::opened() && Calendar::day() == 25) {
    canvas.fillCircle(137,68,5,ink);
    canvas.fillCircle(183,68,5,ink);
    // Deutlich nach oben gezogene Mundwinkel: breites Laecheln.
    for (int offset=0; offset<3; ++offset) {
      canvas.drawLine(135,99+offset,145,109+offset,ink);
      canvas.drawLine(145,109+offset,160,115+offset,ink);
      canvas.drawLine(160,115+offset,175,109+offset,ink);
      canvas.drawLine(175,109+offset,185,99+offset,ink);
    }
    return;
  }
  // Unterschiedliche Mimiken, jeweils mit eigener Augen- und Mundform.
  const int e = app.expression % 9;
  if (app.blinking) {
    canvas.drawFastHLine(125,65,21,ink);
    canvas.drawFastHLine(175,65,21,ink);
  } else {
    switch(e) {
      case 0: // genervt
        canvas.drawFastHLine(125,65,21,ink); canvas.drawFastHLine(175,65,21,ink); break;
      case 1: // misstrauisch
        canvas.drawLine(125,60,145,70,ink); canvas.drawLine(175,70,195,60,ink); break;
      case 2: // traurig
        canvas.fillCircle(137,68,4,ink); canvas.fillCircle(183,68,4,ink); break;
      case 3: // Augenrollen
        canvas.fillCircle(137,67,12,TFT_WHITE); canvas.fillCircle(183,67,12,TFT_WHITE);
        canvas.fillCircle(137,58,5,ink); canvas.fillCircle(183,58,5,ink); break;
      case 4: // irritiert
        canvas.fillCircle(137,65,5,ink); canvas.fillCircle(183,65,5,ink);
        canvas.drawLine(124,48,146,43,ink); canvas.drawLine(176,45,196,52,ink); break;
      case 5: // wuetend
        canvas.drawLine(125,55,146,67,ink); canvas.drawLine(175,67,196,55,ink);
        canvas.fillCircle(139,71,3,ink); canvas.fillCircle(181,71,3,ink); break;
      case 6: // ungläubig
        canvas.fillCircle(137,65,8,TFT_WHITE); canvas.fillCircle(183,65,8,TFT_WHITE);
        canvas.fillCircle(137,65,3,ink); canvas.fillCircle(183,65,3,ink); break;
      case 7: // winkend/ironisch freundlich
        canvas.drawLine(125,69,145,63,ink); canvas.drawLine(175,63,195,69,ink); break;
      default: // angeekelt
        canvas.drawLine(125,67,145,63,ink); canvas.drawLine(175,63,195,67,ink); break;
    }
  }
  switch(e) {
    case 2: case 5:
      canvas.drawLine(145,108,155,101,ink); canvas.drawLine(155,101,165,101,ink);
      canvas.drawLine(165,101,175,108,ink); break;
    case 4: case 6:
      canvas.drawCircle(160,104,7,ink); break;
    case 7:
      canvas.drawLine(144,101,152,107,ink); canvas.drawLine(152,107,168,107,ink);
      canvas.drawLine(168,107,176,101,ink); break;
    case 8:
      canvas.drawLine(143,104,151,108,ink); canvas.drawLine(151,108,159,103,ink);
      canvas.drawLine(159,103,167,108,ink); canvas.drawLine(167,108,177,104,ink); break;
    default:
      canvas.drawLine(145,103,175,103,ink); break;
  }

}

void hands() {
  canvas.fillEllipse(31,167,13,19,face);
  canvas.fillCircle(37,150,7,face);
  canvas.fillEllipse(289,167,13,19,face);
  canvas.fillCircle(283,150,7,face);
  canvas.drawLine(25,170,32,174,ink);
  canvas.drawLine(288,174,295,170,ink);
}

// Minimalistische Weihnachtsmotive, hinter dem Smiley und dem Zettel.
// Tag 1: Kerze. An den uebrigen Tagen wechseln die Motive.
void ornamentCandle(int x,int y) {
  const uint16_t gold=tft.color565(248,184,69);
  const uint16_t flame=tft.color565(255,227,116);
  canvas.fillRoundRect(x-9,y,18,44,3,tft.color565(218,224,211));
  canvas.drawFastVLine(x,y-7,8,ink);
  canvas.fillTriangle(x,y-23,x-7,y-8,x+7,y-8,gold);
  canvas.fillCircle(x,y-11,4,flame);
  canvas.fillEllipse(x,y+45,22,5,tft.color565(45,105,58));
}
void ornamentTree(int x,int y) {
  const uint16_t green=tft.color565(31,123,65);
  const uint16_t dark=tft.color565(23,87,50);
  canvas.fillRect(x-4,y+35,8,16,tft.color565(118,72,44));
  canvas.fillTriangle(x,y-39,x-31,y+22,x+31,y+22,green);
  canvas.fillTriangle(x,y-14,x-35,y+39,x+35,y+39,dark);
  canvas.fillCircle(x-10,y+2,3,tft.color565(235,185,78));
  canvas.fillCircle(x+14,y+26,3,tft.color565(218,71,61));
  canvas.fillCircle(x-15,y+29,3,tft.color565(235,185,78));
  canvas.fillCircle(x,y-42,4,tft.color565(247,219,121));
}
void ornamentWreath(int x,int y) {
  const uint16_t green=tft.color565(34,119,64);
  for (int k=0;k<16;k++) {
    float a=k*6.2831853f/16;
    canvas.fillCircle(x+(int)(cosf(a)*26),y+(int)(sinf(a)*26),9,green);
  }
  canvas.fillCircle(x,y,17,bg);
  canvas.fillCircle(x-21,y-15,4,tft.color565(218,66,57));
  canvas.fillCircle(x+24,y+10,4,tft.color565(218,66,57));
  canvas.fillTriangle(x-7,y+22,x-20,y+43,x+1,y+30,tft.color565(207,62,56));
  canvas.fillTriangle(x+7,y+22,x+20,y+43,x-1,y+30,tft.color565(207,62,56));
}
void ornamentStar(int x,int y) {
  const uint16_t gold=tft.color565(245,197,75);
  for(int i=0;i<5;i++) {
    float a=-1.5707963f+i*6.2831853f/5;
    float b=a+6.2831853f/5;
    canvas.drawLine(x+(int)(cosf(a)*29),y+(int)(sinf(a)*29),
                    x+(int)(cosf(b)*29),y+(int)(sinf(b)*29),gold);
    canvas.drawLine(x,y,x+(int)(cosf(a)*29),y+(int)(sinf(a)*29),gold);
  }
  canvas.fillCircle(x,y,5,gold);
}
void ornamentGift(int x,int y) {
  const uint16_t red=tft.color565(166,53,58);
  const uint16_t gold=tft.color565(239,190,86);
  canvas.fillRoundRect(x-26,y-12,52,45,4,red);
  canvas.fillRect(x-5,y-12,10,45,gold);
  canvas.fillRect(x-29,y-16,58,10,gold);
  canvas.drawCircle(x-10,y-22,9,gold);
  canvas.drawCircle(x+10,y-22,9,gold);
}
void holidayDecor() {
  const LocalDateTime date = ClockService::localNow();
  if (!date.valid) return;
  const Holiday::Type holiday = Holiday::identify(date);
  if (holiday == Holiday::NEWYEAR_EVE) {
    const uint16_t gold=tft.color565(240,192,78);
    // Stilisiertes Sektglas links; Rakete rechts (nur Comic-Dekoration).
    canvas.drawLine(39,40,39,88,gold);
    canvas.drawLine(24,88,54,88,gold);
    canvas.drawLine(25,44,53,44,gold);
    canvas.drawLine(25,44,32,66,gold);
    canvas.drawLine(53,44,46,66,gold);
    canvas.drawLine(32,66,46,66,gold);
    canvas.fillTriangle(262,40,280,40,271,13,tft.color565(212,61,54));
    canvas.fillRect(262,41,18,48,gold);
    canvas.drawLine(271,89,271,103,paper);
  }
  if (holiday == Holiday::NEWYEAR) {
    // Gruenliche Wangen und dezente schwankende Sterne.
    canvas.fillCircle(91,94,9,tft.color565(79,147,70));
    canvas.fillCircle(229,94,9,tft.color565(79,147,70));
  }
  if (holiday == Holiday::VALENTINE) {
    const uint16_t red = tft.color565(213,74,99);
    canvas.fillCircle(40,55,12,red); canvas.fillCircle(62,55,12,red);
    canvas.fillTriangle(28,59,74,59,51,88,red);
  }
  if (holiday == Holiday::HALLOWEEN) {
    const uint16_t orange=tft.color565(223,115,43);
    canvas.fillEllipse(48,75,28,25,orange);
    canvas.fillTriangle(32,72,40,72,36,60,ink);
    canvas.fillTriangle(55,72,63,72,59,60,ink);
    canvas.drawLine(32,86,64,86,ink);
  }
  if (holiday == Holiday::EASTER) {
    canvas.fillEllipse(50,78,23,31,tft.color565(196,170,215));
    canvas.drawLine(35,77,66,77,paper);
    canvas.drawLine(34,86,65,86,paper);
  }
  if (holiday == Holiday::APRIL_FOOLS) {
    canvas.fillCircle(48,75,18,tft.color565(246,204,79));
    canvas.drawLine(48,63,48,80,ink);
    canvas.fillCircle(48,88,2,ink);
  }
}
void adventDecor() {
  if (!Calendar::active() || !Calendar::opened()) return;
  const uint8_t day = Calendar::day();
  const int x = (day % 2) ? 49 : 271;
  const int y = 72;
  // Erster Tag: Kerze. Danach abwechselnd Tannenbaum, Kranz, Stern, Geschenk.
  switch ((day-1)%5) {
    case 0: ornamentCandle(x,y-10); break;
    case 1: ornamentTree(x,y); break;
    case 2: ornamentWreath(x,y); break;
    case 3: ornamentStar(x,y); break;
    default: ornamentGift(x,y); break;
  }
}

// Die geschlossene Adventstuer ist eine eigene Szene, ohne Gesicht und Zettel.
// Der Charakter wird erst hinter der geoeffneten Tuer sichtbar.
// Tuerblatt ueberdeckt im geschlossenen Zustand das ganze 320x240-Display.
// So kann der Smiley an keinem Rand vor der Oeffnungsanimation sichtbar werden.
constexpr int DOOR_X = 0, DOOR_Y = 0, DOOR_W = SCREEN_WIDTH, DOOR_H = SCREEN_HEIGHT;

void drawDoor(uint16_t width = DOOR_W) {
  if (width < 2) return;
  const int w = width;
  const uint16_t outer = tft.color565(105,43,39);
  const uint16_t red = tft.color565(175,62,55);
  const uint16_t redDark = tft.color565(120,40,39);
  const uint16_t gold = tft.color565(237,192,91);
  canvas.fillRect(0,0,w,DOOR_H,outer);
  if (w>8) canvas.fillRect(5,5,w-10,DOOR_H-10,red);
  if (w>24) {
    canvas.drawRect(12,12,w-24,DOOR_H-24,gold);
    canvas.drawRect(17,17,w-34,DOOR_H-34,redDark);
  }
  // Elemente behalten beim Aufschieben ihre Position auf dem Tuerblatt.
  // Der Viewport schneidet sie entlang der sich bewegenden Tuerkante ab.
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextColor(gold, red);
  canvas.setTextFont(2); canvas.setTextSize(1);
  canvas.drawString("ANTI-ADVENT",160,35);
  char number[4];
  snprintf(number,sizeof(number),"%02u",Calendar::day());
  canvas.setTextFont(4); canvas.setTextSize(2);
  canvas.drawString(number,160,162);
  canvas.setTextSize(1);
  canvas.setTextFont(2);
  canvas.drawString("ANTIPPEN",160,212);
}

// Die Luke ist eine waagerecht zur Seite gleitende Schiebetuer.
// 0 = geschlossen, 100 = komplett offen.
void drawHatch(uint8_t openingPercent) {
  const int x = 100, y = 77, w = 120, h = 42;
  const uint16_t gold = tft.color565(237, 192, 91);
  const uint16_t dark = tft.color565(20, 20, 22);
  const uint16_t panel = tft.color565(135, 43, 40);
  const uint16_t highlight = tft.color565(188, 73, 59);

  // Diese Luke wird auch im geschlossenen Zustand immer gezeichnet.
  // Rahmen bleibt statisch; nur das rote Schieberpaneel bewegt sich.
  canvas.fillRoundRect(x-4, y-4, w+8, h+8, 4, gold);
  canvas.fillRect(x, y, w, h, dark);
  canvas.drawFastHLine(x + 3, y + 3, w - 6, gold);
  canvas.drawFastHLine(x + 3, y + h - 4, w - 6, gold);

  // Die Augen liegen hinter der Luke und werden langsam freigelegt.
  canvas.drawFastHLine(x+27, y+20, 21, gold);
  canvas.drawFastHLine(x+72, y+20, 21, gold);

  // Paneel gleitet nach rechts aus der Sichtoeffnung.
  // Durch Clipping auf die Fensterbreite bleibt die Tuer kompakt.
  int shift = (w * openingPercent) / 100;
  int covered = w - shift;
  if (covered > 0) {
    canvas.fillRect(x + shift, y, covered, h, panel);
    canvas.fillRect(x + shift, y + 4, covered, 3, highlight);
    canvas.fillRect(x + shift, y + h - 7, covered, 2, highlight);
    // Griff bleibt an der verschiebbaren Vorderkante.
    if (covered >= 18) {
      canvas.fillRoundRect(x + shift + 8, y + 12, 5, 18, 2, gold);
    }
  }
}

void drawSpeechBubble(const char* text) {
  const int x=18,y=132,w=284,h=98;
  canvas.fillTriangle(154,y+3,177,y-17,187,y+3,paper);
  canvas.fillRoundRect(x,y,w,h,11,paper);
  canvas.drawRoundRect(x,y,w,h,11,border);
  fittedText(text,160,y+h/2,258,82,ink,paper);
}

const char* currentText() {
  if (app.mood == SLEEPING) return nullptr; // bewusst leeres Schild
  if (app.mood == RELAXED) return "Endlich Ruhe.";
  if (app.noticeText) return app.noticeText;
  if (Calendar::pending()) return Calendar::doorLabel();
  return app.displayedText;
}
}


void gearIcon() {
  // Absichtlich winzig und unaufdringlich, aber 48x48 Touch-Zielflaeche.
  canvas.fillRoundRect(284, 7, 29, 29, 6, tft.color565(54,54,56));
  canvas.drawCircle(298, 21, 9, paper);
  canvas.drawCircle(298, 21, 4, paper);
  for(int i=0;i<8;i++) {
    float a = i * 0.785398f;
    int dx = (int)roundf(cosf(a)*12), dy=(int)roundf(sinf(a)*12);
    canvas.fillCircle(298+dx,21+dy,2,paper);
  }
}
void drawSettings() {
  canvas.fillSprite(bg);
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextFont(2); canvas.setTextSize(1);
  canvas.setTextColor(face,bg);
  canvas.drawString("EINSTELLUNGEN",150,15,2);
  canvas.setTextColor(paper,bg);
  canvas.drawString(NetworkService::connected() ? "WLAN verbunden" :
       (NetworkService::portalActive() ? "WLAN-Einrichtung aktiv" : "WLAN getrennt"),160,43,2);
  canvas.drawString(String("IP: ") + NetworkService::currentIp(),160,63,2);
  String ntp = ClockService::ntpServer();
  if(ntp.length()>35) ntp = ntp.substring(0,34) + "...";
  canvas.drawString(String("NTP: ") + ntp,160,84,2);

  const uint16_t panel=tft.color565(42,91,67);
  canvas.fillRoundRect(7,101,149,35,6,panel);
  canvas.fillRoundRect(164,101,149,35,6,panel);
  canvas.setTextColor(paper,panel);
  Utf8Ui::center(canvas,"NTP ändern",81,118,2,paper,panel,142);
  Utf8Ui::center(canvas,"WLAN auswählen",238,118,2,paper,panel,142);
  canvas.fillRoundRect(7,140,306,35,6,panel);
  Utf8Ui::center(canvas,"Datum / Uhrzeit einstellen (ohne WLAN)",160,158,2,paper,panel,295);
  const uint16_t red=tft.color565(130,48,44);
  canvas.fillRoundRect(25,183,270,35,6,red);
  canvas.setTextColor(TFT_WHITE,red);
  Utf8Ui::center(canvas,app.wifiResetConfirm ? "Nochmals tippen: WLAN löschen" : "WLAN neu einrichten",160,200,2,TFT_WHITE,red,260);
  canvas.fillCircle(297,20,15,tft.color565(70,70,72));
  canvas.drawLine(290,13,304,27,paper);
  canvas.drawLine(304,13,290,27,paper);
}

namespace Display {
void bootScreen();
bool pwmAvailable = false;
uint8_t requestedBrightness = 255;
uint8_t appliedBrightness = 254;
uint32_t brightnessCheckedAt = 0;
void refreshBrightness();

bool begin() {
  // Das Panel darf keine undefinierten RAM-Inhalte zeigen.
  // Die Beleuchtung bleibt bis zum ersten fertigen Frame AUS.
  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, LOW);
  tft.init();
  // TFT_eSPI kann TFT_BL beim Initialisieren selbst aktivieren.
  digitalWrite(BACKLIGHT_PIN, LOW);
  tft.setRotation(1); // bewaehrte ST7789-Einstellung
  Serial.printf("[DISPLAY] %d x %d\n", tft.width(), tft.height());
  if (tft.width() != SCREEN_WIDTH || tft.height() != SCREEN_HEIGHT) {
    Serial.println("[DISPLAY] Warnung: Rotation oder Treiber pruefen");
  }
  bg = tft.color565(12,49,34); // Dunkelgruen statt Schwarz
  face = tft.color565(245,200,65);
  ink = TFT_BLACK;
  paper = tft.color565(238,226,199);
  border = tft.color565(170,155,123);
  canvas.setColorDepth(8);
  if (!canvas.createSprite(SCREEN_WIDTH,SCREEN_HEIGHT)) {
    Serial.println("[DISPLAY] Kein RAM fuer Sprite");
    return false;
  }
  // PWM vorbereiten, noch ohne sichtbares Bild.
  pwmAvailable = ledcAttach(BACKLIGHT_PIN, 5000, 8);
  if (pwmAvailable) ledcWrite(BACKLIGHT_PIN, 0);
  else {
    Serial.println("[DISPLAY] Warnung: PWM nicht verfuegbar");
    digitalWrite(BACKLIGHT_PIN, LOW);
  }
  // Sofort einen fertigen Boot-Bildschirm zeichnen, BEVOR WLAN startet.
  bootScreen();
  brightness(BRIGHTNESS_AWAKE);
  return true;
}
void brightness(uint8_t value) {
  requestedBrightness = value;
  // 255/180/75 sind die drei Charakterprofile aus der bestehenden Firmware.
  refreshBrightness();
}
void refreshBrightness() {
  const uint32_t now=millis();
  // Bei Aenderung sofort anwenden, sonst nur etwa jede Sekunde pruefen.
  static uint8_t previousRequest=254;
  if(requestedBrightness==previousRequest && now-brightnessCheckedAt<1000UL) return;
  brightnessCheckedAt=now;
  previousRequest=requestedBrightness;
  uint8_t target=requestedBrightness;
  if(requestedBrightness==BRIGHTNESS_AWAKE) target=UserSettings::awake();
  else if(requestedBrightness==BRIGHTNESS_RELAX) target=UserSettings::relax();
  else if(requestedBrightness==BRIGHTNESS_SLEEP) target=UserSettings::sleep();
  LocalDateTime dt=ClockService::localNow();
  if(UserSettings::nightEnabled() && dt.valid) {
    uint8_t from=UserSettings::nightStart(),to=UserSettings::nightEnd();
    bool active=from>to ? (dt.hour>=from||dt.hour<to) :
                (from<to && dt.hour>=from && dt.hour<to);
    if(active) target=min(target, UserSettings::nightBrightness());
  }
  if(target==appliedBrightness) return;
  appliedBrightness=target;
  if(pwmAvailable)ledcWrite(BACKLIGHT_PIN,target);
  else digitalWrite(BACKLIGHT_PIN,target?HIGH:LOW);
}
void bootScreen() {
  canvas.fillSprite(bg);
  canvas.fillCircle(160, 69, 49, face);
  canvas.drawFastHLine(126, 61, 20, ink);
  canvas.drawFastHLine(174, 61, 20, ink);
  canvas.drawFastHLine(147, 91, 26, ink);
  fittedText("Ich starte ja schon. Drängel nicht.",160,149,290,37,paper,bg);
  canvas.pushSprite(0,0);
}
void bootStep(const char* step) {
  canvas.fillRect(0,184,SCREEN_WIDTH,49,bg);
  fittedText(step,160,208,295,38,paper,bg);
  canvas.pushSprite(0,0);
  Serial.printf("[BOOT] %s\n", step);
}
void render() {
  if (WifiOnScreen::visible()) {
    WifiOnScreen::render(canvas);
    canvas.pushSprite(0,0);
    return;
  }
  if (app.settingsOpen) {
    drawSettings();
    canvas.pushSprite(0,0);
    return;
  }
  canvas.fillSprite(bg);

  if (Calendar::pending() || app.doorEffect == DOOR_HATCH) {
    drawDoor();
    if (app.doorEffect != DOOR_HATCH) drawHatch(0);
    else {
      const uint32_t elapsed = millis() - app.doorEffectSince;
      uint8_t opening = 0;
      if (elapsed < HATCH_SLIDE_MS)
        opening = static_cast<uint8_t>(100UL*elapsed/HATCH_SLIDE_MS);
      else if (elapsed < HATCH_DURATION_MS-HATCH_SLIDE_MS)
        opening = 100;
      else if (elapsed < HATCH_DURATION_MS)
        opening = static_cast<uint8_t>(100UL*(HATCH_DURATION_MS-elapsed)/HATCH_SLIDE_MS);
      drawHatch(opening);
      if (elapsed >= HATCH_SLIDE_MS &&
          elapsed < HATCH_DURATION_MS-HATCH_SLIDE_MS)
        drawSpeechBubble(app.hatchMessage);
    }
  } else {
    adventDecor(); // Ganz hinten, hinter dem Gesicht
    holidayDecor();
    head();
    canvas.fillRoundRect(PAPER_X,PAPER_Y,PAPER_W,PAPER_H,9,paper);
    canvas.drawRoundRect(PAPER_X,PAPER_Y,PAPER_W,PAPER_H,9,border);
    textOnPaper(currentText());
    hands();
    // Selbstgespraeche sind eigenstaendige kleine Sprechblasen.
    // Die Bauchbinde bleibt dabei unveraendert.
    if (app.ambientText && app.mood == AWAKE) {
      const uint16_t balloon = tft.color565(245,235,210);
      canvas.fillRoundRect(4,5,130,47,7,balloon);
      canvas.fillTriangle(89,52,104,52,112,65,balloon);
      fittedText(app.ambientText,69,28,120,42,ink,balloon);
    }

    if (app.doorEffect == DOOR_OPENING) {
      uint32_t elapsed=millis()-app.doorEffectSince;
      if (elapsed>DOOR_OPEN_DURATION_MS) elapsed=DOOR_OPEN_DURATION_MS;
      uint16_t width = static_cast<uint16_t>(
        (static_cast<uint32_t>(DOOR_W)*(DOOR_OPEN_DURATION_MS-elapsed)) /
        DOOR_OPEN_DURATION_MS);
      if (width>0) {
        // Tuerblatt, Schiebeluke und Zahl bilden ein gemeinsames Objekt.
        // Der Viewport schneidet ALLE Elemente an der bewegten Tuerkante ab.
        canvas.setViewport(0,0,width,DOOR_H,true);
        drawDoor(width);
        drawHatch(0);
        canvas.resetViewport();
      }
    }
  }
  gearIcon();
  canvas.pushSprite(0,0);
}
}
