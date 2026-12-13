#include "core.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>
using DWORD=u32;using HRESULT=int;using HWND=void*;
#define WIN
inline bool failed(HRESULT h){return h<0;}
inline HWND GetForegroundWindow(){return nullptr;}
#include "d3d.hpp"
namespace {
void* dv[119]{},*sv[6]{},*pv[6]{};Com devices[4]{{dv},{dv},{dv},{dv}},state{sv},shader{pv},tex{nullptr};
int created=0,applied=0,captured=0,draws=0,meshDraws=0,shaderDraws=0,createFail=0,bindFail=0,constantFail=0;u32 blend=0,fvfValue=0,colorOp=0,colorArg1=0,colorArg2=0,alphaOp=0,alphaArg1=0,srcBlend=0,dstBlend=0,shade=0;bool shaderBound=false,expectKeyed=false;u32 alphaArg2=0;
HRESULT rel(Com*){return 0;}
HRESULT stateCreate(Com*,u32 t,Com** out){assert(t==1);*out=&state;return 0;}
HRESULT capture(Com*){++captured;return 0;}
HRESULT apply(Com*){++applied;return 0;}
HRESULT vs(Com*,void*){return 0;}
HRESULT ps(Com*,void* p){if(p&&bindFail)return -8;shaderBound=p!=nullptr;return 0;}
HRESULT createPS(Com*,const u32* code,Com** out){++created;assert(code[0]==0xffff0200);*out=createFail?nullptr:&shader;return createFail?-7:0;}
HRESULT constants(Com*,u32 first,float* data,u32 count){assert(first==0&&data&&count==5);return constantFail?-9:0;}
HRESULT fvf(Com*,u32 f){fvfValue=f;return 0;}
HRESULT rs(Com*,u32 k,u32 v){if(k==27)blend=v;if(k==19)srcBlend=v;if(k==20)dstBlend=v;if(k==9)shade=v;return 0;}
HRESULT tss(Com*,u32 stage,u32 k,u32 v){if(stage==0){if(k==1)colorOp=v;if(k==2)colorArg1=v;if(k==3)colorArg2=v;if(k==4)alphaOp=v;if(k==5)alphaArg1=v;if(k==6)alphaArg2=v;}return 0;}
HRESULT sampler(Com*,u32,u32,u32){return 0;}
HRESULT texture(Com*,u32,Com*){return 0;}
HRESULT prim(Com*,u32 type,u32 n,void* ptr,u32 stride){++draws;
 if(type==4&&stride==sizeof(MapFadeVertex)){++meshDraws;assert(!shaderBound&&blend==1&&srcBlend==5&&dstBlend==6&&fvfValue==0x144&&shade==2);assert(colorOp==4&&colorArg1==2&&colorArg2==0&&alphaOp==(expectKeyed?4u:2u)&&alphaArg1==0&&(!expectKeyed||alphaArg2==2));assert(n&&n*3<=MapFadeMesh::Capacity);auto* p=(MapFadeVertex*)ptr;assert(p[0].u==(expectKeyed?.2f:0.f)&&p[0].v==(expectKeyed?.1f:0.f)&&(p[0].color>>24)==0);bool opaque=false;for(u32 i=0;i<n*3;i++){assert(p[i].u>=0&&p[i].u<=1&&p[i].v>=0&&p[i].v<=1);opaque|=(p[i].color>>24)==255;}assert(opaque);}
 else {assert(type==5&&n==2&&stride==24);if(shaderBound){++shaderDraws;assert(blend==1&&srcBlend==5&&dstBlend==6);}else assert(!blend);}
 return 0;}
template<class T>void bind(void** t,int i,T f){t[i]=reinterpret_cast<void*>(f);}
}
int main(){
 bind(dv,59,stateCreate);bind(sv,2,rel);bind(sv,4,capture);bind(sv,5,apply);bind(pv,2,rel);bind(dv,92,vs);bind(dv,106,createPS);bind(dv,107,ps);bind(dv,109,constants);bind(dv,89,fvf);bind(dv,57,rs);bind(dv,67,tss);bind(dv,69,sampler);bind(dv,65,texture);bind(dv,83,prim);
 Surface s{};s.w=1280;s.h=720;View v{14,22,800,140};MapEffects e{};e.left=15;e.right=20;e.top=10;e.bottom=25;
 auto render=[&](int i,DrawStatus& st){return draw(&devices[i],&tex,v,s,-1,-1,-1,&st,0xffffffff,255,nullptr,nullptr,0,0,nullptr,0,0,0,1,nullptr,{}, {},{},nullptr,&e);};
 DrawStatus a{};assert(render(0,a)&&created==0&&meshDraws==1&&!a.effectsUnavailable);
 e.flags=2;createFail=1;DrawStatus b{};assert(render(1,b)&&created==1&&meshDraws==2&&b.effectsUnavailable&&b.effectsHR==-7);createFail=0;
 bindFail=1;DrawStatus c{};assert(render(2,c)&&created==2&&meshDraws==3&&c.effectsUnavailable&&c.effectsHR==-8);bindFail=0;
 constantFail=1;DrawStatus d{};assert(render(3,d)&&created==3&&meshDraws==4&&d.effectsUnavailable&&d.effectsHR==-9);constantFail=0;
 DrawStatus f{};assert(render(3,f)&&created==3&&shaderDraws==1&&!f.effectsUnavailable);assert(draws==5&&applied==5&&captured==5&&!blend&&!shaderBound);
 expectKeyed=true;DrawStatus keyed{};assert(draw(&devices[3],&tex,v,s,-1,-1,-1,&keyed,0xffffffff,255,nullptr,nullptr,0,0,nullptr,0,0,0,1,nullptr,{}, {},{},nullptr,&e,{.2f,.1f,.6f,.3f},true));assert(meshDraws==5&&created==3&&!keyed.effectsUnavailable&&applied==6);expectKeyed=false;
 static MapFadeMesh mesh{};u32 samples=0;float worst=0;
 for(u32 l:{0u,1u,15u,50u})for(u32 r:{0u,1u,15u,50u})for(u32 t:{0u,1u,15u,50u})for(u32 b:{0u,1u,15u,50u}){
  e.left=l;e.right=r;e.top=t;e.bottom=b;mesh.build(v,e,123);assert(mesh.count>0&&mesh.count<=mesh.Capacity&&mesh.count%6==0);
  for(u32 i=0;i<mesh.count;i+=3){auto* p=mesh.vertices+i;for(float x:{.1f,.25f,.5f,.75f})for(float y:{.1f,.25f,.5f,.75f}){if(x+y>1)continue;float z=1-x-y;float u=p[0].u*x+p[1].u*y+p[2].u*z,vv=p[0].v*x+p[1].v*y+p[2].v*z;float alpha=((p[0].color>>24)*x+(p[1].color>>24)*y+(p[2].color>>24)*z)/255.f;float expected=MapFadeMesh::ramp(u,l,r)*MapFadeMesh::ramp(vv,t,b);float error=std::fabs(alpha-expected);if(error>worst)worst=error;assert(error<.006f);assert((p[0].color&0xffffff)==0x7b7b7b);++samples;}}
 }
 std::printf("PASS: fixed-function keyed alpha + cropped UV and fade draw, shader create/bind/constant failure fallback, state restoration; %u mesh samples, max alpha error %.6f\n",samples,worst);
}
