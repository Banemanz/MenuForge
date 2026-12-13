#include <initializer_list>
#include <cassert>
#include <cstdio>
#include "core.hpp"
#include "live.hpp"
static void put(u8* b,u32 off,u32 v){for(unsigned i=0;i<4;++i)b[off+i]=u8(v>>(i*8));}
int main(){
 u8 b[128]{};put(b,0,0x31545348);put(b,4,5);put(b,8,0xffffffff);put(b,20,100);put(b,24,0xffffff);put(b,28,1);put(b,40,10000);put(b,44,10000);put(b,56,100);put(b,84,100);put(b,88,0xffffff);put(b,96,0xffffffff);put(b,100,0xffffffff);put(b,112,0xffffff);
 LiveStyle s;const u32 native=0xc8aa896f;
 for(u32 len:{64u,80u,96u,112u,128u}){assert(readStyle(b,len,5,s));assert(s.terrainTint==0xffffff&&mapWaterRGBA(native,s)==native&&mapUnrevealedRGBA(native,s)==native);}
 unsigned tested=0;
 for(u32 f=0;f<8;++f)for(u32 a=0;a<256;++a){
  put(b,116,(f&1)?0x123456:0);put(b,120,(f&2)?0xabcdef:0);put(b,124,(f<<8)|((f&4)?a:0));assert(readStyle(b,128,5,s));
  assert(mapWaterRGBA(native,s)==((f&1)?0xc8563412:native));
  u32 expected=(f&2)?0xefcdab:0xaa896f;expected|=((f&4)?a:0xc8)<<24;assert(mapUnrevealedRGBA(native,s)==expected);++tested;
 }
 put(b,124,0x800);assert(!readStyle(b,128,5,s));put(b,124,1);put(b,116,0);put(b,120,0);assert(!readStyle(b,128,5,s));put(b,124,0);put(b,112,0x1000000);assert(!readStyle(b,128,5,s));put(b,112,0x123456);assert(readStyle(b,128,5,s));assert(tintRGBA(0xffffffff,s.terrainTint)==0xff563412);assert(!readStyle(b,127,5,s));assert(!readStyle(b,128,41,s));
 std::printf("PASS: %u terrain flag/opacity combinations, legacy lengths, RGB order and malformed records\n",tested);
}
