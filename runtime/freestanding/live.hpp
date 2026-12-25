#pragma once
// HST1/HLT1: explicit, bounded presentation-only workspace data. Old workspaces
// with no records use defaults. Native action identity is never writable here.
struct RadarStyle {u32 scale,opacity,tint;};
struct RadarTable {
 RadarStyle icons[63]{};
 RadarStyle lookup(u32 sprite,RadarStyle fallback)const{
  u32 offset=sprite-0xbaa250u;
  if(offset<4||offset>63*4||offset%4)return fallback;
  auto icon=icons[offset/4-1];
  return icon.scale?icon:fallback;
 }
};
struct LiveStyle {
 RadarStyle legendIconDefault()const{return {legendScale,legendOpacity,legendTint};}

 u32 selection=0xffffcc66,fade=0,font=0,scale=100,tint=0xffffff,map=0,x=0,y=0,w=0,h=0,fill=0,empty=0,sliderHeight=100,bakedTitle=0,marker=0,hover=0,pressed=0,focusTint=0,revealMS=0,mapFlags=0,mapIconScale=100,mapIconTint=0xffffff,mapBackground=0,overviewSize=0,overviewColor=0x4deeff,overviewBorder=0,overviewFlags=0,overviewWaypointColor=0xffb44d,legendX=0xffffffffu,legendY=0xffffffffu,legendFill=0,legendFlags=0,terrainTint=0xffffff,waterColor=0,unrevealedColor=0,terrainFlags=0,overviewBlipColor=0xd9e7ef,overviewBlipSize=2,overviewMaskLow=0xfffffffeu,overviewMaskHigh=0xfffffdffu,overviewZoom=100,overviewPanX=50,overviewPanY=50,mapIconOpacity=100,legendHiddenLow=0,legendHiddenHigh=0,legendPanel=100,legendScale=100,legendOpacity=100,legendTint=0xffffff;
 bool compactLegend=false,routeExtended=false;u32 hiddenRadar[2]{},routeOutline=0x0a141e,routeEdge=1,routeOpacity=100;
 bool hidesRadar(u32 sprite)const{
  u32 offset=sprite-0xbaa250u;
  if(offset>=256||offset%4)return false;
  return (hiddenRadar[offset/128]&(1u<<((offset/4)&31)))!=0;
 }
 bool pulse=false;u32 mapMode=0,routeColor=0,routeWidth=0;
};
inline bool radarRouteEnabled(const LiveStyle& style,bool force){
 return style.routeOpacity&&!(style.mapMode&64)&&(force||(style.mapMode&2));
}
inline bool readStyle(const u8* b,u32 n,u32 p,LiveStyle& out,RadarTable* table=nullptr){
 if(!b||(n!=64&&n!=80&&n!=96&&n!=112&&n!=128&&n!=656&&n!=672&&n!=688&&n!=664&&n!=660&&n!=144)||p>=44||rd(b)!=0x31545348||rd(b+4)!=p||rd(b+60)>1)return false;
 LiveStyle s{rd(b+8),rd(b+12),rd(b+16),rd(b+20),rd(b+24),rd(b+28),rd(b+32),rd(b+36),rd(b+40),rd(b+44),rd(b+48),rd(b+52),rd(b+56),rd(b+60)};
 if(n>=80){
  s.hover=rd(b+64);s.pressed=rd(b+68);s.focusTint=rd(b+72);s.revealMS=rd(b+76)&0x7fffffff;s.pulse=rd(b+76)>>31;
  if((s.hover&&s.hover>>24!=255)||(s.pressed&&s.pressed>>24!=255)||s.focusTint>60||s.revealMS>1000)return false;
 }
 if((n>=656&&p!=5)||(n==128&&p!=5&&p!=41)||(n==144&&p!=41))return false;
 if(n>=96){
  if(p==5){
   s.mapFlags=rd(b+80);s.mapIconScale=rd(b+84);s.mapIconTint=rd(b+88);s.mapBackground=rd(b+92);
   if(s.map!=1||s.mapFlags>7||s.mapIconScale<50||s.mapIconScale>200||s.mapIconTint>0xffffff||(s.mapBackground&&s.mapBackground>>24!=255))return false;
  }else if(p==41){
   s.overviewSize=rd(b+84);s.overviewColor=rd(b+88);s.overviewBorder=rd(b+92);
   s.overviewFlags=rd(b+80);
   if(s.map||s.overviewFlags<1||s.overviewFlags>15||!(s.overviewFlags&7)||(n==96&&s.overviewFlags!=1)||(n==112&&(s.overviewFlags<2||s.overviewFlags>3))||(n==128&&!(s.overviewFlags&12))||s.overviewSize<1||s.overviewSize>8||s.overviewColor>0xffffff||s.overviewBorder>100)return false;
  }else return false;
 }
 if(n>=112&&p==41){
  s.overviewWaypointColor=rd(b+96);
  if(s.overviewWaypointColor>0xffffff||rd(b+100)||rd(b+104)||rd(b+108))return false;
 }else if(n>=112){
  if(p!=5)return false;
  s.legendX=rd(b+96);s.legendY=rd(b+100);s.legendFill=rd(b+104);s.legendFlags=rd(b+108);
  if((s.legendX>10000&&s.legendX!=0xffffffffu)||(s.legendY>10000&&s.legendY!=0xffffffffu)||s.legendFill>0xffffff||s.legendFlags>0x3ff||(!(s.legendFlags&0x100)&&s.legendFill)||(!(s.legendFlags&0x200)&&(s.legendFlags&255)))return false;
 }
 if(n>=128&&p==41){
  s.overviewBlipColor=rd(b+112);s.overviewBlipSize=rd(b+116);s.overviewMaskLow=rd(b+120);s.overviewMaskHigh=rd(b+124);
  if(s.overviewBlipColor>0xffffff||s.overviewBlipSize<1||s.overviewBlipSize>8||(s.overviewMaskLow&1)||(s.overviewMaskHigh&0x200)||!(s.overviewMaskLow|s.overviewMaskHigh))return false;
 }else if(n==128||n>=656){
  s.terrainTint=rd(b+112);s.waterColor=rd(b+116);s.unrevealedColor=rd(b+120);s.terrainFlags=rd(b+124);
  if(s.terrainTint>0xffffff||s.waterColor>0xffffff||s.unrevealedColor>0xffffff||s.terrainFlags>0x7ff||(!(s.terrainFlags&0x100)&&s.waterColor)||(!(s.terrainFlags&0x200)&&s.unrevealedColor)||(!(s.terrainFlags&0x400)&&(s.terrainFlags&255)))return false;
 }
 if(n>=656){
  if(n==688){
   s.routeExtended=true;s.hiddenRadar[0]=rd(b+672);s.hiddenRadar[1]=rd(b+676);s.routeOutline=rd(b+680);
   s.compactLegend=(b[684]&128)!=0;s.routeEdge=b[684]&127;s.routeOpacity=rd(b+684)>>8;
   if(p!=5||(s.hiddenRadar[0]&1)||s.routeOutline>0xffffff||s.routeEdge>5||s.routeOpacity>100)return false;
  }
  if(n>=672){
   s.mapMode=rd(b+660);s.routeColor=rd(b+664);s.routeWidth=rd(b+668);
   if(!(s.mapMode&32)||(s.mapMode&128)||(s.mapMode>>8)>10||s.routeWidth>10||(s.routeColor&&s.routeColor>>24!=255))return false;
  }
  if(n==664){s.mapMode=rd(b+660);if(!s.mapMode||s.mapMode>7)return false;}
  if(n>=660){s.legendPanel=rd(b+656);if(s.legendPanel<50||s.legendPanel>175)return false;}
  s.mapIconOpacity=rd(b+128);s.legendHiddenLow=rd(b+132);s.legendHiddenHigh=rd(b+136);
  if(s.mapIconOpacity>100||(s.legendHiddenLow&1))return false;
  s.legendScale=rd(b+140);s.legendOpacity=rd(b+144);s.legendTint=rd(b+148);
  if(s.legendScale<50||s.legendScale>200||s.legendOpacity>100||s.legendTint>0xffffff)return false;
  for(u32 i=152;i<656;i+=8){
   u32 cfg=rd(b+i),rgb=rd(b+i+4);
   if(!cfg&&!rgb)continue;
   if((cfg&255)<50||(cfg&255)>200||(cfg>>8)>100||rgb>0xffffff)return false;
  }
 }
 if(n==144){
  s.overviewZoom=rd(b+128);s.overviewPanX=rd(b+132);s.overviewPanY=rd(b+136);
  if(s.overviewZoom<101||s.overviewZoom>400||s.overviewPanX>100||s.overviewPanY>100||rd(b+140))return false;
 }
 s.marker=s.fade>>18;s.fade&=0x3ffff;
 if(s.marker>5||(s.selection>>24)!=255||(s.fade&65535)>1000||(s.fade>>16)>3||s.font>4||s.scale<75||s.scale>125||s.tint>0xffffff||s.map>1||s.sliderHeight<30||s.sliderHeight>100||(s.fill&&(s.fill>>24)!=255)||(s.empty&&(s.empty>>24)!=255))return false;
 if(s.map){if(p!=5||s.x>8000||s.y>8000||s.w<2000||s.h<2000||s.w>10000||s.h>10000||s.x+s.w>10000||s.y+s.h>10000)return false;}
 else if(s.x||s.y||s.w||s.h)return false;
 if(table&&p==5){
  for(u32 i=0;i<63;i++){
   u32 cfg=n>=656?rd(b+152+i*8):0;
   table->icons[i]={cfg&255,cfg>>8,n>=656?rd(b+156+i*8):0};
  }
 }
 out=s;return true;
}
struct FocusMotion {
 u32 page=44,start=0;int slot=-1;
 float update(u32 p,int target,u32 now,u32 duration){
  if(page!=p||slot!=target){page=p;slot=target;start=now;}
  u32 age=now-start;
  if(!duration||age>=duration)return 1.f;
  float t=1.f-float(age)/duration;return 1.f-t*t*t;
 }
};
inline u32 focusColor(const LiveStyle& s,bool hovered,bool down){
 if(hovered&&down&&s.pressed)return s.pressed;
 return hovered&&s.hover?s.hover:s.selection;
}
// Each intercepted call donates one native position, including hidden rows.
// The next visible ID consumes the oldest free position across column breaks.
struct LegendFlow {
 int px[175],py[175];u32 seen=0,used=0;
 void reset(){seen=used=0;}
 bool place(int& x,int& y,bool hidden){
  if(seen>=175)return !hidden;
  px[seen]=x;py[seen++]=y;
  if(hidden)return false;
  x=px[used];y=py[used++];return true;
 }
};
inline bool hiddenLegendRow(const LiveStyle& s,int id){
 return id>0&&id<64&&((id<32?s.legendHiddenLow:s.legendHiddenHigh)&(1u<<(id&31)));
}
inline u32 radarOpacity(u32 color,u32 percent){
 return (color&0xffffff)|((((color>>24)*percent+50)/100)<<24);
}
inline u32 tintRGBA(u32 rgba,u32 rgb){return (rgba&0xff000000)|((rgba&255)*((rgb>>16)&255)/255)|((((rgba>>8)&255)*((rgb>>8)&255)/255)<<8)|((((rgba>>16)&255)*(rgb&255)/255)<<16);}
inline u32 rgbToRGBA(u32 rgb,u32 alpha){return (alpha&0xff000000)|((rgb>>16)&255)|(rgb&0xff00)|((rgb&255)<<16);}
inline u32 mapWaterRGBA(u32 orig,const LiveStyle& s){return (s.terrainFlags&0x100)?rgbToRGBA(s.waterColor,orig):orig;}
inline u32 mapUnrevealedRGBA(u32 orig,const LiveStyle& s){if(s.terrainFlags&0x200)orig=rgbToRGBA(s.unrevealedColor,orig);if(s.terrainFlags&0x400)orig=(orig&0xffffff)|((s.terrainFlags&255)<<24);return orig;}
inline u32 sliderRGBA(u32 orig,const LiveStyle& s){if((orig&0xffffff)==0xf1cbac&&s.fill)return rgbToRGBA(s.fill,orig);if((orig&0xffffff)==0x6b5a4a&&s.empty)return rgbToRGBA(s.empty,orig);return orig;}
struct LiveRect {float x1,y1,x2,y2;};
inline LiveRect scaleMapIcon(LiveRect r,u32 percent){
 float cx=(r.x1+r.x2)*.5f,cy=(r.y1+r.y2)*.5f,f=float(percent)*.01f;
 return {cx+(r.x1-cx)*f,cy+(r.y1-cy)*f,cx+(r.x2-cx)*f,cy+(r.y2-cy)*f};
}
inline LiveRect resizeSegment(LiveRect r,u32 percent){float f=float(percent)*.01f;if(r.y1>r.y2)r.y2=r.y1+(r.y2-r.y1)*f;else r.y1=r.y2+(r.y1-r.y2)*f;return r;}
// Inset inside the stock 60-unit border. Keep world units square.
inline View mapWindow(View v,bool full){
 if(!full)return v;
 float w=516,h=324;
 if(w*v.h>h*v.w)w=h*v.w/v.h;else h=w*v.h/v.w;
 w*=v.w/640;h*=v.h/448;
 return {(v.w-w)/2,(v.h-h)/2,w,h};
}
inline View mapView(View v,const LiveStyle& s,bool stretch=false){if(s.mapMode&1)return v;View q{v.x+v.w*s.x*.0001f,v.y+v.h*s.y*.0001f,v.w*s.w*.0001f,v.h*s.h*.0001f};if(stretch)return q;if(q.w*v.h>q.h*v.w){float w=q.h*v.w/v.h;q.x+=(q.w-w)*.5f;q.w=w;}else{float h=q.w*v.h/v.w;q.y+=(q.h-h)*.5f;q.h=h;}return q;}
inline u32 fadeAlpha(u32 elapsed,u32 duration){u32 curve=duration>>16;duration&=65535;
 if(!duration||elapsed>=duration)return 255;
 u32 t=elapsed*255u/duration;
 if(curve==1)return t*t*(765-2*t)/65025;
 if(curve==2)return t*t/255;
 if(curve==3)return 255-(255-t)*(255-t)/255;
 return t;}
struct LabelRow{char key[8];char text[96];};
struct LabelSet{u32 count=0;LabelRow rows[13]{};};
inline bool sameKey(const char* a,const char* b){for(u32 i=0;i<8;i++){if(a[i]!=b[i])return false;if(!a[i])return true;}return false;}
inline bool validLabelKey(u32 p,const char* k){if(!k[0]||k[7])return false;const u8* base=kNativeTable+p*226;if(sameKey((const char*)base,k))return true;for(u32 i=0;i<12;i++){const u8* e=base+10+i*18;if(e[0]&&sameKey((const char*)e+1,k))return true;}return false;}
inline bool readLabels(const u8* b,u32 n,u32 p,LabelSet& out){if(!b||n<12||p>=44||rd(b)!=0x31544c48||rd(b+4)!=p)return false;u32 count=rd(b+8);if(count>13||n!=12+104*count)return false;LabelSet l{};l.count=count;for(u32 i=0;i<count;i++){auto& row=l.rows[i];copybytes(&row,b+12+i*104,104);if(!validLabelKey(p,row.key)||!row.text[0]||row.text[95])return false;for(u32 j=0;j<i;j++)if(sameKey(row.key,l.rows[j].key))return false;for(u32 j=0;row.text[j];j++){u8 c=u8(row.text[j]);if(c<32||c>126||c=='~')return false;}}out=l;return true;}
inline char* lookupLabel(LabelSet& set,const char* key){if(!key)return nullptr;for(u32 i=0;i<set.count;i++)if(sameKey(set.rows[i].key,key))return set.rows[i].text;return nullptr;}
