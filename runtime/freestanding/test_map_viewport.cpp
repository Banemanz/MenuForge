#include "core.hpp"
#include "widget_layout.hpp"
#include "map_overview.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>
int main(){
 MapEffects e{};e.flags=10;e.waterAlpha=0;e.tolerance=8;View canvas{0,0,1920,1080};unsigned cases=0;
 for(u32 z:{50u,100u,180u,400u})for(u32 x:{0u,25u,50u,100u})for(u32 y:{0u,50u,100u})for(int w=100;w<=1900;w+=100)for(int h=100;h<=1000;h+=100){
  e.zoom=z;e.panX=x;e.panY=y;View box{10,20,float(w),float(h)},uv=previewUV(box,canvas,e);assert(uv.x>=0&&uv.y>=0&&uv.x+uv.w<=1.00001f&&uv.y+uv.h<=1.00001f);assert(std::fabs(box.w/uv.w-box.h/uv.h)<.002f);
  auto wider=previewUV({10,20,float(w+10),float(h)},canvas,e);assert(wider.w+1e-6f>=uv.w);
  float wx=(uv.x+uv.w*.5f-.5f)*5980,wy=(.5f-uv.y-uv.h*.5f)*5980;auto dot=mapPreviewDot(box,wx,wy,3,0x44aabb,uv);assert(dot.valid&&std::fabs(dot.x-box.x-box.w*.5f)<.002f&&std::fabs(dot.y-box.y-box.h*.5f)<.002f);if(uv.x>.001f)assert(!mapPreviewDot(box,-2990,wy,3,0xffffff,uv).valid);++cases;
 }
 e.flags=14;e.key=0x728cb0;e.replacement=0x112233;e.waterAlpha=0;e.tolerance=8;assert(keyMapPixel(0xff728cb0,e)==0x00112233);assert(keyMapPixel(0xff728cb1,e)==0x00112233);assert(keyMapPixel(0xff000000,e)==0xff000000);e.waterAlpha=25;assert(keyMapPixel(0xff728cb0,e)==0x40112233);
 for(u32 a:{0u,25u,100u})for(u32 t:{0u,8u,64u})for(int d=-70;d<=70;d++){e.waterAlpha=a;e.tolerance=t;u32 p=(u32(114+d)<<16)|0x8cb0;u32 got=keyMapPixel(p,e);float f=std::fmax(0.f,std::fmin(1.f,(std::abs(d)-float(t))/2));assert(std::fabs(float(got>>24)-255*(a*.01f+(1-a*.01f)*f))<=.51f);++cases;}
 // Pitched uncompressed native texture; preserve destination padding.
 e.flags=2;e.key=0x728cb0;e.tolerance=8;e.waterAlpha=0;u32 input[6]={0xff728cb0,0xff11ff22,0,0xff728cb1,0xff000000,0},output[8];for(auto& p:output)p=0xdeadbeef;assert(keyMapRows(input,12,21,output,16,2,2,e));assert(output[0]==0x00728cb0&&output[1]==0xff11ff22&&output[4]==0x00728cb1&&output[5]==0xff000000&&output[2]==0xdeadbeef&&output[6]==0xdeadbeef);assert(!keyMapRows(input,4,21,output,16,2,2,e));
 // DXT1 blue/white endpoints, four palette codes and padded partial block.
 u8 dxt[8]={0x1f,0x00,0xff,0xff,0xe4,0xe4,0xe4,0xe4};u32 block[16]{};e.key=0x0000ff;e.tolerance=0;assert(keyMapRows(dxt,8,0x31545844,block,16,4,4,e));assert(block[0]==0x000000ff&&block[1]==0xffffffff&&block[2]==0xff7f7fff&&block[3]==0xff000000);assert(!keyMapRows(dxt,7,0x31545844,block,16,4,4,e));
 u8 dxtAlpha[16]{};copybytes(dxtAlpha+8,dxt,8);for(u32 fmt:{0x33545844u,0x35545844u}){assert(keyMapRows(dxtAlpha,16,fmt,block,16,4,4,e));assert(block[0]==0x000000ff&&block[1]==0xffffffff&&block[2]==0xff5555ff&&block[3]==0xffaaaaff);}
 MapFadeMesh mesh{};e.left=15;e.right=10;e.top=20;e.bottom=0;View crop{.2f,.1f,.6f,.3f};mesh.build({0,0,1200,600},e,255,crop);assert(mesh.count&&mesh.vertices[0].u==crop.x&&mesh.vertices[0].v==crop.y);for(u32 i=0;i<mesh.count;i++){auto p=mesh.vertices[i];assert(p.u>=crop.x&&p.v>=crop.y&&p.u<=crop.x+crop.w+.000001f&&p.v<=crop.y+crop.h+.000001f);}
 u8 b[624]{};auto put=[&](u32 at,u32 n){copybytes(b+at,&n,4);};copybytes(b,"HWR6",4);put(4,41);put(8,19);put(496,2000);put(500,2000);put(504,6000);put(508,6000);put(512,0xffffffff);put(524,7);put(528,10);put(532,0x728cb0);put(536,8);put(592,180);put(596,50);put(600,50);WidgetLayout wl{};assert(readWidgetLayout(b,624,41,wl)&&wl.effects.viewport()&&wl.effects.zoom==180);put(528,11);assert(!readWidgetLayout(b,624,41,wl));put(528,10);put(592,401);assert(!readWidgetLayout(b,624,41,wl));put(592,180);put(604,1);assert(!readWidgetLayout(b,624,41,wl));
 std::printf("PASS: %u viewport/projection and water alpha comparisons, native pitched/DXT1 texture keys and HWR6 validation\n",cases);
}
