#include "core.hpp"
#include "widget_layout.hpp"
#include "live.hpp"
#include <cassert>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
// Independent interpreter executes the actual serialized PS2 instruction stream.
using Vec=std::array<float,4>;
static float sat(float x){return std::max(0.f,std::min(1.f,x));}
static Vec run(MapEffects e,Vec tex,float u,float v,u32 brightness){
 float c[20];e.constants(c,brightness);Vec r[12]{},o{},t{u,v,0,1};
 auto type=[](u32 x){return ((x>>28)&7)|((x>>8)&24);};
 auto src=[&](u32 x){Vec a{},b{};u32 n=x&2047;switch(type(x)){case 0:assert(n<12);a=r[n];break;case 2:assert(n<5);for(int i=0;i<4;i++)a[i]=c[n*4+i];break;case 3:assert(n==0);a=t;break;default:assert(false);}for(int i=0;i<4;i++)b[i]=a[(x>>(16+2*i))&3];return b;};
 auto &code=MapPS::code;assert(code[0]==0xffff0200);u32 i=1,n=sizeof(code)/4;
 while(i<n){u32 op=code[i]&0xffff,count=(code[i]>>24)&15;if(op==0xffff){assert(i+1==n);return o;}assert(count&&i+count<n);if(op==31){assert(count==2);i+=count+1;continue;}u32 dst=code[i+1];int constant=-1;for(u32 k=2;k<=count;k++)if(type(code[i+k])==2){int reg=code[i+k]&2047;assert(constant<0||constant==reg);constant=reg;}Vec z{};if(op==66){assert(count==3);z=tex;}else {Vec a=src(code[i+2]),b{},c0{};if(count>2)b=src(code[i+3]);if(count>3)c0=src(code[i+4]);for(int j=0;j<4;j++){switch(op){case 1:z[j]=a[j];break;case 3:z[j]=a[j]-b[j];break;case 4:z[j]=a[j]*b[j]+c0[j];break;case 5:z[j]=a[j]*b[j];break;case 11:z[j]=std::max(a[j],b[j]);break;case 18:z[j]=a[j]*b[j]+(1-a[j])*c0[j];break;case 35:z[j]=std::abs(a[j]);break;default:assert(false);}}}assert(type(dst)==0||type(dst)==8);auto& out=type(dst)==8?o:r[dst&2047];for(int j=0;j<4;j++)if(dst&(1u<<(16+j)))out[j]=(dst&0x100000)?sat(z[j]):z[j];i+=count+1;}
 assert(false);return {};
}
int main(){
 u32 cases=0;for(u32 flags=0;flags<8;flags++)for(u32 a:{0u,25u,100u})for(u32 tolerance:{0u,8u,64u})for(int delta=-70;delta<=70;delta+=2)for(float u:{0.f,.01f,.1f,.5f,.9f,.99f,1.f})for(float v:{0.f,.05f,.5f,.95f,1.f}){
  MapEffects e{flags,0x728cb0,tolerance,a,15,20,0,10,0x112233};Vec tex{(114+delta)/255.f,140/255.f,176/255.f,1};auto p=run(e,tex,u,v,127);float q=sat((std::abs(delta)-float(tolerance))/2),alpha=(flags&2)?a/100.f:1.f;float mask=sat(u/.15f)*sat((1-u)/.2f)*sat((1-v)/.1f);assert(std::abs(p[3]-(alpha+(1-alpha)*q)*mask)<.0001f);for(int j=0;j<3;j++){float repl=float((e.replacement>>(16-8*j))&255)/255;float expected=(flags&4)?(tex[j]*q+repl*(1-q)):tex[j];assert(std::abs(p[j]-expected*127/255)<.0001f);}++cases;
 }
 u8 b[592]{};auto put=[&](u32 o,u32 v){copybytes(b+o,&v,4);};copybytes(b,"HWR5",4);put(4,34);put(8,18);put(496,6500);put(500,1800);put(504,3000);put(508,6000);put(512,0xffffffff);put(524,7);put(528,7);put(532,0x728cb0);put(536,8);put(540,40);put(544,15);put(560,0x123456);WidgetLayout w{};assert(readWidgetLayout(b,592,34,w)&&w.effects.replacement==0x123456&&w.effects.stretch());put(564,1);assert(!readWidgetLayout(b,592,34,w));put(564,0);put(560,0x1000000);assert(!readWidgetLayout(b,592,34,w));put(560,0x123456);put(528,3);assert(!readWidgetLayout(b,592,34,w));copybytes(b,"HWR4",4);put(8,17);assert(readWidgetLayout(b,560,34,w));put(528,7);assert(!readWidgetLayout(b,560,34,w));
 LiveStyle s{};s.x=1000;s.y=1500;s.w=7000;s.h=5000;View v{0,0,1920,1080};auto r=mapView(v,s,true);assert(r.x==192&&r.y==162&&r.w==1344&&r.h==540);auto fitted=mapView(v,s);assert(fitted.w<r.w&&fitted.h==r.h);
 std::printf("PASS: %u shader bytecode color/alpha/fade cases, HWR4/5 validation and stretch geometry\n",cases);
}
