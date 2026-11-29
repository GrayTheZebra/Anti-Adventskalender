#include "DailyPool.h"
#include "DailyDefaults.h"
#include <LittleFS.h>
#include <memory>
#include <new>
namespace {
struct Phrase { String category; String text; };
Phrase pool[DailyPool::MAX_ITEMS];
uint16_t size_ = 0;
bool mounted = false;
const char* path = "/daily.csv";

bool valid(const String& category, const String& text) {
  return category.length()>0 && category.length()<=60 && text.length()>0 && text.length()<=350 &&
         category.indexOf('\n')<0 && text.indexOf('\n')<0;
}
void csvField(Print& out, const String& value) {
  out.print('"');
  for(size_t i=0;i<value.length();i++) { if(value[i]=='"') out.print('"'); out.print(value[i]); }
  out.print('"');
}
// CSV-Parser fuer Semikolon-CSV mit gequoteten Feldern und doppelt gesetzten Quotes.
// Die vom Nutzer gelieferte Datei besitzt die Spalten ID;Kategorie;Spruch;Auswahl;Notiz.
bool parseLine(const String& line, String fields[], uint8_t maximum, uint8_t& n) {
  n=0; String word; bool quoted=false;
  for(size_t i=0;i<line.length();++i) {
    char c=line[i];
    if(c=='"') {
      if(quoted && i+1<line.length() && line[i+1]=='"') {word+='"';++i;}
      else quoted=!quoted;
    } else if(c==';' && !quoted) {
      if(n<maximum) fields[n]=word;
      ++n; word="";
    } else { word+=c; }
  }
  if(quoted) return false;
  if(n<maximum) fields[n]=word;
  ++n;
  return true;
}
void defaults() {
  uint16_t oldSize=size_;
  size_ = DailyDefaults::count;
  for(uint16_t i=0;i<size_;++i) {
    pool[i].category = DailyDefaults::items[i].category;
    pool[i].text = DailyDefaults::items[i].text;
  }
  for(uint16_t i=size_;i<oldSize;i++) {pool[i].category="";pool[i].text="";}
}
}
namespace DailyPool {
bool ready(){return mounted;}
uint16_t count(){return size_;}
const char* text(uint16_t i){return i<size_?pool[i].text.c_str():"";}
const char* category(uint16_t i){return i<size_?pool[i].category.c_str():"";}
void exportCsv(Print& out) {
  // UTF-8-BOM fuer Excel und LibreOffice bei deutscher CSV.
  out.write((uint8_t)0xEF);out.write((uint8_t)0xBB);out.write((uint8_t)0xBF);
  out.println("ID;Kategorie;Spruch;Auswahl (Nehmen/Weg);Notiz");
  for(uint16_t i=0;i<size_;++i) {
    out.print(i+1);out.print(';');csvField(out,pool[i].category);out.print(';');
    csvField(out,pool[i].text);out.println(";;");
  }
}
bool save(){
  if(!mounted) return false;
  File file=LittleFS.open("/daily.tmp","w"); if(!file) return false;
  exportCsv(file);
  file.close();
  if(!LittleFS.exists("/daily.tmp")) return false;
  // Originaldatei bis zur erfolgreichen Umbenennung als Rueckfall behalten.
  LittleFS.remove("/daily.bak");
  if(LittleFS.exists(path) && !LittleFS.rename(path,"/daily.bak")) return false;
  if(!LittleFS.rename("/daily.tmp",path)) {
    if(LittleFS.exists("/daily.bak")) LittleFS.rename("/daily.bak",path);
    return false;
  }
  LittleFS.remove("/daily.bak");
  return true;
}
bool begin(){
  mounted=LittleFS.begin(true);
  if(!mounted) {defaults();Serial.println("[POOL] LittleFS nicht verfuegbar. Nur Lesemodus.");return false;}
  if(!LittleFS.exists(path) && LittleFS.exists("/daily.bak")) LittleFS.rename("/daily.bak",path);
  if(!LittleFS.exists(path)) {defaults();if(!save()) Serial.println("[POOL] Erstspeicherung fehlgeschlagen");return true;}
  File file=LittleFS.open(path,"r");if(!file){defaults();return true;}
  String error;
  if(!importCsv(file,error)) { Serial.printf("[POOL] Importfehler: %s; Standardwerte verwendet\n",error.c_str()); defaults(); }
  file.close();
  return true;
}
bool importCsv(File& file,String& error){
  if(!file) {error="Keine Datei";return false;}
  if(file.size()>180000) {error="CSV zu gross (maximal 180 KB)";return false;}
  std::unique_ptr<Phrase[]> staging(new(std::nothrow) Phrase[MAX_ITEMS]);
  if(!staging){error="Nicht genug RAM";return false;}
  uint16_t total=0; bool header=true;
  while(file.available()) {
    String line=file.readStringUntil('\n');
    if(line.endsWith("\r"))line.remove(line.length()-1);
    if(line.length()>600){error="Zeile zu lang";return false;}
    if(header){header=false;if(line.startsWith("\xEF\xBB\xBF"))line.remove(0,3);
      if(line.startsWith("ID;")||line.startsWith("Kategorie;")||line.startsWith("Spruch;"))continue;}
    if(line.isEmpty()) continue;
    String fields[5];uint8_t n=0;
    if(!parseLine(line,fields,5,n)){error="Unvollstaendige Anfuehrungszeichen";return false;}
    String cat,phrase;
    if(n>=3) {cat=fields[1];phrase=fields[2];}
    else if(n==2){cat=fields[0];phrase=fields[1];}
    else {cat="Allgemein";phrase=fields[0];}
    cat.trim();phrase.trim();
    if(!valid(cat,phrase)){error="Ungueltige Kategorie oder Spruch";return false;}
    if(total>=MAX_ITEMS){error="Maximal 700 Sprueche";return false;}
    staging[total].category=cat;staging[total].text=phrase;total++;
  }
  if(total<1){error="Keine Sprueche gefunden";return false;}
  for(uint16_t i=0;i<total;i++) pool[i]=staging[i];
  for(uint16_t i=total;i<size_;i++){pool[i].text="";pool[i].category="";}
  size_=total;
  return true;
}
bool set(uint16_t i,const String& cat,const String& val){
  if(!mounted || i>=size_||!valid(cat,val))return false;
  String oldC=pool[i].category,oldT=pool[i].text;
  pool[i]={cat,val};if(save())return true;
  pool[i]={oldC,oldT};return false;
}
bool add(const String& cat,const String& val){
  if(!mounted||size_>=MAX_ITEMS||!valid(cat,val))return false;
  pool[size_]={cat,val};++size_;if(save())return true;
  --size_;pool[size_] = {};return false;
}
bool erase(uint16_t i){
  if(!mounted||i>=size_||size_<=1)return false;
  Phrase removed=pool[i];
  for(uint16_t k=i;k+1<size_;k++)pool[k]=pool[k+1];
  --size_;pool[size_]={};
  if(save())return true;
  for(uint16_t k=size_;k>i;k--)pool[k]=pool[k-1];
  pool[i]=removed;++size_;return false;
}
bool resetDefaults(){if(!mounted)return false;defaults();return save();}
}
