#include "core.hpp"
#include "widget_layout.hpp"
#include "map_overview.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <cmath>
int main(){
 Surface s{};s.page=41;s.w=640;s.h=360;s.count=3;s.regions[0]={0,30,40,180,80};s.regions[1]={2,280,150,500,310};s.regions[2]={4,30,100,180,140};
 const View v{0,0,640,360};const u32 mask=0x15;unsigned cases=0;
 ActionBoxes grid{};grid.reset(41);
 grid.add(0,1,{10,10,40,40},13);grid.add(1,3,{130,10,40,40},13);grid.add(2,5,{12,90,40,40},13);
 assert(grid.neighbor(41,mask,0,1,0)==2&&grid.neighbor(41,mask,2,-1,0)==0);
 assert(grid.neighbor(41,mask,0,0,1)==4&&grid.neighbor(41,mask,4,0,-1)==0);
 assert(grid.neighbor(41,1,0,0,1)<0&&grid.neighbor(34,mask,0,1,0)<0);
 Pointer spatial{};
 auto movedSpatial=spatial.apply(41,s,v,0,0,false,false,false,true,0,true,false,false,false,mask,{},&grid);
 assert(movedSpatial.selected==4&&!movedSpatial.down&&!movedSpatial.enter);
 grid.reset(41);assert(grid.neighbor(41,mask,0,1,0)<0);
 ActionBoxes links{};links.reset(41);
 links.add(0,3,{200,10,50,50});links.add(1,3,{200,80,50,50});
 assert(links.hitAt(41,v,210,20,mask)==18&&links.hitAt(41,v,210,20,1)==-1&&links.hitAt(34,v,210,20,mask)==-1);
 Pointer button{44,-1,-1,false};
 auto click=[&](int x,int y,bool held,bool focus=true){
  return button.apply(41,s,v,x,y,true,held,!held,focus,0,false,false,true,false,mask,{},&links);
 };
 assert(!click(210,20,true).enter);auto fired=click(210,20,false);
 assert(fired.enter&&fired.selected==2);
 click(210,20,true);assert(!click(300,200,false).enter);
 click(210,20,true);assert(!click(210,90,false).enter);
 click(210,20,true);assert(!click(210,20,false,false).enter);
 links.reset(41);links.add(0,5,v,1);links.add(1,3,v,2);links.add(2,3,v,4);
 assert(links.step(41,mask,4,false)==2&&links.step(41,mask,2,false)==0&&links.step(41,mask,0,false)==4);
 assert(links.step(41,mask,4,true)==0&&links.step(41,mask,2,true)==4);
 assert(links.step(41,17,4,false)==0&&links.step(34,mask,4,false)<0);
 auto move=[&](bool focus,bool enter,bool cancel){
  return button.apply(41,s,v,0,0,false,false,false,focus,4,true,false,enter,cancel,mask,{},&links);
 };
 auto nav=move(true,false,false);assert(nav.selected==2&&!nav.down&&!nav.up&&!nav.enter);
 assert(move(true,true,false).enter&&move(true,false,true).exit&&!move(false,false,false).down);
 links.reset(41);assert(move(true,false,false).down);
 links.reset(4);links.add(1,5,v);assert(links.hitAt(4,v,100,100,16)==36);
 links.reset(4);links.add(1,1,v);assert(!links.used);
 links.reset(3);links.add(0,3,v);assert(links.hitAt(3,v,25,25,4)==18);
 links.reset(37);links.add(0,1,v);assert(links.hitAt(37,v,25,25,1)==16);
 links.reset(9);links.add(0,2,v);assert(!links.used);
 // Test every press/release pair across a fine screen grid, with spurious native
 // enter signals set on both frames as they were with the stock hit rectangles.
 for(int x=0;x<=640;x+=20)for(int y=0;y<=360;y+=20){
  int a=hit(s,v,x,y,mask);
  for(int xx=0;xx<=640;xx+=20)for(int yy=0;yy<=360;yy+=20){
   int b=hit(s,v,xx,yy,mask);Pointer p{44,-1,-1,false};
   auto down=p.apply(41,s,v,x,y,true,true,false,true,0,false,false,true,false,mask);assert(!down.enter);
   auto up=p.apply(41,s,v,xx,yy,true,false,true,true,0,false,false,true,false,mask);
   assert(up.enter==(a>=0&&a==b));if(up.enter)assert(up.selected==a);
   auto idle=p.apply(41,s,v,xx,yy,true,false,false,true,0,false,false,true,false,mask);assert(!idle.enter);++cases;
  }
 }
 Pointer p{44,-1,-1,false};auto step=[&](int x,int y,bool mouse,bool now,bool old,bool focus,int sel,bool enter,bool exit,u32 page=41){return p.apply(page,s,v,x,y,mouse,now,old,focus,sel,false,false,enter,exit,mask);};
 step(50,50,true,true,false,true,0,false,false);step(50,50,true,true,true,false,0,true,false);assert(!step(50,50,true,false,true,true,0,true,false).enter);
 step(50,50,true,true,false,true,0,false,false);assert(!step(50,50,true,false,true,true,0,true,true).enter);
 step(50,50,true,true,false,true,0,false,false);assert(!step(50,50,true,false,true,true,0,true,false,42).enter);
 p.clear();assert(step(600,340,false,false,false,true,2,true,false).enter);assert(step(600,340,false,false,false,true,4,true,false).selected==4);
 assert(!step(50,50,false,false,false,true,2,true,true).enter);
 // HWR3 is opt-in, and can never turn into a native action slot.
 u8 w[528]{};copybytes(w,"HWR3",4);auto put=[&](u32 off,u32 n){copybytes(w+off,&n,4);};put(4,41);put(8,16);u32 off=16+15*32;put(off,6500);put(off+4,1800);put(off+8,3000);put(off+12,6000);put(off+16,0xffffffff);put(off+28,7);
 WidgetLayout layout{};assert(readWidgetLayout(w,528,41,layout));assert(layout.box[15].placed()&&layout.box[15].reserved==7);assert(!readWidgetLayout(w,527,41,layout));put(off+28,8);assert(readWidgetLayout(w,528,41,layout));put(off+28,16);assert(!readWidgetLayout(w,528,41,layout));put(off+28,7);put(4,5);assert(!readWidgetLayout(w,528,5,layout));
 for(int y=-2990;y<=2990;y+=10)for(int x=-2990;x<=2990;x+=10){auto dot=mapPreviewDot({320,30,240,240},float(x),float(y),3,0x4deeff);assert(dot.valid&&dot.x-dot.radius>=319.99f&&dot.x+dot.radius<=560.01f&&dot.y-dot.radius>=29.99f&&dot.y+dot.radius<=270.01f);}
 std::printf("PASS: %u press/release pairs; keyboard, focus loss, cancellation, page transitions, HWR3 and native map projection\n",cases);
}
