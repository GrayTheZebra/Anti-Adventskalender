#include "WebInterface.h"
#include "Messages.h"
#include "DailyPool.h"
#include "BackupService.h"
#include "Character.h"
#include "Calendar.h"
#include "ClockService.h"
#include "NetworkService.h"
#include "UserSettings.h"
#include "Display.h"
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

namespace {
WebServer server(80);
File uploadFile;
bool uploadError=false;
String uploadProblem;
const char* UPLOAD_PATH="/upload.tmp";

String html(const String& s) {
  String o;o.reserve(s.length()+20);
  for(size_t i=0;i<s.length();i++)switch(s[i]) {
    case '&':o+="&amp;";break;case '<':o+="&lt;";break;
    case '>':o+="&gt;";break;case '"':o+="&quot;";break;
    case '\'':o+="&#39;";break;default:o+=s[i];
  }
  return o;
}
String page(const String& title) {
  return "<!doctype html><html lang='de'><head><meta charset='utf-8'>"
         "<meta name='viewport' content='width=device-width,initial-scale=1'>"
         "<style>body{font-family:system-ui;background:#122b21;color:#f4e8d1;max-width:950px;margin:20px auto;padding:0 12px}"
         "a{color:#f3ca67}nav a{margin-right:15px;display:inline-block;margin-bottom:12px}"
         "article{background:#214334;padding:13px;border-radius:10px;margin:12px 0}"
         "input,textarea,select{box-sizing:border-box;width:100%;font:inherit;padding:9px;border-radius:7px;border:1px solid #bbb}"
         "textarea{min-height:75px}button{background:#e5be63;border:0;border-radius:6px;padding:10px 13px;margin:6px 6px 0 0;cursor:pointer}"
         ".inline{display:inline}.danger{background:#e0937d}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:10px}"
         "small{opacity:.85}label{display:block;margin:8px 0}h1{margin-bottom:3px}</style>"
         "<title>"+html(title)+"</title></head><body><h1>Anti-Adventskalender</h1>"
         "<nav><a href='/'>Sprüche</a><a href='/daily'>500 Tagessprüche</a>"
         "<a href='/settings'>Einstellungen</a><a href='/backup'>Backup &amp; Reset</a></nav>";
}
void redirect(const String& path) {server.sendHeader("Location",path,true);server.send(303,"text/plain; charset=utf-8","");}
void failure(const String& reason,int code=400) {server.send(code,"text/plain; charset=utf-8",reason);}
bool allowed(){
  // Bei der Ersteinrichtung keine Sprueche und keine Backupdaten ueber den offenen AP anbieten.
  if(!NetworkService::connected()) {failure("Sprücheverwaltung erst nach Verbindung mit dem Heim-WLAN verfügbar.",403);return false;}
  return true;
}
int argInt(const char* name,int fallback=-1){
  if(!server.hasArg(name))return fallback;
  String s=server.arg(name);if(s.isEmpty())return fallback;
  for(size_t i=0;i<s.length();i++)if(s[i]<'0'||s[i]>'9')return fallback;
  return s.toInt();
}
void changed() {Calendar::refresh();Character::calendarChanged();Display::refreshBrightness();}

// Große HTML-Seiten stueckweise uebertragen statt den kompletten HTML-Text im Heap zu halten.
void beginHtml(const String& title) {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  server.sendContent(page(title));
}
void htmlChunk(const String& part) {
  server.sendContent(part);
  delay(0); // WLAN-Task und Watchdog Gelegenheit zur Ausfuehrung geben.
}
void endHtml() {
  htmlChunk("</body></html>");
  server.sendContent("");
}
void home(){
  if(!allowed())return;
  int cat=argInt("cat",0);if(cat<0||cat>=Messages::categoryCount())cat=0;
  beginHtml("Sprücheverwaltung");
  String header;header.reserve(1100);
  for(uint8_t c=0;c<Messages::categoryCount();c++)
    header+="<a href='/?cat="+String(c)+"'>"+html(Messages::categoryName(c))+"</a> · ";
  header+="<h2>"+html(Messages::categoryName(cat))+"</h2>";
  if(cat==5)header+="<p><small>Die Datumstexte werden nur bei fest reservierten Tagen oder manuell gesetzten Abweichungen verwendet.</small></p>";
  htmlChunk(header);
  for(uint8_t i=0;i<Messages::entryCount(cat);i++) {
    String item;item.reserve(1000);
    item+="<article><strong>"+String(i+1)+"</strong>";
    item+="<form action='/save' method='post'><input name='cat' type='hidden' value='"+String(cat)+"'>";
    item+="<input name='id' type='hidden' value='"+String(i)+"'><textarea maxlength='220' required name='text'>";
    item+=html(Messages::entry(cat,i));item+="</textarea><button>Speichern</button></form>";
    item+="<form action='/reset' method='post'><input name='cat' type='hidden' value='"+String(cat)+"'>";
    item+="<input name='id' type='hidden' value='"+String(i)+"'><button>Original wiederherstellen</button></form></article>";
    htmlChunk(item);
  }
  endHtml();
}
void savePhrase(bool reset) {
  if(!allowed())return;
  int cat=argInt("cat"),id=argInt("id");
  if(cat<0||cat>=Messages::categoryCount()||id<0||id>=Messages::entryCount(cat))return failure("Ungültiger Eintrag");
  bool ok=reset?Messages::resetEntry(cat,id):Messages::setEntry(cat,id,server.arg("text"));
  if(!ok)return failure("Speichern fehlgeschlagen (maximal 220 Zeichen)");
  changed();redirect("/?cat="+String(cat));
}
void daily(){
  if(!allowed())return;
  int p=argInt("page",0);int n=DailyPool::count();if(p<0)p=0;
  if(p>0&&p*20>=n)p=max(0,(n-1)/20);
  beginHtml("Freie Tagessprüche");
  String header;header.reserve(1100);
  header+="<h2>"+String(n)+" frei verteilbare Tagessprüche</h2>";
  header+="<p><small>Bei jedem Datum bleibt die zufällige Zuordnung für dasselbe Kalenderjahr stabil."
          " Alle 500 übernommenen Originaltexte stehen im Flash; eigene Änderungen werden in LittleFS gespeichert.</small></p>";
  header+="<p><a href='/daily.csv'>CSV exportieren</a> · <a href='/backup'>CSV importieren / Backup</a></p>";
  header+="<p>Seite "+String(p+1)+" von "+String(max(1,(n+19)/20))+" · ";
  if(p>0)header+="<a href='/daily?page="+String(p-1)+"'>Zurück</a> · ";
  if((p+1)*20<n)header+="<a href='/daily?page="+String(p+1)+"'>Weiter</a>";
  header+="</p>";
  htmlChunk(header);
  for(int i=p*20;i<min(n,(p+1)*20);i++){
    String item;item.reserve(1050);
    item+="<article><strong>Spruch "+String(i+1)+"</strong>";
    item+="<form method='post' action='/daily/save'><input name='id' type='hidden' value='"+String(i)+"'>";
    item+="<label>Kategorie<input maxlength='60' name='category' value='"+html(DailyPool::category(i))+"' required></label>";
    item+="<label>Spruch<textarea maxlength='350' name='text' required>"+html(DailyPool::text(i))+"</textarea></label>";
    item+="<button>Speichern</button></form>";
    item+="<form method='post' action='/daily/delete' onsubmit=\"return confirm('Diesen Spruch löschen?')\">";
    item+="<input type='hidden' name='id' value='"+String(i)+"'><button class='danger'>Löschen</button></form></article>";
    htmlChunk(item);
  }
  htmlChunk("<article><h3>Neuen Spruch hinzufügen</h3><form method='post' action='/daily/add'>"
            "<label>Kategorie<input maxlength='60' name='category' value='Allgemein' required></label>"
            "<label>Spruch<textarea maxlength='350' name='text' required></textarea></label><button>Hinzufügen</button></form></article>");
  endHtml();
}
void editDaily(int action){
  if(!allowed())return;
  int idx=argInt("id");bool ok=false;
  if(action==0)ok=idx>=0 && DailyPool::set(idx,server.arg("category"),server.arg("text"));
  if(action==1)ok=DailyPool::add(server.arg("category"),server.arg("text"));
  if(action==2)ok=idx>=0 && DailyPool::erase(idx);
  if(!ok)return failure("Ungültige Eingabe oder Flash-Speicher nicht verfügbar");
  changed();redirect("/daily?page="+String(max(0,(action==1?DailyPool::count()-1:idx)/20)));
}
void settings(){
  if(!allowed())return;
  String body=page("Einstellungen");
  body+="<article><h2>Netzwerk und Uhrzeit</h2><p>IP: "+html(NetworkService::currentIp())+"</p>";
  body+="<p>Zeitzone: Europe/Berlin (Sommer-/Winterzeit automatisch)</p>";
  body+="<form method='post' action='/ntp'><label>NTP-Server<input name='ntp' maxlength='63' value='"+html(ClockService::ntpServer())+"'></label><button>NTP speichern</button></form></article>";
  body+="<article><h2>Wiederholungssperre</h2><form method='post' action='/repeat'>";
  body+="<label>Letzte zufällige Sprüche sperren (0–20)<input type='number' name='repeat' min='0' max='20' value='"+String(Messages::repetitionLimit())+"'></label><button>Speichern</button></form></article>";
  body+="<article><h2>Helligkeit &amp; Nachtmodus</h2><form method='post' action='/brightness'>";
  body+="<div class='grid'>";
  for(const auto& item : {String("awake"),String("relax"),String("sleep"),String("nightLevel")}){
    int value=item=="awake"?UserSettings::awake():item=="relax"?UserSettings::relax():item=="sleep"?UserSettings::sleep():UserSettings::nightBrightness();
    body+="<label>"+html(item)+" (0–255)<input type='number' min='0' max='255' name='"+item+"' value='"+String(value)+"'></label>";
  }
  body+="</div><label><input style='width:auto' type='checkbox' name='night' value='1' "+String(UserSettings::nightEnabled()?"checked":"")+"> Nachtmodus aktiv</label>";
  body+="<div class='grid'><label>Beginn (Stunde 0–23)<input name='nightStart' type='number' min='0' max='23' value='"+String(UserSettings::nightStart())+"'></label>";
  body+="<label>Ende (Stunde 0–23)<input name='nightEnd' type='number' min='0' max='23' value='"+String(UserSettings::nightEnd())+"'></label></div>";
  body+="<button>Helligkeit speichern</button></form><small>Der Nachtmodus wirkt nur bei gültiger Uhrzeit."
        " Ohne WLAN bleibt die Uhr nach erfolgreicher Synchronisierung bis zum Neustart nutzbar.</small></article></body></html>";
  server.send(200,"text/html; charset=utf-8",body);
}
void saveSettings(const String& type){
  if(!allowed())return;
  bool ok=false;
  if(type=="ntp")ok=ClockService::setNtpServer(server.arg("ntp"));
  else if(type=="repeat") {
    int n=argInt("repeat");ok=n>=0&&n<=20&&Messages::setRepetitionLimit(n);
  } else {
    int a=argInt("awake"),r=argInt("relax"),s=argInt("sleep"),ns=argInt("nightStart"),ne=argInt("nightEnd"),nl=argInt("nightLevel");
    if(a>=0&&a<=255&&r>=0&&r<=255&&s>=0&&s<=255&&ns>=0&&ns<=23&&ne>=0&&ne<=23&&nl>=0&&nl<=255)
      ok=UserSettings::set(a,r,s,server.hasArg("night"),ns,ne,nl);
  }
  if(!ok)return failure("Ungültige Eingabe / Speicherfehler");
  Display::refreshBrightness();redirect("/settings");
}
void backupPage(){
  if(!allowed())return;
  String body=page("Backup und Reset");
  body+="<article><h2>500 Sprüche als CSV</h2><p><a href='/daily.csv'>Aktuellen Sprüchepool als CSV herunterladen</a></p>";
  body+="<form method='post' action='/daily/import' enctype='multipart/form-data'>"
        "<label>CSV importieren (Semikolon, UTF-8, max. 700 Sprüche)<input type='file' accept='.csv,text/csv' name='file' required></label>"
        "<button>CSV-Pool ersetzen</button></form></article>";
  body+="<article><h2>Vollständiges Backup</h2><p><a href='/backup.txt'>Backup herunterladen</a> "
        "(Texte, Kalenderstand, NTP und Anzeigeoptionen; WLAN-Passwort ausdrücklich nicht enthalten).</p>";
  body+="<form method='post' action='/backup/import' enctype='multipart/form-data'>"
        "<label>Backup wiederherstellen<input type='file' name='file' accept='.txt' required></label>"
        "<button>Backup einspielen</button></form></article>";
  body+="<article><h2>Zurücksetzen</h2>";
  body+="<form method='post' action='/doors/reset' onsubmit=\"return confirm('Alle gespeicherten Türchen-Öffnungen löschen?')\"><button>Türchenstatus zurücksetzen</button></form>";
  body+="<form method='post' action='/daily/reset' onsubmit=\"return confirm('Alle angepassten Tagessprüche durch die 500 Originale ersetzen?')\"><button>Original-Sprüchepool wiederherstellen</button></form>";
  body+="<form method='post' action='/factory' onsubmit=\"return confirm('Wirklich alles inklusive WLAN zurücksetzen?')\">";
  body+="<label>Zur Bestätigung RESET eingeben<input name='confirm' autocomplete='off' required></label>";
  body+="<button class='danger'>Werkseinstellungen (inklusive WLAN)</button></form></article></body></html>";
  server.send(200,"text/html; charset=utf-8",body);
}
void downloadCsv(){
  if(!allowed())return;
  File f=LittleFS.open("/daily.csv","r");if(!f)return failure("CSV nicht gespeichert",500);
  server.sendHeader("Content-Disposition","attachment; filename=AntiAdventskalender_Sprueche.csv");
  server.streamFile(f,"text/csv; charset=utf-8");f.close();
}
void downloadBackup(){
  if(!allowed())return;
  File f=LittleFS.open("/backup-export.tmp","w");if(!f)return failure("Kein Flash-Speicher",500);
  BackupService::writeTo(f);f.close();
  f=LittleFS.open("/backup-export.tmp","r");if(!f)return failure("Backup konnte nicht gelesen werden",500);
  server.sendHeader("Content-Disposition","attachment; filename=AntiAdventskalender_Backup.txt");
  server.streamFile(f,"text/plain; charset=utf-8");f.close();LittleFS.remove("/backup-export.tmp");
}
void receiveUpload(){
  HTTPUpload& upload=server.upload();
  if(upload.status==UPLOAD_FILE_START) {
    uploadError=false;uploadProblem="";
    if(uploadFile)uploadFile.close();
    if(!DailyPool::ready()){uploadError=true;uploadProblem="LittleFS nicht verfuegbar";return;}
    uploadFile=LittleFS.open(UPLOAD_PATH,"w");
    if(!uploadFile){uploadError=true;uploadProblem="Datei konnte nicht angelegt werden";}
  } else if(upload.status==UPLOAD_FILE_WRITE && !uploadError) {
    if(!uploadFile||upload.totalSize>240000){uploadError=true;uploadProblem="Upload zu gross";return;}
    if(uploadFile.write(upload.buf,upload.currentSize)!=upload.currentSize){uploadError=true;uploadProblem="Flash voll";}
  } else if(upload.status==UPLOAD_FILE_END) {
    if(uploadFile)uploadFile.close();
  } else if(upload.status==UPLOAD_FILE_ABORTED){
    if(uploadFile)uploadFile.close();uploadError=true;uploadProblem="Abgebrochen";
  }
}
void finishUpload(bool isBackup){
  if(!allowed())return;
  if(uploadFile)uploadFile.close();
  if(uploadError)return failure(uploadProblem,400);
  File f=LittleFS.open(UPLOAD_PATH,"r");if(!f)return failure("Keine Datei hochgeladen");
  String error;
  bool ok=isBackup?BackupService::restoreFrom(f,error):DailyPool::importCsv(f,error);
  f.close();LittleFS.remove(UPLOAD_PATH);
  if(ok&&!isBackup)ok=DailyPool::save();
  if(!ok)return failure(error.isEmpty()?"Import konnte nicht gespeichert werden":error,400);
  changed();redirect(isBackup?"/backup":"/daily");
}
void factory(){
  if(!allowed())return;
  if(server.arg("confirm")!="RESET")return failure("Bitte RESET exakt eingeben");
  BackupService::factoryDefaults();
  server.send(200,"text/plain; charset=utf-8","Werkseinstellungen gespeichert. Das Gerät startet neu und öffnet die WLAN-Einrichtung.");
  delay(300);
  NetworkService::clearSavedCredentials();
  ESP.restart();
}
}
namespace WebInterface {
void begin(){
  server.on("/",HTTP_GET,home);
  server.on("/daily",HTTP_GET,daily);
  server.on("/settings",HTTP_GET,settings);
  server.on("/backup",HTTP_GET,backupPage);
  server.on("/save",HTTP_POST,[]{savePhrase(false);});
  server.on("/reset",HTTP_POST,[]{savePhrase(true);});
  server.on("/daily/save",HTTP_POST,[]{editDaily(0);});
  server.on("/daily/add",HTTP_POST,[]{editDaily(1);});
  server.on("/daily/delete",HTTP_POST,[]{editDaily(2);});
  server.on("/ntp",HTTP_POST,[]{saveSettings("ntp");});
  server.on("/repeat",HTTP_POST,[]{saveSettings("repeat");});
  server.on("/brightness",HTTP_POST,[]{saveSettings("brightness");});
  server.on("/daily.csv",HTTP_GET,downloadCsv);
  server.on("/backup.txt",HTTP_GET,downloadBackup);
  server.on("/daily/import",HTTP_POST,[]{finishUpload(false);},receiveUpload);
  server.on("/backup/import",HTTP_POST,[]{finishUpload(true);},receiveUpload);
  server.on("/doors/reset",HTTP_POST,[]{if(!allowed())return;Calendar::resetAllDoors();changed();redirect("/backup");});
  server.on("/daily/reset",HTTP_POST,[]{if(!allowed())return;if(!DailyPool::resetDefaults())return failure("Zurücksetzen fehlgeschlagen");changed();redirect("/daily");});
  server.on("/factory",HTTP_POST,factory);
  server.onNotFound([]{server.send(404,"text/plain; charset=utf-8","Nicht gefunden");});
  server.begin();
  Serial.println("[WEB] Sprücheverwaltung bereit: http://<ESP-IP>/");
}
void update(){server.handleClient();}
}
