#include "core.hpp"
#include "sprites.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
static void put(u8* b,int off,u32 value){copybytes(b+off,&value,4);}
int main(){
 u8 bytes[76+4*16*16]{};
 u32 fields[]={0x3151464d,1,16,16,640,360,1,256,1,1,14,14,10,20,110,90,2000,150,0};
 copybytes(bytes,fields,sizeof(fields));
 SpriteSheet sheet;Surface s{};
 assert(sheet.parse(bytes,sizeof(bytes),1,s));
 auto q=sheet.records;View v{0,0,640,360};u32 alpha=0;
 auto first=sheet.pose(q,v,0,alpha);
 assert(first.x==10&&first.y==20&&first.w==14&&alpha==255);
 auto end=sheet.pose(q,v,1000,alpha);
 assert(end.w==21&&end.x==70.5f&&end.y==-19.5f&&alpha==0);
 for(u32 t=0;t<2000;t++){
  u32 a,b;auto x=sheet.pose(q,v,t,a);auto y=sheet.pose(q,v,2000-t,b);
  assert(std::fabs(x.x-y.x)<.001f&&std::fabs(x.y-y.y)<.001f&&a<=255&&b<=255);
 }
 for(u32 n=0;n<sizeof(bytes);n++)assert(!sheet.parse(bytes,n,1,s));
 for(int off=0;off<76;off+=4){
  auto old=rd(bytes+off);put(bytes,off,0xffffffff);
  assert(!sheet.parse(bytes,sizeof(bytes),1,s));put(bytes,off,old);
 }
 assert(!sheet.parse(bytes,sizeof(bytes),5,s));
 u8 seq[sizeof(bytes)+20]{};
 copybytes(seq,bytes,76);seq[3]='2';
 u8 keys[]={17,3,0,100,100,100,100,0,25,110,90,0,44,1,100,100,100,100,100,0};
 copybytes(seq+76,keys,sizeof(keys));
 assert(sheet.parse(seq,sizeof(seq),1,s)&&s.pixels==seq+96);
 u32 clock=99;
 assert(!sheet.active(0,0,false,30,clock)&&!sheet.active(0,1,true,40,clock));
 assert(sheet.active(0,0,true,50,clock)&&clock==0);
 assert(sheet.active(0,0,true,70,clock)&&clock==20);
 assert(!sheet.active(0,0,false,90,clock)&&sheet.active(0,0,true,110,clock)&&clock==0);
 assert(sheet.pose(sheet.records,v,500,alpha).w==42&&alpha==0);
 assert(sheet.pose(sheet.records,v,250,alpha).w==28&&alpha==128);
 assert(sheet.pose(sheet.records,v,2000,alpha).w==14&&alpha==255);
 for(u32 i=0;i<sizeof(seq);i++)assert(!sheet.parse(seq,i,1,s));
 for(int i:{0,1,2,3,4,5,7,8,14}){
  seq[76+i]=255;assert(!sheet.parse(seq,sizeof(seq),1,s));seq[76+i]=keys[i];
 }
 puts("MFQ2 interpolation, wrap, truncation and malformed keys passed");
 if(auto root=std::getenv("MENUFORGE_SPRITE_FIXTURES")){
  for(u32 page:{1u,5u}){
   std::ifstream file(std::string(root)+(page==1?"/01.mfq":"/05.mfq"),std::ios::binary);
   std::vector<u8> data{std::istreambuf_iterator<char>(file),{}};
   assert(sheet.parse(data.data(),data.size(),page,s));
   if(page==1){
    assert(sheet.count==2&&rd(sheet.records+36)==1500&&rd(sheet.records+84)==3000);
    assert(!sheet.icon(0xbaa250+41*4));
   }else{
    auto tile=sheet.icon(0xbaa250+41*4);
    assert(tile&&rd(tile)==41&&rd(s.pixels+4*(s.w+1))==0x80112233);
    assert(!sheet.icon(0xbaa251+41*4)&&!sheet.icon(0xbaa250+42*4));
   }
  }
  puts("Go-exported element and radar atlases passed");
 }
 puts("MFQ1 bounds, timings, clipping inputs and malformed records passed");
}
