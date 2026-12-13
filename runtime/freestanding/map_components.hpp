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
