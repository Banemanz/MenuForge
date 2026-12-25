#include "core.hpp"
#include <cassert>
#include <cstdio>
using DWORD=u32;using HRESULT=int;using HWND=void*;
#define WIN
inline bool failed(HRESULT h){return h<0;}
inline HWND GetForegroundWindow(){return nullptr;}
#include "d3d.hpp"
namespace {
void* dv[119]{},*sv[6]{};Com dev{dv},state{sv};Com gpu{nullptr};int captures=0,applies=0,draws=0,markers=0,failMarker=0,failRestore=0,releases=0;u32 blend=0,factor=0,op=0,arg2=0;bool testFade=false;u32 expectedFade=255;
HRESULT create(Com*,u32 type,Com** out){assert(type==1);*out=&state;return 0;}
HRESULT capture(Com*){++captures;return 0;}
HRESULT apply(Com*){++applies;return failRestore?-3:0;}
HRESULT rel(Com*){++releases;return 0;}
HRESULT shader(Com*,void*){return 0;}
HRESULT fvf(Com*,u32){return 0;}
bool scissor=true;
HRESULT rs(Com*,u32 k,u32 v){if(k==174)scissor=v!=0;if(k==27)blend=v;if(k==60)factor=v;return 0;}
HRESULT tss(Com*,u32 stage,u32 k,u32 v){if(stage==0&&k==1)op=v;if(stage==0&&k==3)arg2=v;return 0;}
HRESULT tex(Com*,u32,Com*){return 0;}
HRESULT prim(Com*,u32 type,u32 n,void* verts,u32 stride){
 ++draws;assert(verts);
 if(type==4&&n==2){assert(stride==sizeof(MapMarkerVertex)&&op==2&&!blend);return failMarker?-2:0;}
 if(type==4){++markers;assert(n==MapMarkerBatch::Capacity/3&&stride==sizeof(MapMarkerVertex));auto* v=(const MapMarkerVertex*)verts;assert(v[0].color==0xff080b10&&v[n*3-1].color==0xff22aabb);return failMarker?-2:0;}
 assert(type==5&&n==2&&stride==24);if(testFade){assert(!blend);if(expectedFade<255){assert(op==4&&arg2==3&&factor==(0xff000000u|expectedFade*0x010101u));}else assert(op==2);}return 0;
}
template<class T>void bind(void** t,int i,T f){t[i]=reinterpret_cast<void*>(f);}
}
int main(){
 bind(dv,59,create);bind(sv,4,capture);bind(sv,5,apply);bind(sv,2,rel);bind(dv,92,shader);bind(dv,107,shader);bind(dv,89,fvf);bind(dv,57,rs);bind(dv,65,tex);bind(dv,67,tss);bind(dv,69,+[](Com*,u32,u32,u32)->HRESULT{return 0;});bind(dv,83,prim);
 MapDot p{100,100,5,0xff22aabb,true};MapDotList dots;for(u32 i=0;i<175;i++)assert(dots.add(p));Surface s{};s.page=41;s.w=1280;s.h=720;
 auto render=[&](DrawStatus& status,u32 alpha){return draw(&dev,&gpu,{0,0,1280,720},s,-1,-1,-1,&status,0xffffffff,alpha,nullptr,nullptr,0,0,nullptr,0,0,0,1,nullptr,{},p,p,&dots);};
 DrawStatus a{};assert(render(a,255)&&draws==2&&markers==1&&captures==1&&applies==1&&releases==1);
 failMarker=1;DrawStatus b{};assert(!render(b,255)&&b.hr==-2&&!b.restoreFailed&&applies==2&&releases==2);
 failMarker=0;failRestore=1;DrawStatus c{};assert(!render(c,255)&&c.restoreFailed&&c.hr==-3&&applies==3&&releases==3);
 failRestore=0;DrawStatus d{};assert(render(d,127)&&draws==7&&markers==3&&applies==4&&releases==4);
 testFade=true;for(u32 a=0;a<=255;a++){expectedFade=a;DrawStatus st{};assert(draw(&dev,&gpu,{0,0,640,360},s,-1,-1,-1,&st,0xffffffff,a));}std::puts("PASS: all 256 fade levels opaque (no native backbuffer blending)");
 static GuideMesh mesh{};
 bool lost=false;int before=draws,restored=applies,freed=releases;
 assert(drawRadarRoad(&dev,mesh,lost)&&!lost&&draws==before);
 mesh.strip(0,0,30,0,0,2,0xffabba11);
 scissor=true;assert(drawRadarRoad(&dev,mesh,lost)&&!lost&&!scissor);
 failMarker=1;assert(!drawRadarRoad(&dev,mesh,lost)&&!lost);
 failMarker=0;failRestore=1;assert(!drawRadarRoad(&dev,mesh,lost)&&lost);
 assert(draws==before+3&&applies==restored+3&&releases==freed+3);
 puts("PASS driving overlay empty, draw, failure, restore and release");
 std::puts("PASS: one batched marker draw for 177 markers, fade suppression, draw failure, state restoration and release");
}
