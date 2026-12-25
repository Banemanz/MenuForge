#pragma once
// No C++ runtime required. Shared by Windows module and Linux regression test.
using u8=unsigned char; using u16=unsigned short; using u32=unsigned int; using i32=int;
static_assert(sizeof(u32)==4 && sizeof(u16)==2,"ABI");
using uint16_t=u16;
#include "../native_table.inc"
#include "../../renderer/native_slot_masks.inc"
inline void copybytes(void* dst,const void* src,u32 n){auto* d=(u8*)dst;auto* s=(const u8*)src;while(n--)*d++=*s++;}
inline bool equalbytes(const void* a,const void* b,u32 n){auto* x=(const u8*)a;auto* y=(const u8*)b;while(n--)if(*x++!=*y++)return false;return true;}
inline u32 rd(const u8* p){return u32(p[0])|u32(p[1])<<8|u32(p[2])<<16|u32(p[3])<<24;}
inline u32 rd16(const u8* p){return p[0]|u32(p[1])<<8;}
struct Chunk{const u8* p;u32 n;bool take(u32 type,Chunk& out){if(n<12||rd(p)!=type||rd(p+8)!=0x1803ffff)return false;u32 len=rd(p+4);if(len>n-12)return false;out={p+12,len};p+=12+len;n-=12+len;return true;}};
struct Region{u32 slot;i32 l,t,r,b;};
struct View{float x,y,w,h;};
struct Surface{u32 page,w,h,count;Region regions[12];const u8* pixels;};
// Static pages with fixed labels and no live settings/save/map data.
inline bool supported(u32 p){switch(p){case 1:case 6:case 15:case 19:case 22:case 23:case 24:case 25:case 28:case 29:case 30:case 32:case 33:case 34:case 35:case 37:case 41:return true;default:return false;}}
inline bool backgroundPage(u32 p){switch(p){case 0:case 2:case 3:case 4:case 5:case 7:case 8:case 9:case 10:case 11:case 12:case 13:case 14:case 16:case 17:case 18:case 20:case 21:case 26:case 27:case 31:case 33:case 36:case 38:case 39:case 40:return true;default:return false;}}
inline u32 mask(u32 p){return supported(p)?kNativeHitSlots[p]:0;}
inline bool compatible(const u8* t,u32 p){if(p>=44||!t)return false;const u8* a=t+p*226;const u8* b=kNativeTable+p*226;if(!equalbytes(a,b,10))return false;for(u32 i=0;i<12;i++)if(!equalbytes(a+10+i*18,b+10+i*18,12))return false;return true;}
inline bool decode(const u8* data,u32 size,const u8* meta,u32 ms,u32 page,Surface& out){
 if(page>=44||ms<24||ms>264||rd(meta)!=0x314d4653||rd(meta+4)!=(1u|(page<<16)))return false;
 Chunk file{data,size},root{},info{},native{},body{},ext{};
 if(!file.take(0x16,root)||file.n||!root.take(1,info)||info.n!=4||rd16(info.p)!=1||rd16(info.p+2)!=2)return false;
 if(!root.take(0x15,native)||!native.take(1,body)||!native.take(3,ext)||ext.n||native.n||!root.take(3,ext)||ext.n||root.n||body.n<92)return false;
 const u8* p=body.p;const char name[]={'p','a','g','e','_',char('0'+page/10),char('0'+page%10),0};
 if(rd(p)!=9||!equalbytes(p+8,name,8)||rd(p+72)!=0x500||rd(p+76)!=21||p[84]!=32||p[85]!=1||p[86]!=4||p[87]>1)return false;
 u32 w=rd16(p+80),h=rd16(p+82),len=rd(p+88),count=rd(meta+16);
 if(!w||!h||w>4096||h>4096||len!=w*h*4||body.n!=92+len||rd(meta+8)!=w||rd(meta+12)!=h||rd(meta+20)!=len||count>12||ms!=24+20*count)return false;
 u32 seen=0;Surface s{};s.page=page;s.w=w;s.h=h;s.count=count;s.pixels=p+92;
 for(u32 i=0;i<count;i++){const u8* q=meta+24+i*20;Region r{rd(q),i32(rd(q+4)),i32(rd(q+8)),i32(rd(q+12)),i32(rd(q+16))};if(r.slot>=12||(seen&(1u<<r.slot))||!(kNativeHitSlots[page]&(1u<<r.slot))||r.l<0||r.t<0||r.r<=r.l||r.b<=r.t||r.r>i32(w)||r.b>i32(h))return false;seen|=1u<<r.slot;s.regions[i]=r;}
 out=s;return true;
}
inline bool backgroundReady(const Surface& s,u32 p){return s.page==p&&s.count==0&&backgroundPage(p);}
inline bool ready(const Surface& s,u32 p){if(!supported(p)||s.page!=p)return false;u32 seen=0;for(u32 i=0;i<s.count;i++){auto& a=s.regions[i];if(a.slot>=12)return false;seen|=1u<<a.slot;for(u32 j=0;j<i;j++){auto& b=s.regions[j];if(a.l<b.r&&b.l<a.r&&a.t<b.b&&b.t<a.b)return false;}}return seen==mask(p);}
inline int hit(const Surface& s,View v,float x,float y,u32 enabled){if(!(v.w>0&&v.h>0&&x>=v.x&&y>=v.y&&x<v.x+v.w&&y<v.y+v.h))return -1;float sx=(x-v.x)*s.w/v.w,sy=(y-v.y)*s.h/v.h;for(u32 i=s.count;i;i--){const Region& q=s.regions[i-1];if((enabled&(1u<<q.slot))&&sx>=q.l&&sx<q.r&&sy>=q.t&&sy<q.b)return int(q.slot);}return -1;}
inline bool contains(View r,float x,float y){return r.w>0&&r.h>0&&x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
inline int previewHit(const Surface& s,View v,float x,float y,u32 enabled,View preview={}){
 int h=hit(s,v,x,y,enabled);if(h>=0)return h;
 return s.page==41&&(enabled&4)&&contains(preview,x,y)?12:-1;
}
// Reserve 12 for pause-map preview. Distinct press identities prevent
// dragging between an alias and the original slot from activating either.
struct ActionBoxes {
 View box[16]{};u32 target[16]{},page=44,used=0,ordered=0,spatial=0;u8 ranks[12]{};
 void reset(u32 p=44){page=p;used=ordered=spatial=0;}
 void add(u32 i,u32 one,View r,u32 rank=0){
  if(i>=16||!one||one>12||page>=44)return;
  u32 a=kNativeTable[page*226+10+18*(one-1)];
  switch(a){
   case 2:case 5:case 7:case 8:case 9:case 30:case 31:case 58:case 54:case 24:case 25:case 26:case 33:case 34:case 35:case 43:
   case 46:case 47:case 48:case 49:case 50:case 51:case 52:case 59:case 60:case 63:case 64:case 65:break;
   default:return;
  }
  if(rank==13)spatial|=1u<<i;
  if(rank&&rank<=12){
   u32 bit=1u<<(one-1);
   if(!(ordered&bit)||rank<ranks[one-1])ranks[one-1]=u8(rank);
   ordered|=bit;
  }
  box[i]=r;target[i]=one-1;used|=1u<<i;
 }
 // Use the existing direction events. Each enabled native slot occurs
 // once, even when multiple visual layers alias the same command.
 // Choose from the current frame only. The topmost alias anchors a shared slot.
 int neighbor(u32 p,u32 enabled,int current,int dx,int dy)const{
  if(!spatial||page!=p||current<0||current>=12||!(enabled&(1u<<current)))return -1;
  if(dx){
   u32 a=kNativeTable[p*226+10+18*current];
   if(a!=2&&a!=5&&a!=54)return -1;
  }
  int from=15;
  while(from>=0&&(!(spatial&(1u<<from))||target[from]!=u32(current)))--from;
  if(from<0)return -1;
  View r=box[from];float best=0;int next=-1;
  for(int j=15;j>=0;--j){
   if(!(spatial&(1u<<j))||target[j]==u32(current)||!(enabled&(1u<<target[j])))continue;
   View b=box[j];float x=b.x-r.x+(b.w-r.w)*.5f,y=b.y-r.y+(b.h-r.h)*.5f;
   float along=x*dx+y*dy,across=y*dx-x*dy;
   if(along<=0)continue;
   float cost=along*along+4*across*across;
   if(next<0||cost<best){next=int(target[j]);best=cost;}
  }
  return next;
 }
 int step(u32 p,u32 enabled,int current,bool reverse)const{
  if(p!=page||!(ordered&enabled)||current<0||current>=12||!(enabled&(1u<<current)))return -1;
  auto key=[&](int i){return 16*((ordered&(1u<<i))?int(ranks[i]):13)+i;};
  int here=key(current),best=-1,distance=256;
  for(int i=0;i<12;i++)if(i!=current&&(enabled&(1u<<i))){
   int delta=(reverse?here-key(i):key(i)-here);
   if(delta<0)delta+=256;
   if(delta<distance){distance=delta;best=i;}
  }
  return best;
 }
 int hitAt(u32 p,View clip,float x,float y,u32 mask)const{
  if(page==p&&used&&contains(clip,x,y))for(int i=15;i>=0;i--)
   if((used&(1u<<i))&&(mask&(1u<<target[i]))&&contains(box[i],x,y))return 16+i*16+int(target[i]);
  return -1;
 }
};
inline int pointerSlot(int target){return target>=16?target&15:target==12?2:target;}
inline int firstSlot(u32 bits){for(int i=0;i<12;i++)if(bits&(1u<<i))return i;return -1;}
struct Input{int selected;bool down,up,enter,exit;};
struct Pointer{u32 page;int pressed,selected;bool wasDown;
 void clear(){page=44;pressed=selected=-1;wasDown=false;}
 // The original UserInput hover loop is bypassed when this page owns input.
 // Mouse activation is generated only by a fresh press/release on the same authored slot.
 Input apply(u32 p,const Surface& s,View v,int x,int y,bool mouseMode,bool now,bool old,bool focused,int nativeSelection,bool down,bool up,bool enter,bool exit,u32 enabled=0,View preview={},const ActionBoxes* boxes=nullptr){
  if(!enabled)enabled=mask(p);if(page!=p){clear();page=p;selected=nativeSelection;}
  auto valid=[&](int i){return i>=0&&i<12&&(enabled&(1u<<i));};
  if(!valid(selected))selected=valid(nativeSelection)?nativeSelection:firstSlot(enabled);
  if(!focused){pressed=-1;wasDown=now;return {selected,false,false,false,false};}
  if(!mouseMode){pressed=-1;wasDown=now;if(valid(nativeSelection))selected=nativeSelection;
   if(boxes&&down!=up&&!exit&&!enter&&valid(nativeSelection)){
    int next=boxes->neighbor(p,enabled,selected,0,up?-1:1);
    if(next<0)next=boxes->step(p,enabled,selected,up);
    if(next>=0){selected=next;return {selected,false,false,false,false};}
   }
   return {selected,down,up,enter&&!exit,exit};}
  int h=previewHit(s,v,float(x),float(y),enabled,preview);
  if(h<0&&boxes)h=boxes->hitAt(p,v,float(x),float(y),enabled);
  if(h>=0&&!down&&!up)selected=pointerSlot(h);
  enter=false; // native mouse enter is never authoritative
  if(now&&!old&&!wasDown)pressed=h;
  if(!now&&old){enter=pressed>=0&&h==pressed;if(enter)selected=pointerSlot(h);pressed=-1;down=up=false;}
  if(!now&&!old)pressed=-1;
  wasDown=now;if(exit){enter=false;pressed=-1;}return {selected,down,up,enter,exit};
 }
};
