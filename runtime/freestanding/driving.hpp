#pragma once
#include "guide.hpp"

// Clip before projection. Clamping each endpoint independently would create
// phantom chords across the minimap when the road runs outside the circle.
inline bool radarSegment(RoadPoint& a,RoadPoint& b,float radius){
 // Most distant nodes are outside the same edge of the bounding square.
 if((a.x>radius&&b.x>radius)||(a.x<-radius&&b.x<-radius)||
    (a.y>radius&&b.y>radius)||(a.y<-radius&&b.y<-radius))return false;
 float x=b.x-a.x,y=b.y-a.y,n=x*x+y*y;
 if(!(radius>0&&radius<=1&&n>.00000001f&&n<1.e8f))return false;
 if(a.x*a.x+a.y*a.y<=radius*radius&&b.x*b.x+b.y*b.y<=radius*radius)return true;
 float t=-(a.x*x+a.y*y)/n;
 if(t<0)t=0;if(t>1)t=1;
 auto inside=[&](float k){
  float u=a.x+k*x,v=a.y+k*y;return u*u+v*v<=radius*radius;
 };
 if(!inside(t))return false;
 auto clip=[&](float k){
  if(inside(k))return k;
  float p=t;
  for(int j=0;j<18;j++){
   float m=(k+p)*.5f;
   if(inside(m))p=m;else k=m;
  }
  return p;
 };
 float lo=clip(0),hi=clip(1);
 b={a.x+hi*x,a.y+hi*y};a={a.x+lo*x,a.y+lo*y};
 return hi>lo;
}
inline bool routeDue(bool same,bool valid,u32 elapsed,float moved2){
 if(!same)return true;
 // A failed search near a streaming boundary should recover promptly
 // once the car has moved 30 m. Stationary misses keep the longer backoff.
 if(!valid)return elapsed>=2500||(elapsed>=750&&moved2>=900);
 // A large position jump can leave the whole cached route off radar.
 // Only shorten the interval when the current route was valid.
 return (elapsed>=500&&moved2>=144)||(elapsed>=250&&moved2>=3600);
}
// Trim only near the beginning of the cached route. A distant overpass
// crossing the same XY must never skip a later portion of the trip.
struct RoadStart {RoadPoint point;u32 next;};
inline RoadStart roadStart(const RoadPath& path,RoadPoint player){
 RoadStart best{path.points[0],1};float nearest=225,travelled=0;
 for(u32 i=1;i<path.count&&i<=6&&travelled<45;i++){
  auto a=path.points[i-1],b=path.points[i];
  float dx=b.x-a.x,dy=b.y-a.y,n=dx*dx+dy*dy;
  if(n<.001f)continue;
  float t=((player.x-a.x)*dx+(player.y-a.y)*dy)/n;
  if(t<0)t=0;if(t>1)t=1;
  RoadPoint p={a.x+t*dx,a.y+t*dy};
  float x=player.x-p.x,y=player.y-p.y,d=x*x+y*y;
  if(d<nearest){nearest=d;best={p,i};}
  travelled+=guideLength(dx,dy);
 }
 return best;
}
// Recheck an apparent missed turn only between the regular search thresholds.
// At most six cached segments, no native node access. Elevation catches stacked roads.
inline bool roadRefresh(bool same,const RoadPath& path,u32 elapsed,float moved2,RoadPoint car,float dz){
 if(routeDue(same,path.count!=0,elapsed,moved2))return true;
 if(elapsed<500||path.count<2||path.count>RoadPath::Max)return false;
 if(dz>=10||dz<=-10)return true;
 if(moved2<64)return false;
 auto near=roadStart(path,car).point;
 float x=near.x-car.x,y=near.y-car.y;
 return x*x+y*y>=64;
}
// Keep distance current while the cached path still begins behind the car.
inline float distanceFromHead(const RoadPath& path,RoadStart start){
 if(!start.next||start.next>=path.count||path.count>RoadPath::Max)return 0;
 float left=path.metres;
 for(u32 i=1;i<=start.next;i++){
  auto a=path.points[i-1],b=i==start.next?start.point:path.points[i];
  left-=guideLength(b.x-a.x,b.y-a.y);
 }
 return left>0?left:0;
}
inline float remainingRoad(const RoadPath& path,RoadPoint player){
 if(path.count<2||path.count>RoadPath::Max)return 0;
 return distanceFromHead(path,roadStart(path,player));
}
struct RadarAxes{
 RoadPoint center,right,up;
 RoadPoint screen(RoadPoint p)const{
  return {center.x+p.x*(right.x-center.x)+p.y*(up.x-center.x),
          center.y+p.x*(right.y-center.y)+p.y*(up.y-center.y)};
 }
};
struct RadarLine{RoadPoint a,b,normal;};
struct RadarRoad {
 RadarLine lines[RoadPath::Max];
 u32 count;
 template<class Transform>
 void build(const RoadPath& path,Transform radar,const RadarAxes& axes,float width,bool dashed,u32 color,GuideMesh& mesh,const RoadPoint* player=nullptr,u32 edge=1,u32 outline=0x09141c,u32 opacity=100){
  count=mesh.count=0;
  if(!opacity||path.count<2||path.count>RoadPath::Max||!(width>=1&&width<=10))return;
  float rx=guideLength(axes.right.x-axes.center.x,axes.right.y-axes.center.y);
  float ry=guideLength(axes.up.x-axes.center.x,axes.up.y-axes.center.y);
  float r=rx<ry?rx:ry;
  if(!(r>=12&&r<4096))return;
  float radius=1-(width*.5f+edge+1)/r;
  auto start=player?roadStart(path,*player):RoadStart{path.points[0],1};
  auto prev=radar(start.point);
  for(u32 i=start.next;i<path.count;i++){
   auto a=prev,b=radar(path.points[i]);prev=b;
   if(!radarSegment(a,b,radius))continue;
   a=axes.screen(a);b=axes.screen(b);
   float dx=b.x-a.x,dy=b.y-a.y,len=guideLength(dx,dy);
   if(!(len>.05f&&len<8192))continue;
   // Bound gaps on long links while reserving one strip per remaining node.
   u32 parts=dashed?1+u32(len/15):1;
   u32 available=RoadPath::Max-count-(path.count-i-1);
   if(parts>available)parts=available;
   RoadPoint normal={-dy/len,dx/len};
   if(!dashed||len<=4){lines[count++]={a,b,normal};continue;}
   for(u32 j=0;j<parts;j++){
    float first=float(j)/parts,last=(j+.72f)/parts;
    lines[count++]={{a.x+dx*first,a.y+dy*first},{a.x+dx*last,a.y+dy*last},normal};
   }
  }
  for(int pass=edge?0:1;pass<2;pass++){
   float h=.5f*width+(pass?0:edge);
   u32 ink=routeInk(pass?color:outline,opacity);
   for(u32 i=0;i<count;i++){
    const auto& line=lines[i];
    mesh.strip(line.a.x,line.a.y,line.b.x,line.b.y,line.normal.x*h,line.normal.y*h,ink);
   }
  }
 }
};
