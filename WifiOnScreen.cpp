#include "WifiOnScreen.h"
#include "NetworkService.h"
#include "Config.h"
#include "ClockService.h"
#include "Utf8Ui.h"
#include <TFT_eSPI.h>
#include <WiFi.h>

namespace {
enum Page { NETWORKS, SSID_EDITOR, PASSWORD_EDITOR, NTP_EDITOR, CLOCK_EDITOR, CONNECTING, CONNECTED, FAILURE };
Page page = NETWORKS;
bool shown = false;
bool dirty = true;
bool scanning = false;
uint32_t connectionStart = 0;
uint32_t resultSince = 0;
uint32_t scanStart = 0;
int listOffset = 0;
String ssid;
String password;
String ntpText;
bool revealInput = false;
String ntpError;
String clockDigits;
String clockError;
uint32_t clockSavedAt=0;
bool leaveAfterClock=false;
bool shift = false;
bool symbols = false;
String networkNames[24];
int networkRssi[24];
int networkCount = 0;

const uint16_t BG = 0x11E5;  // Dunkelgruen (RGB565)
const uint16_t FG = 0xEF3D;
const uint16_t GOLD = 0xE5C8;
const uint16_t PANEL = 0x2B49;
const uint16_t KEY = 0x3BEB;
const uint16_t WARN = 0xB1A5;

void title(TFT_eSprite& c, const char* text) {
  c.setTextColor(GOLD, BG);
  c.setTextDatum(MC_DATUM);
  Utf8Ui::center(c,String(text),160,17,2,GOLD,BG,306);
}
void button(TFT_eSprite& c, int x, int y, int w, int h, const String& label, uint16_t fill=KEY) {
  c.fillRoundRect(x+1,y+1,w-2,h-2,4,fill);
  c.setTextColor(FG,fill);
  c.setTextDatum(MC_DATUM);
  Utf8Ui::center(c,label,x+w/2,y+h/2,2,FG,fill,w-6);
}
void startScan() {
  scanning=true;
  networkCount=0;
  listOffset=0;
  WiFi.scanDelete();
  int result=WiFi.scanNetworks(true, false);
  scanStart=millis();
  if(result==WIFI_SCAN_FAILED) {
    scanning=false;
    Serial.println("[WLAN-DISPLAY] Scan konnte nicht gestartet werden");
  }
  dirty=true;
}
void setPage(Page next) { page=next; dirty=true; }
void connect() {
  ssid.trim();
  if(ssid.length()==0) return;
  // Ein leeres Passwort ist fuer offene WLANs erlaubt.
  if(NetworkService::connectFromDisplay(ssid.c_str(), password.c_str())) {
    password=""; // Passwort nur zur Verbindungsherstellung im RAM behalten
    connectionStart=millis();
    setPage(CONNECTING);
  } else {
    setPage(FAILURE);
    resultSince=millis();
  }
}
void append(char ch) {
  String* target = page==SSID_EDITOR ? &ssid : (page==NTP_EDITOR ? &ntpText : &password);
  const size_t maxLen=(page==SSID_EDITOR) ? 32 : 63;
  if(target->length()<maxLen) *target+=ch;
  dirty=true;
}
void clockTap(int16_t x,int16_t y) {
  if(y>=208) {
    // Zurueck: vom ersten Start aus trotzdem Offline-Modus beibehalten.
    if(NetworkService::offline()) {shown=false;dirty=true;}
    else setPage(NETWORKS);
    return;
  }
  if(y<74 || y>=207) return;
  int row=(y-74)/33, col=x/106;
  if(row>3||col>2) return;
  const char* keys[4]={"123","456","789","<0S"};
  char key=keys[row][col];
  if(key=='<') {if(clockDigits.length())clockDigits.remove(clockDigits.length()-1);clockError="";}
  else if(key=='S') {
    if(clockDigits.length()!=12) {clockError="12 Ziffern eingeben";dirty=true;return;}
    int v[12];for(int i=0;i<12;i++)v[i]=clockDigits[i]-'0';
    int yy=v[0]*1000+v[1]*100+v[2]*10+v[3];
    int mo=v[4]*10+v[5],dd=v[6]*10+v[7];
    int hh=v[8]*10+v[9],mm=v[10]*10+v[11];
    if(!ClockService::setManualDateTime(yy,mo,dd,hh,mm,0)) {clockError="Datum oder Uhrzeit ungültig";dirty=true;return;}
    clockSavedAt=millis();clockError="Gespeichert!";
    // Schliessen erfolgt in update(), damit die Meldung sichtbar bleibt.
  } else if(clockDigits.length()<12) {clockDigits+=key;clockError="";}
  dirty=true;
}
void keyboardTap(int16_t x,int16_t y) {
  // Auge rechts im Passwortfeld: zeigt/versteckt die gesamte Eingabe.
  // Ohne Klartext-Modus bleibt immer das zuletzt getippte Zeichen sichtbar.
  if (page == PASSWORD_EDITOR && y >= 58 && y < 89 && x >= 273) {
    revealInput = !revealInput;
    dirty = true;
    return;
  }
  static const char* alpha[3]={"qwertyuiop","asdfghjkl;","zxcvbnm,.-"};
  static const char* numbers[3]={"1234567890","@#%&*/+=?!","_-.:;()[] "};
  if (y>=91 && y<187) {
    int row=(y-91)/32;
    int col=x/32;
    if(row<0||row>2||col<0||col>9) return;
    char ch=(symbols ? numbers[row] : alpha[row])[col];
    if(shift && ch>='a' && ch<='z') ch=(char)(ch-'a'+'A');
    append(ch);
    return;
  }
  if(y>=196) {
    if(x<62) {
      if(page==NTP_EDITOR) { shown=false; dirty=true; return; }
      setPage(NETWORKS); return;
    }
    if(x<122) {symbols=!symbols;dirty=true;return;}
    if(x<178) {shift=!shift;dirty=true;return;}
    if(x<246) {
      String& target=page==SSID_EDITOR ? ssid : (page==NTP_EDITOR ? ntpText : password);
      if(target.length()) target.remove(target.length()-1);
      dirty=true;return;
    }
    if(page==SSID_EDITOR) setPage(PASSWORD_EDITOR);
    else if(page==NTP_EDITOR) {
      if (ClockService::setNtpServer(ntpText)) { shown=false; dirty=true; }
      else { ntpError="Ungültiger NTP-Server"; dirty=true; }
    } else connect();
  }
}
} // namespace

namespace WifiOnScreen {
void begin() {
  shown = NetworkService::portalActive() && !NetworkService::connected();
  if(shown) startScan();
}
void open() {
  if(NetworkService::offline()) NetworkService::openPortal();
  shown=true;
  ssid="";password="";revealInput=false;shift=false;symbols=false;
  setPage(NETWORKS);
  startScan();
}
void close() {shown=false;dirty=true;}
void openClockEditor() {
  shown=true;
  clockDigits="";clockError="";clockSavedAt=0;
  LocalDateTime dt=ClockService::localNow();
  if(dt.valid) {
    char buf[16];snprintf(buf,sizeof(buf),"%04d%02d%02d%02d%02d",dt.year,dt.month,dt.day,dt.hour,dt.minute);
    clockDigits=buf;
  }
  setPage(CLOCK_EDITOR);
}
void openNtpEditor() {
  shown=true;
  ntpText=ClockService::ntpServer();
  ntpError="";
  shift=false; symbols=false;
  setPage(NTP_EDITOR);
}
bool visible() {return shown;}
bool takeRedrawRequest() { bool result=dirty; dirty=false; return result; }
void update() {
  if(!shown) return;
  if(page==NETWORKS && scanning) {
    int n=WiFi.scanComplete();
    if(n>=0) {
      networkCount=0;
      for(int i=0;i<n && networkCount<24;i++) {
        String name=WiFi.SSID(i);
        if(name.isEmpty()) continue;
        bool duplicate=false;
        for(int j=0;j<networkCount;j++) if(networkNames[j]==name) {duplicate=true;break;}
        if(duplicate) continue;
        networkNames[networkCount]=name;
        networkRssi[networkCount]=WiFi.RSSI(i);
        networkCount++;
      }
      WiFi.scanDelete();
      scanning=false;dirty=true;
    } else if(millis()-scanStart>15000) {scanning=false;dirty=true;}
  }
  if(page==CONNECTING) {
    if(NetworkService::connected()) {
      setPage(CONNECTED);
      resultSince=millis();
    } else if(millis()-connectionStart>20000) {
      NetworkService::openPortal();
      setPage(FAILURE);
      resultSince=millis();
    }
  }
  if(page==CONNECTED && millis()-resultSince>2200) close();
  if(page==CLOCK_EDITOR && clockSavedAt && millis()-clockSavedAt>1100) close();
  // Das WLAN-Portal bleibt nur bei fehlender Verbindung aktiv.
  // Das Display darf aber auch manuell zum Einrichten geoeffnet werden.
}

bool handleTouch(int16_t x,int16_t y) {
  if(!shown) return false;
  if(page==NETWORKS) {
    if(y>=49 && y<185) {
      int row=(y-49)/34;
      int chosen=listOffset+row;
      if(chosen>=0 && chosen<networkCount) {
        ssid=networkNames[chosen]; password="";revealInput=false;
        symbols=false;shift=false;
        setPage(PASSWORD_EDITOR);
      }
    } else if(y>=196) {
      if(x<82) {startScan();}
      else if(x<163) {if(listOffset+4<networkCount) {listOffset+=4;dirty=true;} else {listOffset=0;dirty=true;}}
      else if(x<246) {ssid="";password="";revealInput=false;symbols=false;setPage(SSID_EDITOR);}
      else {NetworkService::setOffline(true);openClockEditor();}
    }
  } else if(page==SSID_EDITOR || page==PASSWORD_EDITOR || page==NTP_EDITOR) {
    keyboardTap(x,y);
  } else if(page==CLOCK_EDITOR) {
    clockTap(x,y);
  } else if(page==FAILURE) {
    if(y>=180) {setPage(NETWORKS);startScan();}
  } else if(page==CONNECTED) {close();}
  return true;
}

void render(TFT_eSprite& c) {
  if(!shown) return;
  c.fillSprite(BG);
  c.setTextDatum(MC_DATUM);
  if(page==NETWORKS) {
    title(c,"WLAN auswählen");
    c.setTextColor(FG,BG);
    if(scanning) c.drawString("Netzwerke werden gesucht ...",160,38,2);
    if(!scanning && networkCount==0) c.drawString("Keine Netze gefunden",160,82,2);
    for(int row=0;row<4;row++) {
      int idx=listOffset+row;
      if(idx>=networkCount) break;
      int y=49+row*34;
      c.fillRoundRect(7,y,306,31,4,PANEL);
      c.setTextColor(FG,PANEL);
      c.setTextDatum(ML_DATUM);
      String name=networkNames[idx];
      if(name.length()>27) name=name.substring(0,26)+"...";
      c.drawString(name,15,y+15,2);
      c.setTextDatum(MR_DATUM);
      c.drawString(String(networkRssi[idx])+" dBm",302,y+15,1);
    }
    button(c,1,197,79,40,"Neu");
    button(c,81,197,80,40,"Mehr");
    button(c,162,197,83,40,"Manuell");
    button(c,246,197,73,40,"Offline");
  } else if(page==CLOCK_EDITOR) {
    title(c,"Datum und Uhrzeit");
    c.setTextColor(FG,BG);c.setTextDatum(MC_DATUM);
    String shownDate="____-__-__  __:__";
    const int slots[]={0,1,2,3,5,6,8,9,12,13,15,16};
    for(int i=0;i<(int)clockDigits.length() && i<12;i++) shownDate.setCharAt(slots[i],clockDigits[i]);
    c.drawString(shownDate,160,52,2);
    const char* keys[4]={"123","456","789","<0S"};
    for(int row=0;row<4;row++)for(int col=0;col<3;col++){
      char k=keys[row][col];
      String label=k=='<'?"DEL":(k=='S'?"Speichern":String(k));
      button(c,col*106,74+row*33,106,32,label,k=='S'?WARN:KEY);
    }
    if(clockError.length()) Utf8Ui::center(c,clockError,160,205,1,WARN,BG,310);
    button(c,0,218,320,22,"Zurück");
  } else if(page==SSID_EDITOR || page==PASSWORD_EDITOR || page==NTP_EDITOR) {
    bool isSsid=page==SSID_EDITOR;
    bool isNtp=page==NTP_EDITOR;
    title(c,isNtp ? "NTP-Server bearbeiten" : (isSsid ? "WLAN-Name eingeben" : "WLAN-Passwort"));
    c.setTextColor(FG,BG);
    c.setTextDatum(MC_DATUM);
    if(!isSsid && !isNtp) {
      String shortName=ssid;
      if(shortName.length()>26) shortName=shortName.substring(0,25)+"...";
      c.drawString(shortName,160,40,2);
    }
    String shownValue=isSsid ? ssid : String("");
    if(!isSsid && !isNtp) {
      if (revealInput) {
        shownValue = password;
      } else {
        shownValue = "";
        for (size_t i = 0; i < password.length(); ++i) {
          // Wie gewuenscht: letztes Zeichen dauerhaft lesbar.
          shownValue += (i + 1 == password.length()) ? password[i] : '*';
        }
      }
    }
    if (isNtp) shownValue=ntpText;
    const bool isPassword = !isSsid && !isNtp;
    // Rechts im Eingabefeld bleibt ein eigenes Touch-Ziel fuer das Auge frei.
    const int valueMaxWidth = isPassword ? 241 : 293;
    String visibleValue = shownValue + "_";
    // Links kuerzen, damit das Ende mit dem zuletzt getippten Zeichen sichtbar bleibt.
    c.setTextFont(2);
    while (visibleValue.length() > 1 && c.textWidth(visibleValue, 2) > valueMaxWidth) {
      visibleValue.remove(0, 1);
    }
    if (visibleValue.length() < shownValue.length()+1) visibleValue = "..." + visibleValue;
    while (visibleValue.length() > 4 && c.textWidth(visibleValue, 2) > valueMaxWidth) {
      visibleValue.remove(3, 1);
    }
    c.fillRoundRect(5,58,310,30,4,PANEL);
    c.setTextColor(FG,PANEL);
    c.setTextDatum(isPassword ? ML_DATUM : MC_DATUM);
    c.drawString(visibleValue,isPassword ? 14 : 160,73,2);
    if (isPassword) {
      c.fillRoundRect(274,59,40,28,4,KEY);
      c.setTextColor(FG,KEY);
      c.setTextDatum(MC_DATUM);
      c.drawString(revealInput ? "ZU" : "AUGE",294,73,1);
    }
    const char* alpha[3]={"qwertyuiop","asdfghjkl;","zxcvbnm,.-"};
    const char* numbers[3]={"1234567890","@#%&*/+=?!","_-.:;()[] "};
    for(int row=0;row<3;row++) for(int col=0;col<10;col++) {
      char ch=(symbols ? numbers[row] : alpha[row])[col];
      if(shift && ch>='a' && ch<='z') ch=(char)(ch-'a'+'A');
      String key=(ch==' ' ? "SP" : String(ch));
      button(c,col*32,91+row*32,32,31,key);
    }
    button(c,0,197,62,41,"Zurück");
    button(c,62,197,60,41,symbols?"ABC":"123");
    button(c,122,197,56,41,shift?"abc":"SHIFT");
    button(c,178,197,68,41,"DEL");
    button(c,246,197,74,41,isSsid?"Weiter":(isNtp?"Speich.":"OK"),WARN);
    if (isNtp && ntpError.length()) {
      c.setTextColor(WARN,BG);
      Utf8Ui::center(c,ntpError,160,52,1,WARN,BG,290);
    }
  } else {
    title(c,page==CONNECTING?"Verbinde WLAN ...":page==CONNECTED?"WLAN verbunden":"Verbindung fehlgeschlagen");
    c.setTextColor(FG,BG);
    c.drawString(ssid,160,95,2);
    if(page==CONNECTING) c.drawString("Bitte kurz warten",160,130,2);
    if(page==CONNECTED) c.drawString("Kalender startet normal",160,130,2);
    if(page==FAILURE) {
      c.drawString("Passwort oder WLAN prüfen",160,130,2);
      button(c,45,190,230,43,"Erneut versuchen");
    }
  }
}
} // namespace WifiOnScreen
