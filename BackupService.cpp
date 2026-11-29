#include "BackupService.h"
#include "DailyPool.h"
#include "Messages.h"
#include "ClockService.h"
#include "Calendar.h"
#include "UserSettings.h"
#include <LittleFS.h>
#include <memory>
#include <new>
#include <stdlib.h>
namespace {
String encode(const String& in){
  const char* hex="0123456789ABCDEF";
  String out;out.reserve(in.length()+10);
  for(size_t i=0;i<in.length();i++) {
    uint8_t c=(uint8_t)in[i];
    if(c=='%'||c==';'||c=='\n'||c=='\r') {out+='%';out+=hex[c>>4];out+=hex[c&15];}
    else out+=(char)c;
  }
  return out;
}
int hx(char c) {if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
String decode(const String& in) {
  String out;out.reserve(in.length());
  for(size_t i=0;i<in.length();i++){
    if(in[i]=='%' && i+2<in.length() && hx(in[i+1])>=0 && hx(in[i+2])>=0){out+=(char)(hx(in[i+1])*16+hx(in[i+2]));i+=2;}
    else out+=in[i];
  }
  return out;
}
String field(const String& str,int idx) {
  int start=0;
  for(int k=0;k<idx;k++){int p=str.indexOf(';',start);if(p<0)return "";start=p+1;}
  int end=str.indexOf(';',start);
  return end<0?str.substring(start):str.substring(start,end);
}
uint8_t num(const String& str,int limit){long n=str.toInt();return (uint8_t)constrain(n,0L,(long)limit);}
}
namespace BackupService {
bool writeTo(File& f) {
  if(!f) return false;
  f.println("ANTIADVENT-BACKUP;1");
  f.println("CFG;ntp;"+encode(ClockService::ntpServer()));
  f.println("CFG;repeat;"+String(Messages::repetitionLimit()));
  f.println("CFG;awake;"+String(UserSettings::awake()));
  f.println("CFG;relax;"+String(UserSettings::relax()));
  f.println("CFG;sleep;"+String(UserSettings::sleep()));
  f.println("CFG;night;"+String(UserSettings::nightEnabled()?1:0));
  f.println("CFG;nightStart;"+String(UserSettings::nightStart()));
  f.println("CFG;nightEnd;"+String(UserSettings::nightEnd()));
  f.println("CFG;nightLevel;"+String(UserSettings::nightBrightness()));
  f.println("DOOR;real;"+String(Calendar::savedOpened(false)));
  f.println("DOOR;test;"+String(Calendar::savedOpened(true)));
  for(uint8_t c=0;c<Messages::categoryCount();c++)
    for(uint8_t i=0;i<Messages::entryCount(c);i++) if(Messages::isOverridden(c,i))
      f.println("OVERRIDE;"+String(c)+";"+String(i)+";"+encode(Messages::entry(c,i)));
  for(uint16_t i=0;i<DailyPool::count();i++)
    f.println("DAILY;"+encode(DailyPool::category(i))+";"+encode(DailyPool::text(i)));
  f.flush();return true;
}
bool restoreFrom(File& input,String& error) {
  if(!input || input.size()>240000){error="Datei fehlt oder ist zu gross";return false;}
  String first=input.readStringUntil('\n');first.trim();
  if(first!="ANTIADVENT-BACKUP;1"){error="Keine gueltige Backup-Datei";return false;}
  if(!LittleFS.exists("/daily.csv")){error="Kein Dateisystem";return false;}
  File daily=LittleFS.open("/restore-daily.tmp","w");if(!daily){error="Kein Platz fuer Import";return false;}
  daily.println("ID;Kategorie;Spruch;Auswahl (Nehmen/Weg);Notiz");
  // Konfiguration und feste Textueberschreibungen zuerst nur einlesen.
  struct Change {uint8_t cat,id;String text;};
  std::unique_ptr<Change[]> changes(new(std::nothrow) Change[120]);
  if(!changes){daily.close();error="RAM fehlt";return false;}
  int used=0,dailyNum=0;
  String ntp=ClockService::ntpServer();
  int repeat=Messages::repetitionLimit();
  int a=UserSettings::awake(),r=UserSettings::relax(),s=UserSettings::sleep();
  bool night=UserSettings::nightEnabled();
  int ns=UserSettings::nightStart(),ne=UserSettings::nightEnd(),nl=UserSettings::nightBrightness();
  uint32_t realDoor=Calendar::savedOpened(false),testDoor=Calendar::savedOpened(true);
  while(input.available()) {
    String line=input.readStringUntil('\n');line.trim();if(line.isEmpty())continue;
    if(line.length()>650){error="Zeile zu lang";daily.close();LittleFS.remove("/restore-daily.tmp");return false;}
    String type=field(line,0);
    if(type=="CFG"){
      String key=field(line,1),val=decode(field(line,2));
      if(key=="ntp")ntp=val;
      else if(key=="repeat")repeat=val.toInt();
      else if(key=="awake")a=val.toInt();
      else if(key=="relax")r=val.toInt();
      else if(key=="sleep")s=val.toInt();
      else if(key=="night")night=val=="1";
      else if(key=="nightStart")ns=val.toInt();
      else if(key=="nightEnd")ne=val.toInt();
      else if(key=="nightLevel")nl=val.toInt();
    } else if(type=="DOOR") {
      if(field(line,1)=="real")realDoor=(uint32_t)strtoul(field(line,2).c_str(),nullptr,10);
      if(field(line,1)=="test")testDoor=(uint32_t)strtoul(field(line,2).c_str(),nullptr,10);
    } else if(type=="OVERRIDE") {
      if(used>=120){error="Zu viele Texte";daily.close();return false;}
      int cat=field(line,1).toInt(),id=field(line,2).toInt();
      if(cat<0||cat>=Messages::categoryCount()||id<0||id>=Messages::entryCount(cat)){error="Ungueltige Text-ID";daily.close();return false;}
      changes[used++]={(uint8_t)cat,(uint8_t)id,decode(field(line,3))};
    } else if(type=="DAILY") {
      if(++dailyNum>DailyPool::MAX_ITEMS){error="Zu viele Tagessprueche";daily.close();return false;}
      String cat=decode(field(line,1)),txt=decode(field(line,2));
      // Semikolon-CSV korrekt quoten
      daily.print(dailyNum);daily.print(';');
      for(const String& value : {cat,txt}) {
        daily.print('"');for(size_t i=0;i<value.length();i++){if(value[i]=='"')daily.print('"');daily.print(value[i]);}
        daily.print('"');daily.print(';');
      }
      daily.println(';');
    } else {error="Unbekannter Datensatz";daily.close();return false;}
  }
  daily.close();
  if(!dailyNum||repeat<0||repeat>20||a<0||a>255||r<0||r>255||s<0||s>255||ns<0||ns>23||ne<0||ne>23||nl<0||nl>255) {
    error="Ungueltige Werte oder keine Sprueche";LittleFS.remove("/restore-daily.tmp");return false;
  }
  File csv=LittleFS.open("/restore-daily.tmp","r");
  bool ok=DailyPool::importCsv(csv,error);csv.close();LittleFS.remove("/restore-daily.tmp");
  if(!ok||!DailyPool::save()){if(error.isEmpty())error="Pool nicht gespeichert";return false;}
  Messages::resetAll();
  for(int i=0;i<used;i++)if(!Messages::setEntry(changes[i].cat,changes[i].id,changes[i].text)) {error="Text konnte nicht gespeichert werden";return false;}
  if(!Messages::setRepetitionLimit((uint8_t)repeat)||
     !UserSettings::set(a,r,s,night,ns,ne,nl)||
     !ClockService::setNtpServer(ntp)||
     !Calendar::restoreOpened(realDoor,testDoor)) {error="Einstellungen konnten nicht vollstaendig gespeichert werden";return false;}
  return true;
}
void factoryDefaults(){
  Messages::resetAll();DailyPool::resetDefaults();UserSettings::reset();
  ClockService::setNtpServer("pool.ntp.org");Calendar::resetAllDoors();
}
}
