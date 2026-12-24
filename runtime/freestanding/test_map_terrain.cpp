#include <initializer_list>
#include <cassert>
#include <cstdio>
#include "core.hpp"
#include "live.hpp"
#include "map_overview.hpp"
#include "widget_layout.hpp"
#include "special.hpp"
#include "guide.hpp"
static void put(u8* b,u32 off,u32 v){for(unsigned i=0;i<4;++i)b[off+i]=u8(v>>(i*8));}
int main(){
 u8 b[672]{};put(b,0,0x31545348);put(b,4,5);put(b,8,0xffffffff);put(b,20,100);put(b,24,0xffffff);put(b,28,1);put(b,40,10000);put(b,44,10000);put(b,56,100);put(b,84,100);put(b,88,0xffffff);put(b,96,0xffffffff);put(b,100,0xffffffff);put(b,112,0xffffff);
 RadarTable table{};LiveStyle extended{};
 put(b,128,25);put(b,132,2);put(b,136,0x80000001);put(b,140,85);put(b,144,60);put(b,148,0x1144ee);
 put(b,472,150|(90<<8));put(b,476,0x112233);
 assert(readStyle(b,656,5,extended,&table)&&extended.legendScale==85&&extended.mapIconOpacity==25);
 put(b,656,100);put(b,660,7);put(b,76,0x800000a0);
 assert(readStyle(b,664,5,extended,&table)&&extended.mapMode==7&&extended.pulse&&extended.revealMS==160);
 put(b,660,63);put(b,664,0xff88ee44);put(b,668,8);
 assert(readStyle(b,672,5,extended)&&extended.routeWidth==8&&extended.routeColor==0xff88ee44);
 put(b,668,11);assert(!readStyle(b,672,5,extended));put(b,668,3);
 put(b,664,1);assert(!readStyle(b,672,5,extended));put(b,664,0);
 static GuideMesh mesh{};
 Guide g{};g.clip={0,0,3840,2160};g.info=g.target=true;g.metres=8181;g.zoom10=134;
 g.a={0,0,0,0,true};g.b={3840,2160,0,0,true};
 for(int i=1;i<=10;i++)for(int j=0;j<2;j++){
  g.width=i;g.dashed=j;mesh.build(g);
  assert(mesh.count>12&&mesh.count%6==0&&mesh.count<=GuideMesh::Capacity);
 }
 mesh.build({});assert(mesh.count==0);
 assert(guideLength(3,4)>4.999f&&guideLength(3,4)<5.001f);
 puts("Map readout, route batch and style limits passed");
 put(b,660,8);assert(!readStyle(b,664,5,extended));put(b,76,0);
 for(float width:{800.f,1280.f,1920.f,2560.f,3440.f,3840.f}){
  View dst{0,0,width,1080},src=mapWindow(dst,true);
  assert(src.x>width*60/640&&src.y>1080*60/448);
  float ratio=(src.w*640/width)/(src.h*448/1080)-width/1080;
  assert(ratio>-.001&&ratio<.001);
  for(int x=0;x<width;x+=19)for(int y=0;y<1080;y+=17){
   int a,b;assert(inversePointer(src,dst,x,y,a,b));
   float dx=src.x+x*src.w/width-a,dy=src.y+y*src.h/1080-b;
   assert(dx>=0&&dx<1&&dy>=0&&dy<1);
  }
 }
 View box{0,0,100,100};
 auto route=clipGuide({-20,50,0,0,true},{120,50,0,0,true},box,1);
 assert(route.a.valid&&route.a.x>-.001f&&route.a.x<.001f&&route.b.x>99.999f&&route.b.x<100.001f);
 assert(!clipGuide({-20,-5,0,0,true},{120,-5,0,0,true},box,1).a.valid);
 assert(!clipGuide({},route.a,box,1).a.valid);
 puts("Fullscreen inverse pointer, aspect, guide clipping and extended style passed");
 for(u32 pct=0;pct<=200;pct++){
  put(b,656,pct);
  assert(readStyle(b,660,5,extended,&table)==(pct>=50&&pct<=175));
 }
 assert(!readStyle(b,660,41,extended));
 assert(!readStyle(b,655,5,extended)&&!readStyle(b,656,41,extended));
 for(int id=-20;id<=80;id++){
  assert(hiddenLegendRow(extended,id)==(id==1||id==32||id==63));
  auto icon=table.lookup(0xbaa250+id*4,{100,100,0xffffff});
  assert(icon.scale==(id==41?150:100)&&icon.opacity==(id==41?90:100)&&icon.tint==(id==41?0x112233:0xffffff));
 }
 assert(table.lookup(0xbaa250+41*4+1,{100,100,0}).scale==100);
 for(u32 off:{128u,132u,140u,144u,148u,472u,476u,648u,652u}){
  u32 old=rd(b+off);put(b,off,0xffffffff);assert(!readStyle(b,656,5,extended,&table));put(b,off,old);
 }
 for(u32 a=0;a<256;a++)for(u32 k=0;k<=100;k++)assert(radarOpacity((a<<24)|0xabcdef,k)==(((a*k+50)/100)<<24|0xabcdef));
 assert(readStyle(b,128,5,extended,&table)&&table.lookup(0xbaa250+41*4,{100,100,0}).scale==100);
 LiveStyle s;const u32 native=0xc8aa896f;
 for(u32 len:{64u,80u,96u,112u,128u}){assert(readStyle(b,len,5,s));assert(s.terrainTint==0xffffff&&mapWaterRGBA(native,s)==native&&mapUnrevealedRGBA(native,s)==native);}
 unsigned tested=0;
 for(u32 f=0;f<8;++f)for(u32 a=0;a<256;++a){
  put(b,116,(f&1)?0x123456:0);put(b,120,(f&2)?0xabcdef:0);put(b,124,(f<<8)|((f&4)?a:0));assert(readStyle(b,128,5,s));
  assert(mapWaterRGBA(native,s)==((f&1)?0xc8563412:native));
  u32 expected=(f&2)?0xefcdab:0xaa896f;expected|=((f&4)?a:0xc8)<<24;assert(mapUnrevealedRGBA(native,s)==expected);++tested;
 }
 put(b,124,0x800);assert(!readStyle(b,128,5,s));put(b,124,1);put(b,116,0);put(b,120,0);assert(!readStyle(b,128,5,s));put(b,124,0);put(b,112,0x1000000);assert(!readStyle(b,128,5,s));put(b,112,0x123456);assert(readStyle(b,128,5,s));assert(tintRGBA(0xffffffff,s.terrainTint)==0xff563412);assert(!readStyle(b,127,5,s));assert(!readStyle(b,128,41,s));
 std::printf("PASS: %u terrain flag/opacity combinations, legacy lengths, RGB order and malformed records\n",tested);
}
