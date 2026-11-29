#include "Holiday.h"
namespace Holiday {
Type identify(const LocalDateTime& d) {
  if(!d.valid) return NONE;
  if(d.month==1 && d.day==1) return NEWYEAR;
  if(d.month==2 && d.day==14) return VALENTINE;
  if(d.month==4 && d.day==1) return APRIL_FOOLS;
  if(d.month==10 && d.day==31) return HALLOWEEN;
  if(d.month==12 && d.day==31) return NEWYEAR_EVE;
  // Osterdatum (gregorianischer Kalender, Meeus/Jones/Butcher)
  const int a=d.year%19, b=d.year/100, c=d.year%100;
  const int q=b/4, e=b%4, f=(b+8)/25, g=(b-f+1)/3;
  const int h=(19*a+b-q-g+15)%30;
  const int i=c/4, k=c%4, l=(32+2*e+2*i-h-k)%7;
  const int m=(a+11*h+22*l)/451;
  const int n=h+l-7*m+114;
  if(d.month==n/31 && d.day==n%31+1) return EASTER;
  return NONE;
}
uint8_t messageIndex(Type t) {
  switch(t) {
    case NEWYEAR_EVE: return 0;
    case NEWYEAR: return 1;
    case VALENTINE: return 2;
    case APRIL_FOOLS: return 3;
    case HALLOWEEN: return 4;
    case EASTER: return 5;
    default: return 0;
  }
}
}
