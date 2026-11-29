#include "UserSettings.h"
#include <Preferences.h>
namespace {
uint8_t a=255,r=180,s=75,ns=22,ne=7,nb=45;
bool night=true;
}
namespace UserSettings {
void begin(){
 Preferences p;if(!p.begin("displaycfg",true))return;
 a=p.getUChar("awake",255);r=p.getUChar("relax",180);s=p.getUChar("sleep",75);
 night=p.getBool("night",true);ns=p.getUChar("start",22);ne=p.getUChar("end",7);nb=p.getUChar("level",45);
 p.end();
 if(ns>23)ns=22;if(ne>23)ne=7;
}
uint8_t awake(){return a;}uint8_t relax(){return r;}uint8_t sleep(){return s;}
bool nightEnabled(){return night;}uint8_t nightStart(){return ns;}uint8_t nightEnd(){return ne;}uint8_t nightBrightness(){return nb;}
bool set(uint8_t awake,uint8_t relax,uint8_t sleep,bool enabled,uint8_t start,uint8_t end,uint8_t level){
 if(start>23||end>23)return false;
 Preferences p;if(!p.begin("displaycfg",false))return false;
 bool ok=p.putUChar("awake",awake)==1;
 ok=(p.putUChar("relax",relax)==1)&&ok;
 ok=(p.putUChar("sleep",sleep)==1)&&ok;
 ok=(p.putBool("night",enabled)==1)&&ok;
 ok=(p.putUChar("start",start)==1)&&ok;
 ok=(p.putUChar("end",end)==1)&&ok;
 ok=(p.putUChar("level",level)==1)&&ok;
 p.end();if(ok){a=awake;r=relax;s=sleep;night=enabled;ns=start;ne=end;nb=level;}
 return ok;
}
void reset(){set(255,180,75,true,22,7,45);}
}
