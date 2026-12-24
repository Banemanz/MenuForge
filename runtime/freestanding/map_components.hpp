#pragma once
// Pure map presentation helpers; native CRect stores left,bottom,right,top.
struct LegendOffset {int x=0,y=0;bool valid=false;};
inline int legendAxis(float low,float high,float limit,float margin,u32 anchor){
 if(anchor==0xffffffffu)return 0;
 float lower=margin-low,upper=limit-high;
 int lo=int(lower);if(float(lo)<lower)++lo;
 int hi=int(upper);if(float(hi)>upper)--hi;
 if(lo>hi)return 0;
 int delta=int(limit*anchor*.0001f-low);
 return delta<lo?lo:delta>hi?hi:delta;
}
inline LegendOffset legendOffset(LiveRect r,View v,u32 x,u32 y){
 if(!(v.w>0&&v.h>0&&v.w<=4096&&v.h<=4096&&v.x==0&&v.y==0))return {};
 if((x>10000&&x!=0xffffffffu)||(y>10000&&y!=0xffffffffu))return {};
 if(!(r.x1>=-v.w&&r.x2<=2*v.w&&r.x2>r.x1&&r.y1>=-v.h&&r.y1<=2*v.h&&r.y2>=-v.h&&r.y2<=2*v.h&&r.y1!=r.y2))return {};
 float top=r.y1<r.y2?r.y1:r.y2,bottom=r.y1>r.y2?r.y1:r.y2;
 return {legendAxis(r.x1,r.x2,v.w,0,x),legendAxis(top,bottom,v.h,v.h*.06f,y),true};
}
inline LiveRect shiftLegend(LiveRect r,LegendOffset d){
 return {r.x1+d.x,r.y1+d.y,r.x2+d.x,r.y2+d.y};
}
// 175 native traces, each 40 bytes. Verify handle generation and active/type/
// display/sprite fields before accepting the two world coordinates.
inline bool decodeWaypoint(u32 handle,const u8* trace,u32 n,float& x,float& y){
 if(!trace||n!=40||!handle||handle==0xffffffffu||(handle&0xffff)>=175||!(handle>>16)||rd16(trace+20)!=(handle>>16))return false;
 if(!(trace[37]&2)||((trace[38]>>2)&15)!=4||(trace[38]&3)<2||trace[36]!=41)return false;
 float px=0,py=0;copybytes(&px,trace+8,4);copybytes(&py,trace+12,4);
 if(!(px>=-2990.f&&px<=2990.f&&py>=-2990.f&&py<=2990.f))return false;
 x=px;y=py;return true;
}

// Only ordinary coordinate sprites, not moving entities, contact points,
// entry/exit transformed points or the separately decoded CODEWAY waypoint.
struct OverviewBlip {float x=0,y=0;u32 sprite=0;bool revealGate=false;};
inline bool decodeOverviewBlip(const u8* trace,u32 n,u32 low,u32 high,OverviewBlip& out){
 if(!trace||n!=40||!(trace[37]&2)||((trace[38]>>2)&15)!=4||(trace[38]&3)<2||rd(trace+32))return false;
 u32 id=trace[36];if(!id||id>=64||id==41||!((id<32?low:high)&(1u<<(id&31))))return false;
 float x=0,y=0;copybytes(&x,trace+8,4);copybytes(&y,trace+12,4);
 if(!(x>=-2990.f&&x<=2990.f&&y>=-2990.f&&y<=2990.f))return false;
 out={x,y,id,(trace[37]&4)!=0};return true;
}

// Use one transform for the native window and all row primitives. DrawWindow
// computes its own title position from the already transformed rectangle.
struct LegendTransform {
 float x0=0,y0=0,left=0,top=0,k=1;
 float x(float v)const{return left+(v-x0)*k;}
 float y(float v)const{return top+(v-y0)*k;}
 LiveRect rect(LiveRect r)const{return {x(r.x1),y(r.y1),x(r.x2),y(r.y2)};}
 bool fit(LiveRect r,View v,u32 percent,u32 px,u32 py,bool full=false){
  if(!legendOffset(r,v,px,py).valid||percent<50||percent>175||(!full&&percent==100))return false;
  float heading=v.h*.06f;
  v=mapWindow(v,full);
  x0=r.x1;y0=r.y1<r.y2?r.y1:r.y2;
  float w=r.x2-r.x1,h=(r.y1>r.y2?r.y1:r.y2)-y0;
  k=percent*.01f;
  if(w*k>v.w)k=v.w/w;
  if((h+heading)*k>v.h)k=v.h/(h+heading);
  left=px==0xffffffffu?x0-v.x:v.w*px*.0001f;
  top=py==0xffffffffu?y0-v.y:v.h*py*.0001f;
  if(left+w*k>v.w)left=v.w-w*k;
  if(top+h*k>v.h)top=v.h-h*k;
  if(left<0)left=0;
  if(top<heading*k)top=heading*k;
  left+=v.x;top+=v.y;
  return true;
 }
};
