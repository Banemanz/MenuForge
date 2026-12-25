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
 assert(BindingFrame::percent(75,150)==50&&BindingFrame::percent(120,100)==100);
 assert(!BindingFrame::percent(12,0)&&!BindingFrame::percent(-5,100));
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
 u8 live[sizeof(seq)+4]{};
 copybytes(live,seq,76);live[3]='3';live[77]=11;live[78]=129;live[79]=50;
 copybytes(live+80,keys,20);live[80]=0;live[80+17]=80;
 assert(sheet.parse(live,sizeof(live),1,s)&&sheet.vitals);
 BindingFrame inputs{};SpritePose layer[16]{};
 inputs.value[11]=49;assert(!sheet.resolve(0,v,0,false,0,inputs,layer));
 inputs.value[11]=50;assert(sheet.resolve(0,v,0,false,50,inputs,layer));
 assert(sheet.resolve(0,v,0,false,3050,inputs,layer)&&layer[0].alpha==204);
 inputs.value[11]=0;assert(!sheet.resolve(0,v,0,false,3060,inputs,layer));
 inputs.value[11]=95;assert(sheet.resolve(0,v,0,false,3070,inputs,layer)&&layer[0].alpha==255);
 puts("MFQ3 health gate, exact terminal opacity and reactivation passed");
 puts("MFQ2 interpolation, wrap, truncation and malformed keys passed");
 u8 longest[65]={64};for(u32 n=1;n<=64;n++)longest[n]=7;
 LiveCaption maximum;maximum.format(longest,inputs,0,0,0,0,0xffffffff);
 assert(maximum.size==448);
 if(auto root=std::getenv("MENUFORGE_SPRITE_FIXTURES")){
  std::ifstream fresh(std::string(root)+"/34.mfq",std::ios::binary);
  if(fresh){
   std::vector<u8> bytes{std::istreambuf_iterator<char>(fresh),{}};
   assert(sheet.parse(bytes.data(),bytes.size(),34,s)&&sheet.vitals&&sheet.captions[0]);
   LiveCaption result;inputs.value[11]=42;
   auto caption=sheet.captions[0];result.format(caption,inputs,0,605,34,0,0);
   assert(std::string((char*)result.chars,result.size)==std::string("CJ ") + char(128) + " 10:05\nHP 42%");
   assert(sheet.captionStyle&&rd(sheet.captionStyle)==0x0233bbff);
   CaptionLayout fit{};View box{10,10,200,100};fit.fit(result,box);
   assert(fit.lines==2&&fit.left(box,1,2)>fit.left(box,0,2)&&fit.left(box,0,1)==16);
   auto styleOffset=sheet.captionStyle-bytes.data();
   bytes[styleOffset+3]=3;assert(!sheet.parse(bytes.data(),bytes.size(),34,s));bytes[styleOffset+3]=2;
   auto offset=caption-bytes.data();
   assert(result.emphasis[result.size-1]==15&&result.emphasis[result.size-3]==15&&result.emphasis[0]==0);
   assert(rd(bytes.data()+offset-4)==0x03ffbb66);
   bytes[offset-1]=13;assert(sheet.parse(bytes.data(),bytes.size(),34,s));bytes[offset-1]=14;assert(!sheet.parse(bytes.data(),bytes.size(),34,s));bytes[offset-1]=3;
   auto buttonOnly=bytes;
   buttonOnly.erase(buttonOnly.begin()+offset,buttonOnly.begin()+styleOffset+4);
   assert(sheet.parse(buttonOnly.data(),buttonOnly.size(),34,s)&&sheet.extras&&sheet.extras[3]==3&&!sheet.captions[0]);
   buttonOnly[offset-1]=14;assert(!sheet.parse(buttonOnly.data(),buttonOnly.size(),34,s));
   auto old=bytes;old[3]='6';old.erase(old.begin()+offset-4,old.begin()+offset);
   assert(!sheet.parse(old.data(),old.size(),34,s));
   for(u32 j=1;j<=old[offset-4];j++){
    auto& c=old[offset-4+j];if(c==9||(c>=11&&c<=14))c=32;
   }
   assert(sheet.parse(old.data(),old.size(),34,s)&&!sheet.extras&&sheet.captionStyle);
   old[3]='5';old.erase(old.begin()+styleOffset-4,old.begin()+styleOffset);
   assert(!sheet.parse(old.data(),old.size(),34,s));
   for(u32 j=1;j<=old[offset-4];j++)if(old[offset-4+j]==10)old[offset-4+j]=32;
   assert(sheet.parse(old.data(),old.size(),34,s)&&!sheet.captionStyle);
   bytes[offset]=65;assert(!sheet.parse(bytes.data(),bytes.size(),34,s));
   bytes[offset]=1;bytes[offset+1]=9;assert(!sheet.parse(bytes.data(),bytes.size(),34,s));
   puts("MFQ7 Go caption, rich runs and MFQ5/6 compatibility, live clock, Unicode glyph and invalid records passed");
  }
  for(u32 page:{1u,5u}){
   std::ifstream file(std::string(root)+(page==1?"/01.mfq":"/05.mfq"),std::ios::binary);
   std::vector<u8> data{std::istreambuf_iterator<char>(file),{}};
   assert(sheet.parse(data.data(),data.size(),page,s));
   if(page==1){
    assert(sheet.count==2&&rd(sheet.records+36)==1500&&rd(sheet.records+84)==3000);
    assert(!sheet.icon(0xbaa250+41*4));
    assert(sheet.links&&sheet.links[4]==1&&sheet.links[5]==6);
    BindingFrame values{};values.value[6]=50;SpritePose poses[16]{};
    assert(!sheet.resolve(0,v,1,false,0,values,poses));
    assert(!sheet.resolve(1,v,1,false,0,values,poses));
    for(u32 t:{1u,526u}){
     assert(sheet.resolve(0,v,0,false,t,values,poses));
     assert(sheet.resolve(1,v,0,false,t,values,poses));
     assert(poses[1].fraction==.5f&&poses[1].alpha<=poses[0].alpha);
    }
    assert(poses[1].dst.x>200);
    for(u32 mode=4;mode<=7;mode++){
     auto pose=poses[1];pose.fill=mode;View box{10,20,80,40};pose.crop(box);
     assert(box.x==(mode==6?50:10)&&box.y==(mode==5?40:20));
     assert(box.w==(mode%2?80:40)&&box.h==(mode%2?20:40));
    }
    auto offset=sheet.links-data.data();
    auto saved=data[offset+6];
    data[offset+5]=0x26;data[offset+6]=8;
    assert(!sheet.parse(data.data(),data.size(),page,s));
    data[3]='4';assert(sheet.parse(data.data(),data.size(),page,s));
    assert(sheet.resolve(0,v,0,false,0,values,poses)&&sheet.resolve(1,v,0,false,0,values,poses));
    assert(poses[1].fraction==1);
    data[offset+5]=0xd6;assert(!sheet.parse(data.data(),data.size(),page,s));
    data[3]='3';data[offset+5]=6;data[offset+6]=saved;
    for(int f=0;f<4;f++){
     auto old=data[offset+f];data[offset+f]=127;
     assert(!sheet.parse(data.data(),data.size(),page,s));data[offset+f]=old;
    }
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
