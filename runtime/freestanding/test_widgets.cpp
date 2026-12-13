#include "core.hpp"
#include "rows.hpp"
#include "widget_layout.hpp"
#include "panel.hpp"
#include <cassert>
#include <fstream>
#include <vector>
#include <iostream>
#include <cmath>
static void put(u8* b,u32 n){for(int i=0;i<4;i++)b[i]=n>>(i*8);}
static std::vector<u8> read(const std::string& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){WidgetLayout w{};u8 b[496]{};copybytes(b,"HWR2",4);put(b+4,3);put(b+8,15);put(b+16+13*32,500);put(b+20+13*32,8700);put(b+24+13*32,9000);put(b+28+13*32,1000);assert(readWidgetLayout(b,sizeof(b),3,w));assert(w.box[13].placed());assert(!readWidgetLayout(b,sizeof(b)-1,3,w));put(b+28+13*32,2000);assert(!readWidgetLayout(b,sizeof(b),3,w));put(b+28+13*32,1000);put(b+16+13*32+20,5);assert(!readWidgetLayout(b,sizeof(b),3,w));put(b+16+13*32+20,0);assert(readWidgetLayout(b,sizeof(b),3,w));
 RadioFrame f;for(u32 i=0;i<12;i++)f.add((void*)(size_t)(i+1),float(i)*30,300,20,20,i==5?0xffffffff:0x1effffff);assert(f.complete());View v{0,0,1920,1080};auto d=w.box[13].rect(v);for(u32 i=0;i<12;i++){auto s=f.fitted(i,d);assert(s.x>=d.x-.01f&&s.y>=d.y-.01f&&s.x+s.w<=d.x+d.w+.01f&&s.y+s.h<=d.y+d.h+.01f);assert(std::fabs(s.w-s.h)<.001f&&s.color==f.sprites[i].color);}f.add((void*)1,0,0,1,1,0);assert(!f.complete());
 for(auto area:{View{20,40,1200,90},View{4,7,315,310},View{8,90,84,1300},View{0,0,170,490}}){
  StationGrid grid(area); RadioTargets test;
  for(u32 id=12;id;id--){
   auto r=grid.at(id);assert(r.w>0&&r.w==r.h&&r.x>=area.x&&r.y>=area.y&&r.x+r.w<=area.x+area.w&&r.y+r.h<=area.y+area.h);
   assert(test.add(id,r));
  }
  for(int id=1;id<=12;id++){auto r=grid.at(id);assert(test.hit(r.x+r.w*.5f,r.y+r.h*.5f,11)==id);}
 }
 assert(StationGrid({0,0,1200,80}).columns==12&&StationGrid({0,0,80,1200}).columns==1);
 RadioTargets targets;for(u32 i=1;i<=12;i++)assert(targets.add(i,{float(i*20),10,18,18}));assert(targets.ready());assert(targets.hit(21,11,1)==1&&targets.hit(39,11,1)==0&&targets.hit(241,11,1)==12);RadioClick click;auto c=click.update(2,true,false,true,false);assert(c.consume&&!c.station);c=click.update(2,false,true,true,false);assert(c.consume&&c.station==2);assert(radioDelta(13,2)==-11&&radioDelta(2,12)==10&&!radioDelta(0,2)&&!radioDelta(2,0));click.update(2,true,false,true,false);c=click.update(3,false,true,true,false);assert(c.consume&&!c.station);click.update(2,true,false,true,false);click.update(2,true,true,false,false);c=click.update(2,false,true,true,false);assert(!c.consume&&!c.station);assert(!targets.add(1,{0,0,1,1})&&!targets.ready());
 PanelFrame panel;assert(!panel.complete(2));panel.invoked=true;assert(panel.complete(2)&&!panel.complete(0));panel.textCount=1;assert(panel.complete(0));panel.bad=true;assert(!panel.complete(0));WidgetBox q{4200,1200,5300,7600};auto tr=panelTransform(0,v,q);assert(std::fabs(tr.x(tr.src.x)-tr.dst.x)<.01f&&std::fabs(tr.y(tr.src.y+tr.src.h)-tr.dst.y-tr.dst.h)<.01f);
 if(argc>1){u32 n=0;for(u32 p=0;p<44;p++){char id[]={char('0'+p/10),char('0'+p%10),0};auto a=read(std::string(argv[1])+"/"+id+"/widgets.hwr");assert(readWidgetLayout(a.data(),a.size(),p,w));if(p==0||p==2)assert(w.box[14].placed());if(p==3)assert(w.box[13].placed());n++;}std::cout<<n<<" widget layout records validated\n";}
 std::cout<<"HWR bounds, radio strip fit, native panel transform and capture completeness passed\n";
}
