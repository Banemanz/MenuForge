#include "core.hpp"
#include "live.hpp"
#include "map_overview.hpp"
#include "map_components.hpp"
#include <cassert>
#include <fstream>
#include <vector>
#include <iostream>
#include <cmath>
std::vector<u8> read(const std::string& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
void put(u8* p,u32 n){for(int i=0;i<4;i++)p[i]=n>>(i*8);}
int main(int argc,char** argv){for(u32 curve=0;curve<4;curve++){
 u32 d=200|(curve<<16);
 assert(fadeAlpha(0,d)==0&&fadeAlpha(200,d)==255);
 for(u32 i=1;i<=200;i++)assert(fadeAlpha(i,d)>=fadeAlpha(i-1,d));
}
u8 b[64]{};copybytes(b,"HST1",4);put(b+4,5);put(b+8,0xff12ab34);put(b+12,200);put(b+16,2);put(b+20,110);put(b+24,0xffffff);put(b+28,1);put(b+32,1000);put(b+36,2000);put(b+40,8000);put(b+44,6000);put(b+48,0xffff0000);put(b+56,50);LiveStyle s;
 for(u32 i=0;i<7;i++){
  put(b+12,200|(2<<16)|(i<<18));
  assert(readStyle(b,64,5,s)==(i<6));
  if(i<6)assert(s.marker==i&&s.fade==(200|(2<<16)));
 }
 put(b+12,200);assert(readStyle(b,64,5,s));assert(s.font==2&&s.scale==110&&s.map==1);assert(!readStyle(b,63,5,s)&&!readStyle(b,64,6,s));auto q=mapView({0,0,1000,500},s);assert(std::fabs(q.x-200)<.01&&std::fabs(q.y-100)<.01&&std::fabs(q.w-600)<.01&&std::fabs(q.h-300)<.01);assert(tintRGBA(0xff804020,0xffffff)==0xff804020);assert(tintRGBA(0xff804020,0xff0000)==0xff000020);assert(sliderRGBA(0xfff1cbac,s)==0xff0000ff);auto r=resizeSegment({0,0,10,20},50);assert(r.y1==10&&r.y2==20);assert(fadeAlpha(100,200)==127&&fadeAlpha(200,200)==255);put(b+40,10000);assert(!readStyle(b,64,5,s));put(b+40,8000);put(b+60,1);assert(readStyle(b,64,5,s)&&s.bakedTitle);put(b+60,2);assert(!readStyle(b,64,5,s));
 u8 ext[80]{};copybytes(ext,b,64);put(ext+60,1);put(ext+40,8000);put(ext+12,200);
 put(ext+64,0xff112233);put(ext+68,0xff556677);put(ext+72,20);put(ext+76,150);
 LiveStyle fx;assert(readStyle(ext,80,5,fx));assert(!readStyle(ext,79,5,fx));
 assert(focusColor(fx,true,true)==0xff556677&&focusColor(fx,true,false)==0xff112233&&focusColor(fx,false,true)==fx.selection);
 put(ext+72,61);assert(!readStyle(ext,80,5,fx));
 u8 mapExt[96]{};copybytes(mapExt,ext,80);put(mapExt+72,20);
 put(mapExt+80,7);put(mapExt+84,150);put(mapExt+88,0x44aaff);
 assert(readStyle(mapExt,96,5,fx)&&fx.mapFlags==7&&fx.mapIconScale==150&&fx.mapIconTint==0x44aaff);
 assert(!readStyle(mapExt,95,5,fx));put(mapExt+80,8);assert(!readStyle(mapExt,96,5,fx));put(mapExt+80,7);
 put(mapExt+84,201);assert(!readStyle(mapExt,96,5,fx));put(mapExt+84,50);
 put(mapExt+92,1);assert(!readStyle(mapExt,96,5,fx));put(mapExt+92,0xff123456);assert(readStyle(mapExt,96,5,fx)&&fx.mapBackground==0xff123456);put(mapExt+92,0);
 put(mapExt+28,0);assert(!readStyle(mapExt,96,5,fx));put(mapExt+28,1);
 auto icon=scaleMapIcon({10,30,30,10},150);assert(icon.x1==5&&icon.y1==35&&icon.x2==35&&icon.y2==5);
 u8 overview[96]{};copybytes(overview,ext,80);put(overview+4,41);put(overview+28,0);
 for(int j=32;j<48;j+=4)put(overview+j,0);put(overview+72,20);put(overview+80,1);put(overview+84,3);put(overview+88,0x4deeff);put(overview+92,12);
 assert(readStyle(overview,96,41,fx)&&fx.overviewSize==3&&fx.overviewBorder==12);
 Surface tile{};tile.page=41;tile.w=1280;tile.h=720;tile.count=1;tile.regions[0]={2,800,140,1200,560};
 auto center=mapOverviewDot(tile,{0,0,1280,720},0,0,3,0x4deeff,12);
 assert(center.valid&&center.x==1000&&center.y==350);
 auto nw=mapOverviewDot(tile,{0,0,1280,720},-2990,2990,3,0x4deeff,12);assert(nw.valid&&nw.x<center.x&&nw.y<center.y);
 assert(!mapOverviewDot(tile,{0,0,1280,720},3000,0,3,0,12).valid);
 put(overview+84,9);assert(!readStyle(overview,96,41,fx));
 u8 legend[112]{};copybytes(legend,mapExt,96);
 put(legend+28,1);put(legend+96,500);put(legend+100,800);put(legend+104,0x112233);put(legend+108,0x300);
 assert(readStyle(legend,112,5,fx)&&fx.legendX==500&&fx.legendFlags==0x300);
 put(legend+100,10001);assert(!readStyle(legend,112,5,fx));put(legend+100,10000);
 auto d=legendOffset({64,400,576,224},{0,0,640,448},500,10000);assert(d.valid&&d.x==-32&&d.y==48);
 u8 wp[112]{};copybytes(wp,overview,96);put(wp+84,3);put(wp+80,3);put(wp+96,0xffb44d);
 assert(readStyle(wp,112,41,fx)&&fx.overviewFlags==3&&fx.overviewWaypointColor==0xffb44d);
 assert(!readStyle(wp,96,41,fx));put(wp+80,2);assert(readStyle(wp,112,41,fx)&&fx.overviewFlags==2);
 put(wp+100,1);assert(!readStyle(wp,112,41,fx));
 u8 trace[40]{};trace[20]=7;trace[36]=41;trace[37]=2;trace[38]=18;
 float wx=1234,wy=-567,xx=0,yy=0;copybytes(trace+8,&wx,4);copybytes(trace+12,&wy,4);
 assert(decodeWaypoint(7u<<16,trace,40,xx,yy)&&xx==wx&&yy==wy);
 assert(!decodeWaypoint(6u<<16,trace,40,xx,yy));assert(!decodeWaypoint((7u<<16)|175,trace,40,xx,yy));
 trace[37]=0;assert(!decodeWaypoint(7u<<16,trace,40,xx,yy));
 FocusMotion motion;assert(motion.update(41,1,0xfffffff0,100)==0);
 assert(motion.update(41,1,34,100)==.875f&&motion.update(41,1,100,100)==1&&motion.update(41,2,105,100)==0);
 u8 labels[116]{};copybytes(labels,"HLT1",4);put(labels+4,41);put(labels+8,1);copybytes(labels+12,kNativeTable+41*226+11,8);copybytes(labels+20,"Return",7);LabelSet l;assert(readLabels(labels,116,41,l));assert(equalbytes(lookupLabel(l,(char*)labels+12),"Return",7));labels[20]='~';assert(!readLabels(labels,116,41,l));labels[20]='R';labels[12]='!';assert(!readLabels(labels,116,41,l));
 if(argc>1){int n=0;for(u32 p=0;p<44;p++){char id[]={char('0'+p/10),char('0'+p%10),0};auto base=std::string(argv[1])+"/"+id+"/";auto a=read(base+"style.hst"),b=read(base+"labels.hlt");if(a.empty()&&b.empty())continue;assert(readStyle(a.data(),a.size(),p,s)&&readLabels(b.data(),b.size(),p,l));n++;}std::cout<<n<<" exported style/label pairs verified\n";}std::cout<<"Style, geometry, tint, slider, fade and label validation passed\n";}
