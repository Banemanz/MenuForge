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
  std::vector<u32> in(ww*hh,(a<<24)|0x123456),out(ww*hh*4);mapScale2(in.data(),out.data(),ww,hh);for(u32 p:out)assert(p==in[0]);++cases;
 }
 u8 blob[32]{};copybytes(blob,"HMP1",4);blob[4]=blob[8]=2;Surface art{};assert(readMapArt(blob,32,art)&&art.w==2&&art.pixels==blob+16);assert(!readMapArt(blob,31,art));blob[12]=1;assert(!readMapArt(blob,32,art));blob[12]=0;blob[8]=3;assert(!readMapArt(blob,32,art));
 std::printf("PASS: %u scale/alpha fixtures; connected 102 water pixels, isolated blue/roads, mixed shoreline, RGB bleed and HMP1 validation\n",cases);
}
