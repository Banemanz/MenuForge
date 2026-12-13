#include "core.hpp"
#include "key_rows.hpp"
#include "os_cursor.hpp"
#include "cursor.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
static void testOrder(){
 struct Record{u32 rect[4]{};};
 struct {u32 page=38,extraCount=110;Record extras[110]{};} a;
 struct Band{float top,bottom,srcTop,srcBottom;} bands[30];
 KeyOrder o;
 for(u32 mode=0;mode<2;mode++)for(bool joy:{false,true}){
  u32 total=mode?25:28,base=mode?28:0,n=mode?25:joy?28:22;
  for(u32 i=0;i<total;i++)a.extras[4+2*(base+i)].rect[0]=total-i;
  o.build(a,mode,joy);
  assert(o.n==n&&o.slices(bands)==n+2);
  for(u32 j=0;j<n;j++){
   assert(o.source[j]==n-1-j);
   assert(bands[j].bottom==bands[j+1].top);
   for(int h:{448,720,1080,2160}){
    View v{0,0,640,float(h)};
    int y=int((69+(j+.5f)*o.step)*h/448);
    int src=o.nativeY(y,v);
    assert(src>=bands[j+1].srcTop*h&&src<bands[j+1].srcBottom*h);
   }
  }
 }
}
static void testWeighted(){
 struct Record{u32 rect[4]{};};
 struct {u32 page=38,extraCount=110;Record extras[110]{};} a;
 struct Band{float top,bottom,srcTop,srcBottom;} bands[30];
 for(u32 i=0;i<53;i++)a.extras[4+i*2].rect[2]=i%2?50:250;
 for(u32 mode=0;mode<2;mode++)for(bool joy:{false,true}){
  KeyOrder o;o.build(a,mode,joy);assert(o.custom&&o.n);
  assert(o.slices(bands)==o.n+2);
  for(int h:{448,720,1080,2160}){
   View v{0,0,640,float(h)};
   for(u32 i=0;i<o.n;i++){
    auto b=bands[i+1];assert(b.top==bands[i].bottom&&b.bottom>b.top);
    int y=int((b.top+b.bottom)*h*.5f);int hit=o.nativeY(y,v);
    assert(hit>=b.srcTop*h&&hit<b.srcBottom*h);
   }
   assert(o.nativeY(5,v)==5&&o.nativeY(h-1,v)==h-1);
  }
 }
}
int main(){testWeighted();testOrder();for(unsigned i=0;i<64;i++)assert(suppressSystemCursor(i&1,i&2,i&4,i&8,i&16,i&32)==(i==63));for(auto v:{View{0,0,640,448},View{0,0,1920,1080},View{0,0,1280,720}})for(u32 mode=0;mode<2;mode++)for(bool joy:{false,true}){float step=keyRowStep(mode,joy,v);u32 n=mode?25:joy?28:22;for(u32 i=0;i<n;i++){float y=69*v.h/448+step*i;assert(keyRowIndex(mode,joy,y,v)==int(i+(mode?28:0)));assert(keyRowIndex(mode,joy,float(int(y)),v)==int(i+(mode?28:0)));auto l=keyTextBox(mode,joy,v,v.w*40/640,y,false);auto r=keyTextBox(mode,joy,v,v.w*270/640,y,true);assert(l.w>0&&r.w>0&&l.x+l.w<r.x&&l.h<step&&r.h<step);assert(l.y+l.h<=v.h);}assert(keyRowIndex(mode,joy,0,v)<0);}u8 b[24]={'H','C','R','1',64,0,0,0,32,0,0,0,200,0,0,0,0x88,0x13,0,0,0x10,0x27,0,0};CursorSpec c;assert(readCursor(b,24,c));auto r=cursorRect(c,{0,0,1000,600},100,200);assert(std::fabs(r.x-90)<.001&&std::fabs(r.y-190)<.001&&r.w==20&&r.h==10);b[4]=0;assert(!readCursor(b,24,c));assert(!readCursor(b,23,c));CursorPass passes[]={{true,(void*)1},{false,(void*)1},{true,(void*)2}};assert(!replayCursorPass(passes,3,0,true,false));assert(replayCursorPass(passes,3,1,true,false)&&replayCursorPass(passes,3,2,true,false));assert(replayCursorPass(passes,3,0,false,false)&&replayCursorPass(passes,3,0,true,true));std::cout<<"key row geometry, native rounding, cursor hotspot and malformed data passed\n";}
