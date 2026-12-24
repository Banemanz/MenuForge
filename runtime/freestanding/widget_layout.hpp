#pragma once
#include "map_effects.hpp"
inline bool previewPage(u32 p){switch(p){case 1:case 6:case 15:case 19:case 22:case 23:case 24:case 25:case 28:case 29:case 30:case 32:case 34:case 35:case 37:case 41:return true;default:return false;}}
// HWR1: presentation-only record, never contains an action, pointer or address.
struct WidgetBox{u32 x=0,y=0,w=0,h=0,color=0,font=0,scale=0,reserved=0;
 bool placed()const{return w&&h;}
 View rect(View v)const{return {v.x+v.w*x*.0001f,v.y+v.h*y*.0001f,v.w*w*.0001f,v.h*h*.0001f};}
};
struct WidgetLayout{WidgetBox box[16]{};MapEffects effects{};};
inline bool readWidgetLayout(const u8* b,u32 n,u32 p,WidgetLayout& out){
 if(!b||p>=44||n<16||rd(b+4)!=p||rd(b+12))return false;u32 count=rd(b+8);if(!((count==14&&rd(b)==0x31525748)||(count==15&&rd(b)==0x32525748)||(count==16&&previewPage(p)&&rd(b)==0x33525748)||(count==17&&(previewPage(p)||p==5)&&rd(b)==0x34525748)||(count==18&&(previewPage(p)||p==5)&&rd(b)==0x35525748)||(count==19&&previewPage(p)&&rd(b)==0x36525748))||n!=16+count*32)return false;
 WidgetLayout s{};for(u32 i=0;i<count&&i<16;i++){auto& q=s.box[i];const u8* a=b+16+i*32;q={rd(a),rd(a+4),rd(a+8),rd(a+12),rd(a+16),rd(a+20),rd(a+24),rd(a+28)};
 if(q.x>10000||q.y>10000||q.w>10000||q.h>10000||q.x+q.w>10000||q.y+q.h>10000||((q.w==0)!=(q.h==0))||(i!=15&&q.reserved)||q.font>4||(q.scale&&(q.scale<50||q.scale>150))||(q.color&&(q.color>>24)!=255))return false;
 if(i==13&&(p!=3&&(q.placed()||q.color||q.font||q.scale)))return false;
 if(i==14&&p!=0&&p!=2&&p!=33&&p!=5&&p!=38&&(q.placed()||q.color||q.font||q.scale))return false;
 if(i==15){if(p==5){if(q.x||q.y||q.w||q.h||q.color||q.font||q.scale||q.reserved)return false;}else if(!q.placed()||q.w<500||q.h<500||q.font||q.scale||q.reserved>15||(p!=41&&(q.reserved&8))||!q.color)return false;}
 if(i<12&&!kNativeTable[p*226+10+i*18]&&(q.placed()||q.color||q.font||q.scale))return false;
 }if(count>=17){const u8* a=b+528;s.effects={rd(a),rd(a+4),rd(a+8),rd(a+12),rd(a+16),rd(a+20),rd(a+24),rd(a+28)};if(count>=18){s.effects.replacement=rd(b+560);for(u32 j=564;j<592;j+=4)if(rd(b+j))return false;if(!(s.effects.flags&4)&&s.effects.replacement)return false;if(count==18&&!(s.effects.flags&4))return false;}else if(s.effects.flags&4)return false;if(count==19){s.effects.zoom=rd(b+592);s.effects.panX=rd(b+596);s.effects.panY=rd(b+600);for(u32 j=604;j<624;j+=4)if(rd(b+j))return false;if(!s.effects.viewport())return false;}else if(s.effects.viewport())return false;if(!s.effects.valid())return false;}out=s;return true;
}
struct RadioSprite{void* self;float x,y,w,h;u32 color;};
// Maximize square logo size, then prefer the grid with fewer vacant cells.
// Placement follows the sprite identity, independent of native draw order.
struct StationGrid {
 View box{};u32 columns=0,rows=0;float cell=0;
 explicit StationGrid(View v):box(v){
  for(u32 c=1;c<=12;c++){
   u32 r=(12+c-1)/c;
   float size=v.w/c;if(v.h/r<size)size=v.h/r;
   if(size>cell+.001f||(size>=cell-.001f&&c*r<columns*rows)){
    cell=size;columns=c;rows=r;
   }
  }
 }
 View at(u32 id)const{
  if(id<1||id>12||!columns)return {};
  u32 row=(id-1)/columns,col=(id-1)%columns,used=12-row*columns;
  if(used>columns)used=columns;
  float margin=cell*.04f;
  return {box.x+(box.w-cell*used)*.5f+col*cell+margin,
          box.y+(box.h-cell*rows)*.5f+row*cell+margin,cell-2*margin,cell-2*margin};
 }
};
struct RadioFrame{RadioSprite sprites[12]{};u32 count=0;bool bad=false;void reset(){count=0;bad=false;}
 void add(void* p,float x,float y,float w,float h,u32 c){if(count>=12||!p||!(w>0&&h>0&&w<4096&&h<4096&&x>-4096&&x<8192&&y>-4096&&y<8192)){bad=true;return;}sprites[count++]={p,x,y,w,h,c};}
 bool complete()const{return !bad&&count==12;}
 RadioSprite fitted(u32 i,View dest)const{auto s=sprites[i];if(!complete()||!(dest.w>0&&dest.h>0))return s;float l=sprites[0].x,t=sprites[0].y,r=l+sprites[0].w,b=t+sprites[0].h;for(u32 j=1;j<count;j++){auto a=sprites[j];if(a.x<l)l=a.x;if(a.y<t)t=a.y;if(a.x+a.w>r)r=a.x+a.w;if(a.y+a.h>b)b=a.y+a.h;}float f=dest.w/(r-l),g=dest.h/(b-t);if(g<f)f=g;float ox=dest.x+(dest.w-(r-l)*f)*.5f,oy=dest.y+(dest.h-(b-t)*f)*.5f;s.x=ox+(s.x-l)*f;s.y=oy+(s.y-t)*f;s.w*=f;s.h*=f;return s;}
};
// Selected station is drawn last, so derive IDs from the native sprite identity.
struct RadioTargets{
 View rects[12]{};u32 mask=0;bool bad=false;
 void clear(){mask=0;bad=false;}
 bool add(u32 station,View r){if(station<1||station>12||!(r.w>0&&r.h>0)||(mask&(1u<<(station-1)))){bad=true;return false;}rects[station-1]=r;mask|=1u<<(station-1);return true;}
 bool ready()const{return !bad&&mask==0xfff;}
 int hit(float x,float y,u32 selected)const{if(!ready())return 0;auto inside=[&](u32 i){auto r=rects[i-1];return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;};if(selected>=1&&selected<=12&&inside(selected))return int(selected);for(u32 i=12;i>0;i--)if(inside(i))return int(i);return 0;}
};
struct RadioClickResult{bool consume=false;int station=0;};
struct RadioClick{
 int pressed=0;bool wasDown=false;
 void clear(){pressed=0;wasDown=false;}
 RadioClickResult update(int hit,bool now,bool old,bool usable,bool cancel){if(!usable||cancel){pressed=0;wasDown=now;return {};}
  RadioClickResult r{};if(now&&!old&&!wasDown)pressed=hit;
  if(pressed){r.consume=true;if(!now&&old){if(hit==pressed)r.station=pressed;pressed=0;}else if(!now&&!old){pressed=0;r.consume=false;}}
  wasDown=now;return r;
 }
};
inline int radioDelta(int current,int target){return current>=1&&current<=13&&target>=1&&target<=12?target-current:0;}
