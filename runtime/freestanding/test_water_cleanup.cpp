#include "core.hpp"
#include "map_effects.hpp"
#include <cassert>
#include <cstdio>
int main(){
 MapEffects e{};e.flags=2;e.key=0x728cb0;e.tolerance=8;e.waterAlpha=0;
 constexpr int W=64,H=48;u32 src[W*H],dst[W*H];unsigned checks=0;
 // Deterministic field of compressed-texture-like water color drift,
 // protected brown/green/gray land and roads, and isolated inland blue.
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int shift=(x*13+y*7)%35-17;u32 c=(u32(114+shift)<<16)|(u32(140+shift)<<8)|u32(176+shift);
  if(x>=32)c=0x788c38;if(x==25)c=0x252525;if(x==40&&y==20)c=0x849ec2;
  src[y*W+x]=c;
 }
 assert(keyMapRows(src,W*4,21,dst,W*4,W,H,e));
 int residual=0,strict=0;
 for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
  if(x<24){strict+=keyMapPixel(src[y*W+x],e)>>24!=0;residual+=dst[y*W+x]>>24!=0;}
  if(x>=32||x==25)assert((dst[y*W+x]>>24)==255);++checks;
 }
 assert(strict>500&&residual==0);
 e.tolerance=0;assert(keyMapRows(src,W*4,21,dst,W*4,W,H,e));for(int i=0;i<W*H;i++){assert(dst[i]==keyMapPixel(src[i],e));++checks;}
 e.tolerance=8;e.flags=6;e.waterAlpha=25;e.replacement=0x25394a;
 assert(keyMapRows(src,W*4,21,dst,W*4,W,H,e));for(int y=1;y<H-1;y++)for(int x=1;x<24;x++){assert(dst[y*W+x]==0x4025394a);++checks;}
 // 1x1 and border pixels, no out-of-bounds reads.
 for(int w=1;w<=8;w++)for(int h=1;h<=8;h++){assert(keyMapRows(src,W*4,21,dst,W*4,w,h,e));++checks;}
 std::printf("PASS: %u cleanup checks; strict residual %d -> %d, preserved roads/land/inland blue, opacity/recolor and small textures\n",checks,strict,residual);
}
