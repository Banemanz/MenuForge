// Offline fixture runner: user supplies decoded BGRA8 map data, no game assets.
#include "../runtime/freestanding/core.hpp"
#include "../runtime/freestanding/map_quality.hpp"
#include <cstdio>
#include <cstdlib>
#include <vector>
int main(int argc,char** argv){
 if(argc!=8){std::fprintf(stderr,"usage: probe input.bgra output.bgra width height keyhex tolerance mode(0=HQ,1=legacy scale,2=opaque HQ)\n");return 2;}
 unsigned w=std::strtoul(argv[3],nullptr,10),h=std::strtoul(argv[4],nullptr,10),mode=std::strtoul(argv[7],nullptr,10);
 if(!w||!h||w>2048||h>2048||mode>2)return 2;
 MapEffects e{};e.flags=mode==2?0:2;e.key=std::strtoul(argv[5],nullptr,16);e.tolerance=std::strtoul(argv[6],nullptr,10);e.waterAlpha=0;if(!e.valid())return 2;
 unsigned n=w*h;std::vector<u32> src(n),matte(n),queue(n),filtered(n),up(n*4);std::vector<u8> mask(n);
 FILE* f=std::fopen(argv[1],"rb");if(!f)return 1;bool ok=std::fread(src.data(),4,n,f)==n&&std::fgetc(f)==EOF;std::fclose(f);if(!ok)return 1;
 if(!mapQualityMask(src.data(),matte.data(),mask.data(),queue.data(),w,h,e))return 1;
 if(mode==1)mapScale2(matte.data(),up.data(),w,h);else{mapDeblock(matte.data(),filtered.data(),w,h);mapScale2HQ(filtered.data(),up.data(),w,h);}
 mapBleed(up.data(),w*2,h*2);f=std::fopen(argv[2],"wb");if(!f)return 1;ok=std::fwrite(matte.data(),4,n,f)==n&&std::fwrite(up.data(),4,n*4,f)==n*4;std::fclose(f);return ok?0:1;
}
