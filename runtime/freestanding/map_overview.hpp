#pragma once
// Read-only world position projection for the stock overview texture.
// Source geometry is the baked 16:9 page, not the current D3D viewport.
struct MapDot {float x=0,y=0,radius=0;u32 color=0xff4deeff;bool valid=false;};
inline MapDot mapPreviewDot(View r,float x,float y,u32 percent,u32 color,View uv={0,0,1,1}){
 if(!(r.w>0&&r.h>0&&x>=-2990.f&&x<=2990.f&&y>=-2990.f&&y<=2990.f)||percent<1||percent>8)return {};
 float radius=(r.w<r.h?r.w:r.h)*percent*.005f;if(radius<1)radius=1;
 if(r.w<2*radius||r.h<2*radius)return {};
 float u=(x/5980.f+.5f-uv.x)/uv.w,t=(.5f-y/5980.f-uv.y)/uv.h;if(!(u>=0&&u<=1&&t>=0&&t<=1))return {};
 float px=r.x+u*r.w,py=r.y+t*r.h;
 if(px<r.x+radius)px=r.x+radius;if(px>r.x+r.w-radius)px=r.x+r.w-radius;
 if(py<r.y+radius)py=r.y+radius;if(py>r.y+r.h-radius)py=r.y+r.h-radius;
 return {px,py,radius,0xff000000u|(color&0xffffff),true};
}
inline MapDot mapOverviewDot(const Surface& s,View v,float worldX,float worldY,u32 percent,u32 color,u32 border,bool centered=true,u32 zoom=100,u32 panX=50,u32 panY=50){
 if(s.page!=41||!s.w||!s.h||!(v.w>0&&v.h>0)||percent<1||percent>8||border>100||zoom<100||zoom>400||panX>100||panY>100||
    !(worldX>=-2990.f&&worldX<=2990.f&&worldY>=-2990.f&&worldY<=2990.f))return {};
 for(u32 i=0;i<s.count;i++){
  const auto& q=s.regions[i];if(q.slot!=2)continue;
  // Border is an inset box-shadow, not a CSS border. It does not alter the
  // label-image containing block. Legacy exports use left center; newer
  // explicitly centered tiles use center center. Both use contain.
  float w=(q.r-q.l)*.94f,h=(q.b-q.t)*.84f;
  float side=w<h?w:h;if(!(side>4))return {};
  float cx=centered?(q.l+q.r)*.5f:q.l+(q.r-q.l)*.03f+side*.5f,cy=(q.t+q.b)*.5f;
  float half=side*.5f,dx=v.w/s.w,dy=v.h/s.h,scale=dx<dy?dx:dy;
  float radius=side*scale*float(percent)*.005f;
  if(radius<1)radius=1;
  // CSS background-position uses a fraction of the overflow, not a world center.
  // Compute exactly the same normalized coordinates as the square image crop.
  float z=zoom*.01f;
  float u=(worldX/5980.f+.5f)*z-(z-1.f)*panX*.01f;
  float t=(.5f-worldY/5980.f)*z-(z-1.f)*panY*.01f;
  if(!(u>=0&&u<=1&&t>=0&&t<=1))return {};
  u=u*2.f-1.f;t=t*2.f-1.f;
  float x=v.x+(cx+u*half)*dx,y=v.y+(cy+t*half)*dy;
  float left=v.x+(cx-half)*dx+radius,right=v.x+(cx+half)*dx-radius;
  float top=v.y+(cy-half)*dy+radius,bottom=v.y+(cy+half)*dy-radius;
  if(!(left<=right&&top<=bottom))return {};
  if(x<left)x=left;if(x>right)x=right;if(y<top)y=top;if(y>bottom)y=bottom;
  return {x,y,radius,0xff000000u|(color&0xffffff),true};
 }
 return {};
}

// At most 175 native traces, plus the separately styled player and waypoint.
struct RoadPoint {float x,y;};
struct RoadPath {
 static constexpr u32 Max=1024;
 RoadPoint points[Max];
 u32 count;
 float metres;
};
struct Guide {
 MapDot a{},b{};u32 color=0;
 View clip{};
 float width=3;
 bool dashed=false,info=false;
 u32 metres=0,zoom10=0;
 bool target=false;
 const RoadPath* road=nullptr;
 View world{};
 float metresPerPixel=0;
 u32 edge=1,outline=0x0a141e,opacity=100;
 RoadPoint routeHead{};u32 routeNext=0;
};
// Clip in projected space, including routes with both ends outside.
inline Guide clipGuide(MapDot a,MapDot b,View v,u32 color){
 if(!a.valid||!b.valid)return {};
 float lo=0,hi=1,dx=b.x-a.x,dy=b.y-a.y;
 auto axis=[&](float x,float delta,float l,float r){
  if(!delta)return x>=l&&x<=r;
  float t=(l-x)/delta,u=(r-x)/delta;
  if(t>u){float tmp=t;t=u;u=tmp;}
  if(t>lo)lo=t;if(u<hi)hi=u;return lo<=hi;
 };
 if(!axis(a.x,dx,v.x,v.x+v.w)||!axis(a.y,dy,v.y,v.y+v.h))return {};
 b.x=a.x+dx*hi;b.y=a.y+dy*hi;a.x+=dx*lo;a.y+=dy*lo;
 return {a,b,color};
}
struct MapDotList {
 static constexpr u32 Capacity=175;
 MapDot dots[Capacity]{};u32 count=0;
 void clear(){count=0;}
 bool add(MapDot p){if(!p.valid||count>=Capacity)return false;dots[count++]=p;return true;}
};
struct MapMarkerVertex{float x,y,z,rhw;u32 color;};
struct MapMarkerBatch{
 static constexpr u32 Capacity=MapDotList::Capacity*12+30;
 MapMarkerVertex vertices[Capacity];u32 count=0;
 void diamond(MapDot p,float scale,u32 color){
  if(!p.valid||count+6>Capacity||!(p.radius>0))return;
  float r=p.radius*scale,x=p.x-.5f,y=p.y-.5f;
  MapMarkerVertex a[]={ {x,y-r,0,1,color},{x-r,y,0,1,color},{x+r,y,0,1,color},
                        {x-r,y,0,1,color},{x,y+r,0,1,color},{x+r,y,0,1,color} };
  copybytes(vertices+count,a,sizeof(a));count+=6;
 }
 void build(const MapDotList* points,MapDot player,MapDot waypoint){
  count=0;
  if(points&&points->count<=MapDotList::Capacity)for(u32 i=0;i<points->count;i++){
   auto p=points->dots[i];diamond(p,1,0xff080b10);diamond(p,.68f,p.color);
  }
  diamond(waypoint,1,0xff080b10);diamond(waypoint,.72f,waypoint.color);diamond(waypoint,.28f,0xff080b10);
  diamond(player,1,0xff080b10);diamond(player,.67f,player.color);
 }
};
