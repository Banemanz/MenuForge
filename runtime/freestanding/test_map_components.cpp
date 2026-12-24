#include "core.hpp"
#include "live.hpp"
#include "map_components.hpp"
#include "map_overview.hpp"
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <cstdio>
int main(){
 unsigned layouts=0,traces=0,projections=0;
 for(auto v:{View{0,0,640,448},View{0,0,1920,1080},View{0,0,2560,1080},View{0,0,3840,2160}}){
  for(u32 x=0;x<=10000;x+=200)for(u32 y=0;y<=10000;y+=200){
   LiveRect r{v.w*.1f,v.h*.9f,v.w*.8f,v.h*.5f};
   for(u32 size:{50u,80u,120u,175u}){
    LegendTransform tr{};
    assert(tr.fit(r,v,size,x,y));auto rect=tr.rect(r);
    assert(rect.x1>=-.001f&&rect.x2<=v.w+.001f&&rect.y2>=v.h*.06f*tr.k-.001f&&rect.y1<=v.h+.001f);
    assert(std::fabs(rect.x2-rect.x1-(r.x2-r.x1)*tr.k)<.002f);
    assert(std::fabs(tr.y(r.y1-20)-rect.y1+20*tr.k)<.002f);
   }
   auto crop=mapWindow(v,true);
   for(u32 pct:{50u,100u,175u}){
    LegendTransform tr{};assert(tr.fit(r,v,pct,x,y,true));auto b=tr.rect(r);
    assert(b.x1>=crop.x-.001f&&b.x2<=crop.x+crop.w+.001f&&b.y2>=crop.y+v.h*.06f*tr.k-.001f&&b.y1<=crop.y+crop.h+.001f);
   }
   auto d=legendOffset(r,v,x,y);assert(d.valid);auto q=shiftLegend(r,d);
   assert(q.x1>=0&&q.x2<=v.w&&q.y2>=v.h*.06f-.001f&&q.y1<=v.h+.001f);
   assert(std::fabs((q.x2-q.x1)-(r.x2-r.x1))<.001f);
   assert(std::fabs((q.y1-q.y2)-(r.y1-r.y2))<.001f);++layouts;
  }
  auto d=legendOffset({0,200,100,50},v,0xffffffffu,0xffffffffu);assert(d.valid&&!d.x&&!d.y);
  assert(!legendOffset({0,50,NAN,0},v,0,0).valid);
 }
 u8 record[40]{};record[20]=7;record[36]=41;record[37]=2;record[38]=18;
 float px=1250,py=-650;copybytes(record+8,&px,4);copybytes(record+12,&py,4);
 for(u32 index=0;index<200;++index)for(u32 gen=0;gen<10;++gen)for(u32 active=0;active<2;++active){
  record[37]=active?2:0;float x=0,y=0;bool ok=decodeWaypoint((gen<<16)|index,record,40,x,y);
  assert(ok==(index<175&&gen==7&&active));if(ok)assert(x==px&&y==py);++traces;
 }
 record[37]=2;float x=0,y=0;record[38]=17;assert(!decodeWaypoint(7u<<16,record,40,x,y));record[38]=18;record[36]=40;assert(!decodeWaypoint(7u<<16,record,40,x,y));record[36]=41;px=NAN;copybytes(record+8,&px,4);assert(!decodeWaypoint(7u<<16,record,40,x,y));
 Surface tile{};tile.page=41;tile.w=1280;tile.h=720;tile.count=1;tile.regions[0]={2,800,140,1200,560};
 for(int x=-2990;x<=2990;x+=60)for(int y=-2990;y<=2990;y+=60){
  auto d=mapOverviewDot(tile,{0,0,1920,1080},float(x),float(y),3,0xffb44d,0);
  assert(d.valid&&d.x>1200&&d.x<1800&&d.y>210&&d.y<840);++projections;
 }
 assert(!mapOverviewDot(tile,{0,0,1920,1080},NAN,0,3,0,0).valid);
 std::printf("PASS: %u legend placements, %u waypoint handle checks, %u map projections\n",layouts,traces,projections);
}
