#pragma once
// Read-only world position projection for the stock overview texture.
// Source geometry is the baked 16:9 page, not the current D3D viewport.
struct MapDot {float x=0,y=0,radius=0;u32 color=0xff4deeff;bool valid=false;};
inline MapDot mapOverviewDot(const Surface& s,View v,float worldX,float worldY,u32 percent,u32 color,u32 border){
 if(s.page!=41||!s.w||!s.h||!(v.w>0&&v.h>0)||percent<1||percent>8||border>100||
    !(worldX>=-2990.f&&worldX<=2990.f&&worldY>=-2990.f&&worldY<=2990.f))return {};
 for(u32 i=0;i<s.count;i++){
  const auto& q=s.regions[i];if(q.slot!=2)continue;
  float cx=(q.l+q.r)*.5f,cy=(q.t+q.b)*.5f;
  float inset=float(s.w)*border*.0001f;
  // Chromium: label-image inset 3% horizontally, 8% vertically,
  // with contain/center for square artwork. Border thickness is in cqw.
  float w=(q.r-q.l-2*inset)*.94f,h=(q.b-q.t-2*inset)*.84f;
  float side=w<h?w:h;if(!(side>4))return {};
  float half=side*.5f,dx=v.w/s.w,dy=v.h/s.h,scale=dx<dy?dx:dy;
  float radius=side*scale*float(percent)*.005f;
  if(radius<1)radius=1;
  float u=worldX/2990.f,t=-worldY/2990.f;
  float x=v.x+(cx+u*half)*dx,y=v.y+(cy+t*half)*dy;
  float left=v.x+(cx-half)*dx+radius,right=v.x+(cx+half)*dx-radius;
  float top=v.y+(cy-half)*dy+radius,bottom=v.y+(cy+half)*dy-radius;
  if(!(left<=right&&top<=bottom))return {};
  if(x<left)x=left;if(x>right)x=right;if(y<top)y=top;if(y>bottom)y=bottom;
  return {x,y,radius,0xff000000u|(color&0xffffff),true};
 }
 return {};
}
