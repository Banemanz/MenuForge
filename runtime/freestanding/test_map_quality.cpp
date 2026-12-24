#include "core.hpp"
#include "map_quality.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
int main(){
 const u32 w=64,h=48,n=w*h,water=0xff728cb0,land=0xff417831,shift=0xff95afd3,road=0xff202020;
 std::vector<u32> src(n,land),dst(n),queue(n),up(n*4);std::vector<u8> mask(n);
 MapEffects e{};e.flags=2;e.tolerance=8;e.waterAlpha=0;
 // Narrow 1px channel and larger color drift region connected to a true seed.
 for(u32 y=4;y<24;y++)for(u32 x=4;x<20;x++)src[y*w+x]=water;
 for(u32 x=20;x<50;x++)src[14*w+x]=shift;
 for(u32 y=10;y<19;y++)for(u32 x=50;x<58;x++)src[y*w+x]=shift;
 src[35*w+40]=shift; // isolated similar inland blue is not connected
 for(u32 y=24;y<30;y++)src[y*w+12]=road;
 // A mixed shoreline (50% water / 50% green land) beside true water and land.
 src[24*w+8]=0xff5a8270;
 assert(mapQualityMask(src.data(),dst.data(),mask.data(),queue.data(),w,h,e));
 unsigned residual=0;for(u32 x=20;x<50;x++)residual+=(dst[14*w+x]>>24)!=0;assert(!residual);
 for(u32 y=10;y<19;y++)for(u32 x=50;x<58;x++)assert(!(dst[y*w+x]>>24));
 assert(dst[35*w+40]==shift);assert(dst[25*w+12]==road);assert(dst[24*w+8]>>24>=110&&dst[24*w+8]>>24<=145);assert((dst[24*w+8]&0xffffff)==(land&0xffffff));
 mapScale2(dst.data(),up.data(),w,h);mapBleed(up.data(),w*2,h*2);
 assert(up[(35*2)*(w*2)+40*2]==shift);assert(up[(25*2)*(w*2)+12*2]==road);
 // Fully transparent RGB gets neighboring foreground, alpha unchanged.
 u32 bleed[]={0x00728cb0,0xff417831};mapBleed(bleed,2,1);assert(bleed[0]==0x00417831);
 assert(mapMixAlpha(0x00728cb0,land,1,1)==0x80417831);
 // Flat fills, alpha values and bounds survive arbitrary small source sizes.
 unsigned cases=0;for(u32 a=0;a<=255;a+=17)for(u32 ww=1;ww<=16;ww++)for(u32 hh=1;hh<=16;hh++){
  std::vector<u32> in(ww*hh,(a<<24)|0x123456),out(ww*hh*4);mapScale2(in.data(),out.data(),ww,hh);for(u32 p:out)assert(p==in[0]);mapScale2HQ(in.data(),out.data(),ww,hh);for(u32 p:out)assert(p==in[0]);++cases;
 }
 // A desaturated water run with an interrupted strong-key channel.
 std::fill(src.begin(),src.end(),land);for(u32 x=4;x<50;x++)src[20*w+x]=0xff7b899d;
 src[20*w+4]=water;src[20*w+5]=water;src[20*w+8]=land;src[35*w+40]=0xff7b899d;
 assert(mapQualityMask(src.data(),dst.data(),mask.data(),queue.data(),w,h,e));
 for(u32 x=4;x<50;x++)if(x!=8)assert((dst[20*w+x]>>24)==0);
 assert(dst[20*w+8]==land&&dst[35*w+40]==0xff7b899d);
 // Modded map: a teal source key; do not impose stock blue geometry.
 e.key=0x467e79;std::fill(src.begin(),src.end(),land);
 for(u32 y=5;y<20;y++)for(u32 x=3;x<25;x++)src[y*w+x]=0xff467e79;
 src[10*w+10]=0xff578f8a;assert(mapQualityMask(src.data(),dst.data(),mask.data(),queue.data(),w,h,e));assert((dst[10*w+10]>>24)==0&&dst[30*w+30]==land);
 e.waterAlpha=100;assert(mapQualityMask(src.data(),dst.data(),mask.data(),queue.data(),w,h,e));assert(dst==src);
 // RGB remains foreground-colored when interpolating transparent blue with
 // opaque green; alpha is bounded and no ringing creates new RGB extrema.
 u32 pair[]={0x00728cb0,land},hq[8];mapScale2HQ(pair,hq,2,1);
 for(u32 p:hq)if(p>>24)assert(keyDistance(p,land)<=2);
 assert(hq[0]>>24==0&&hq[3]>>24==255&&hq[1]>>24>0&&hq[1]>>24<255);
 u32 deblock[]={0xff506c48,0xff536e4b,0xff506c48,road,0xff506c48},smooth[5];mapDeblock(deblock,smooth,5,1);assert(smooth[1]!=deblock[1]&&smooth[3]==road);
 u8 blob[32]{};copybytes(blob,"HMP1",4);blob[4]=blob[8]=2;Surface art{};assert(readMapArt(blob,32,art)&&art.w==2&&art.pixels==blob+16);assert(!readMapArt(blob,31,art));blob[12]=1;assert(!readMapArt(blob,32,art));blob[12]=0;blob[8]=3;assert(!readMapArt(blob,32,art));
 std::printf("PASS: %u legacy/HQ scale/alpha fixtures; connected and desaturated channels, modded key, isolated blue/roads, alpha bounds, deblock and HMP1 validation\n",cases);
}
