#include "core.hpp"
#include "widget_layout.hpp"
#include "special.hpp"
#include <cassert>
#include <cstdio>
int main(){
 for(int start=0;start<2;start++)for(int middle=0;middle<2;middle++){
  MapDrag drag{};
  assert(drag.suppress(start,true,false)==!start);
  assert(drag.suppress(middle,true,true)==!(start&&middle));
  assert(drag.suppress(true,true,true)==!(start&&middle));
  assert(drag.suppress(true,false,true)==!(start&&middle));
  assert(!drag.suppress(true,true,false));
 }
 MapDrag fresh{};assert(fresh.suppress(true,true,true));
 Surface s{};s.page=41;s.w=640;s.h=360;s.count=3;s.regions[0]={0,20,50,180,90};s.regions[1]={2,20,100,180,140};s.regions[2]={4,20,150,180,190};View canvas{0,0,640,360},preview{220,50,380,270};unsigned cases=0;
 for(int x=0;x<640;x+=16)for(int y=0;y<360;y+=16)for(int xx=0;xx<640;xx+=16)for(int yy=0;yy<360;yy+=16){
  int a=previewHit(s,canvas,x,y,0x15,preview),b=previewHit(s,canvas,xx,yy,0x15,preview);Pointer p{44,-1,-1,false};
  auto d=p.apply(41,s,canvas,x,y,true,true,false,true,0,false,false,true,false,0x15,preview);assert(!d.enter);
  auto u=p.apply(41,s,canvas,xx,yy,true,false,true,true,0,false,false,true,false,0x15,preview);assert(u.enter==(a>=0&&a==b));if(u.enter)assert(u.selected==pointerSlot(a));++cases;
 }
 Pointer p{44,-1,-1,false};p.apply(41,s,canvas,250,60,true,true,false,true,0,false,false,false,false,0x15,preview);assert(!p.apply(41,s,canvas,250,60,true,false,true,true,0,false,false,true,false,0x15,{}).enter);
 assert(previewHit(s,canvas,250,60,1,preview)==-1);s.page=34;assert(previewHit(s,canvas,250,60,0x15,preview)==-1);
 // Map Back remains a distinct region; native-map clicks do not dispatch it.
 s.page=5;s.count=1;s.regions[0]={0,20,320,180,350};p.clear();
 p.apply(5,s,canvas,300,100,true,true,false,true,0,false,false,true,false,1);assert(!p.apply(5,s,canvas,300,100,true,false,true,true,0,false,false,true,false,1).enter);
 p.apply(5,s,canvas,40,330,true,true,false,true,0,false,false,true,false,1);assert(p.apply(5,s,canvas,40,330,true,false,true,true,0,false,false,true,false,1).enter);
 int ox,oy;assert(!inversePointer(canvas,preview,20,330,ox,oy));assert(inversePointer(canvas,preview,410,185,ox,oy)&&ox==320&&oy==180);
 std::printf("PASS: %u distinct map preview click pairs, missing preview, page and slot guard, Back and viewport mapping\n",cases);
}
