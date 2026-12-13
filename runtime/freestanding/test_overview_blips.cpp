#include "core.hpp"
#include "live.hpp"
#include "map_components.hpp"
#include "map_overview.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
static void put(u8* b,u32 off,u32 v){for(unsigned i=0;i<4;++i)b[off+i]=u8(v>>(i*8));}
static void near(float a,float b){assert(std::fabs(a-b)<.01f);}
int main(){
 u8 record[128]{};put(record,0,0x31545348);put(record,4,41);put(record,8,0xffffffff);put(record,20,100);put(record,24,0xffffff);put(record,56,100);put(record,84,3);put(record,88,0x4deeff);put(record,96,0xffb44d);put(record,112,0xd9e7ef);put(record,116,2);put(record,120,0xfffffffe);put(record,124,0xfffffdff);
 LiveStyle s;unsigned records=0;
 for(u32 n:{96u,112u,128u})for(u32 f=0;f<32;++f){
  put(record,80,f);bool expected=n==96?f==1:n==112?(f==2||f==3):f<16&&(f&7)&&(f&12);
  assert(readStyle(record,n,41,s)==expected);++records;
 }
 put(record,80,15);assert(readStyle(record,128,41,s)&&s.overviewBlipColor==0xd9e7ef&&s.overviewBlipSize==2);
 put(record,120,1);assert(!readStyle(record,128,41,s));put(record,120,0xfffffffe);put(record,124,0x200);assert(!readStyle(record,128,41,s));put(record,124,0xfffffdff);put(record,116,9);assert(!readStyle(record,128,41,s));put(record,116,2);
 // Exhaustively test the relevant flag bytes and sprite IDs, including signed native IDs.
 unsigned traces=0;u8 b[40]{};float x=100,y=-200;copybytes(b+8,&x,4);copybytes(b+12,&y,4);
 for(u32 id=0;id<256;++id)for(u32 flags=0;flags<8;++flags)for(u32 type=0;type<16;++type)for(u32 display=0;display<4;++display){
  b[36]=u8(id);b[37]=u8(flags);b[38]=u8(type*4+display);OverviewBlip q;
  bool ok=decodeOverviewBlip(b,40,0xfffffffeu,0xfffffdffu,q);
  assert(ok==(id>0&&id<64&&id!=41&&(flags&2)&&type==4&&display>=2));
  if(ok){assert(q.sprite==id&&q.revealGate==((flags&4)!=0));near(q.x,x);near(q.y,y);}++traces;
 }
 b[36]=5;b[37]=2;b[38]=18;OverviewBlip q;assert(!decodeOverviewBlip(b,40,1u<<6,0,q));assert(decodeOverviewBlip(b,40,1u<<5,0,q));put(b,32,1);assert(!decodeOverviewBlip(b,40,~0u,~0u,q));put(b,32,0);x=NAN;copybytes(b+8,&x,4);assert(!decodeOverviewBlip(b,40,~0u,~0u,q));x=3000;copybytes(b+8,&x,4);assert(!decodeOverviewBlip(b,40,~0u,~0u,q));
 Surface tile{};tile.page=41;tile.w=1280;tile.h=720;tile.count=1;tile.regions[0]={2,500,100,1200,400};
 auto left=mapOverviewDot(tile,{0,0,1280,720},0,0,3,0xabcdef,100,false);auto center=mapOverviewDot(tile,{0,0,1280,720},0,0,3,0xabcdef,100,true);assert(left.valid&&center.valid);near(left.x,647);near(center.x,850);near(left.y,250);near(center.y,250);
 auto same=mapOverviewDot(tile,{0,0,1280,720},0,0,3,0xabcdef,0,true);near(same.radius,center.radius);near(same.x,center.x);
 unsigned projections=0;
 for(View v:{View{0,0,640,448},View{0,0,1920,1080},View{0,0,2560,1080},View{10,10,3840,2160}})for(bool c:{false,true})for(int xx=-2990;xx<=2990;xx+=60)for(int yy=-2990;yy<=2990;yy+=60){
  auto p=mapOverviewDot(tile,v,float(xx),float(yy),8,0xabcdef,100,c);assert(p.valid);
  float artLeft=c?724.f:521.f,artRight=artLeft+252.f;
  assert(p.x-p.radius>=v.x+artLeft*v.w/tile.w-.001f&&p.x+p.radius<=v.x+artRight*v.w/tile.w+.001f);
  assert(p.y-p.radius>=v.y+124.f*v.h/tile.h-.001f&&p.y+p.radius<=v.y+376.f*v.h/tile.h+.001f);++projections;
 }
 MapDotList points;for(u32 i=0;i<175;++i)assert(points.add(center));assert(!points.add(center));assert(!points.add({}));
 static MapMarkerBatch batch{};batch.build(&points,center,left);assert(batch.count==MapMarkerBatch::Capacity);assert(batch.vertices[0].color==0xff080b10&&batch.vertices[6].color==center.color);assert(batch.vertices[batch.count-1].color==center.color);
 batch.build(nullptr,center,left);assert(batch.count==30);batch.build(nullptr,{},{});assert(!batch.count);
 std::printf("PASS: %u record combinations, %u trace filter cases, %u projections; full-capacity marker batch\n",records,traces,projections);
}
