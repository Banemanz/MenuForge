#pragma once
#include "../renderer/surface.hpp"
#include <cstring>
namespace hud {
#include "../renderer/native_slot_masks.inc"
#include "native_table.inc"
inline bool supported(unsigned p){switch(p){case 1:case 6:case 15:case 19:case 22:case 23:case 24:case 25:case 28:case 29:case 30:case 32:case 33:case 34:case 35:case 37:case 41:return true;default:return false;}}
inline uint16_t mask(unsigned p){return supported(p)?kNativeHitSlots[p]:0;}
inline bool compatible(const unsigned char* t,unsigned p){
 if(p>=44||!t)return false;
 const auto* a=t+p*226;const auto* b=kNativeTable+p*226;
 if(std::memcmp(a,b,10))return false;
 // first 12 bytes include action, GXT key, type and destination. Native drawing may fill coordinates.
 for(unsigned i=0;i<12;++i)if(std::memcmp(a+10+i*18,b+10+i*18,12))return false;
 return true;
}
inline bool ready(const safs::Surface& s,unsigned p){
 if(!supported(p)||s.page!=p)return false;uint16_t seen=0;
 for(unsigned i=0;i<s.regions.size();i++){auto& r=s.regions[i];if(r.slot>=12)return false;seen|=uint16_t(1u<<r.slot);for(unsigned j=0;j<i;j++){auto& b=s.regions[j];if(r.l<b.r&&b.l<r.r&&r.t<b.b&&b.t<r.b)return false;}}
 return seen==mask(p);
}
inline int firstSlot(uint16_t bits){for(int i=0;i<12;i++)if(bits&(1u<<i))return i;return -1;}
struct Input {int selected;bool down,up,enter,exit;};
struct Pointer {
 unsigned page=44;int pressed=-1,selected=-1;bool wasDown=false;
 void clear(){page=44;pressed=selected=-1;wasDown=false;}
 // Reference for authored input; the runtime bypasses native hover before this dispatch.
 Input apply(unsigned p,const safs::Surface& s,safs::View v,int x,int y,bool mouseMode,bool now,bool old,bool focused,int nativeSelection,bool down,bool up,bool enter,bool exit){
  const uint16_t enabled=mask(p);
  if(page!=p){clear();page=p;selected=nativeSelection;}
  const auto valid=[&](int i){return i>=0&&i<12&&(enabled&(1u<<i));};
  if(!valid(selected))selected=valid(nativeSelection)?nativeSelection:firstSlot(enabled);
  if(!focused){pressed=-1;wasDown=now;return {selected,false,false,false,false};}
  if(!mouseMode){pressed=-1;wasDown=now;if(valid(nativeSelection))selected=nativeSelection;return {selected,down,up,enter&&!exit,exit};}
  const int h=s.hit(v,float(x),float(y),enabled);
  if(h>=0&&!down&&!up)selected=h;
  enter=false;
  if(now&&!old&&!wasDown)pressed=h;
  if(!now&&old){enter=pressed>=0&&h==pressed;if(enter)selected=h;pressed=-1;down=up=false;}
  if(!now&&!old)pressed=-1;
  wasDown=now;if(exit){enter=false;pressed=-1;}return {selected,down,up,enter,exit};
 }
};
}
