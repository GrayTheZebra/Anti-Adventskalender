#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>

// TFT_eSPI-Bitmapfonts enthalten auf einigen CYD-Boards keine Umlaute.
// Der kleine Pixelzeichner rendert echte UTF-8-Zeichen, ohne Fontdateien.
namespace Utf8Ui {
inline uint32_t next(const char*& p) {
  uint8_t c=(uint8_t)*p++;
  if(c<128) return c;
  if((c&0xE0)==0xC0 && *p) {
    uint32_t v=((c&31)<<6)|((uint8_t)*p++ & 63);
    return v;
  }
  if((c&0xF0)==0xE0 && p[0] && p[1]) {
    uint32_t v=((c&15)<<12)|(((uint8_t)p[0]&63)<<6)|((uint8_t)p[1]&63);
    p+=2; return v;
  }
  return '?';
}
inline const uint8_t* special(uint32_t c) {
  static const uint8_t ae[]={10,0,14,1,15,17,15,0};
  static const uint8_t oe[]={10,0,14,17,17,17,14,0};
  static const uint8_t ue[]={10,0,17,17,17,19,13,0};
  static const uint8_t AE[]={10,0,14,17,31,17,17,0};
  static const uint8_t OE[]={10,0,14,17,17,17,14,0};
  static const uint8_t UE[]={10,0,17,17,17,17,14,0};
  static const uint8_t sz[]={14,17,18,28,18,17,22,0};
  switch(c) {
    case 0xE4:return ae; case 0xF6:return oe; case 0xFC:return ue;
    case 0xC4:return AE; case 0xD6:return OE; case 0xDC:return UE;
    case 0xDF:return sz; default:return nullptr;
  }
}
inline int width(const String& text, int scale) {
  int count=0; const char* p=text.c_str();
  while(*p) {next(p);++count;}
  return count*6*scale;
}
inline void center(TFT_eSprite& c,const String& text,int cx,int cy,int scale,
                   uint16_t fg,uint16_t bg,int maxWidth=300) {
  if(scale<1)scale=1;
  while(scale>1 && width(text,scale)>maxWidth) --scale;
  int x=cx-width(text,scale)/2;
  int top=cy-4*scale;
  const char* p=text.c_str();
  while(*p) {
    uint32_t v=next(p); const uint8_t* glyph=special(v);
    if(glyph) {
      for(int row=0;row<8;row++) for(int col=0;col<5;col++)
        if(glyph[row]&(0x10>>col)) c.fillRect(x+col*scale,top+row*scale,scale,scale,fg);
    } else c.drawChar(x,top,(v>=32 && v<=126) ? (uint16_t)v : '?',fg,bg,scale);
    x+=6*scale;
  }
}
} // namespace Utf8Ui
