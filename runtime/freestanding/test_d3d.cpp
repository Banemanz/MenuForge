#include "core.hpp"
#include "scene.hpp"
#include <cassert>
#include <vector>
#include <iostream>
using DWORD=u32;using HRESULT=int;using HWND=void*;
#define WIN
inline bool failed(HRESULT h){return h<0;}
inline HWND GetForegroundWindow(){return nullptr;}
#include "d3d.hpp"
#include "map_capture.hpp"
#include "special.hpp"
#include "rows.hpp"
#include "text_atlas.hpp"
#include "text_draw.hpp"
namespace {
void *dv[119]{}, *tv[22]{}, *sv[6]{};Com dev{dv},gpu{tv},staging{tv},state{sv};
int created,released,applied,captured,draws,failDraw,failCapture,failCreate,failApply,failVP,failParams,managedAllowed,locks,updates,dirty,failDirty;u32 flags=0x10;std::vector<u8> dst,src;
HRESULT rel(Com*){released++;return 0;}
HRESULT create(Com*,u32 w,u32 h,u32 levels,u32 usage,u32 fmt,u32 pool,Com** out,void* shared){assert((w==2||w==2048)&&h==w&&levels==1&&!usage&&fmt==21&&!shared);created++;if(pool==1&&!managedAllowed){*out=nullptr;return -1;}*out=pool==2?&staging:&gpu;return 0;}
HRESULT lock(Com* c,u32 level,Lock* l,void* rect,u32 flags){assert((c==&staging||c==&gpu)&&!level&&!rect&&!flags);locks++;l->pitch=12;l->pixels=src.data();return 0;}
HRESULT unlock(Com*,u32){return 0;}
int partialCalls=0,fullCalls=0;
bool rejectCrop=false;
HRESULT markDirty(Com* c,void* r){
 assert(c==&staging);
 if(r){
  auto& a=*(DirtyRect*)r;
  assert(a.left==510&&a.top==510&&a.right==1539&&a.bottom==1539);
  ++partialCalls;if(rejectCrop)return -16;
 }else ++fullCalls;
 if(failDirty)return -16;dirty=1;return 0;}
HRESULT update(Com*,Com* a,Com* b){assert(a==&staging&&b==&gpu&&dirty);dirty=0;updates++;for(u32 y=0;y<2;y++)copybytes(dst.data()+y*8,src.data()+y*12,8);return 0;}
HRESULT stateCreate(Com*,u32 type,Com** s){assert(type==1);if(failCreate)return -11;*s=&state;return 0;}
HRESULT capture(Com*){captured++;return failCapture?-12:0;}HRESULT apply(Com*){applied++;return failApply?-13:0;}
HRESULT creation(Com*,Creation* c){if(failParams)return -14;c->flags=flags;return 0;}
HRESULT viewport(Com*,VP* v){if(failVP)return -15;v->Width=100;v->Height=100;return 0;}
HRESULT shader(Com*,void*){return 0;}HRESULT fvf(Com*,u32){return 0;}HRESULT rs(Com*,u32,u32){return 0;}HRESULT tss(Com*,u32,u32,u32){return 0;}
HRESULT texture(Com*,u32,Com*){return 0;}
HRESULT prim(Com*,u32 type,u32 count,void* p,u32 stride){assert(p);assert((type==5&&count==2&&(stride==24||stride==20))||(type==2&&count==1&&stride==20)||(type==4&&(count==2||count==32||count==512)&&stride==28));draws++;return failDraw?-1:0;}
Com oldTarget{tv},oldDepth{tv},mapTarget{tv};Com* currentTarget=&oldTarget,*currentDepth=&oldDepth;VP currentVP{0,0,100,100,0,1};int mapFailCreate=0,mapFailRestore=0,nativeCalls=0;
HRESULT mapCreate(Com*,u32 w,u32 h,u32 levels,u32 usage,u32 fmt,u32 pool,Com** out,void*){assert(w==100&&h==100&&levels==1&&usage==1&&fmt==21&&pool==0);if(mapFailCreate){*out=nullptr;return -21;}*out=&gpu;return 0;}
HRESULT getRT(Com*,u32 i,Com** p){*p=i?nullptr:currentTarget;return i?-1:0;}
HRESULT getDS(Com*,Com** p){*p=currentDepth;return 0;}
HRESULT getSurface(Com*,u32 i,Com** p){assert(i==0);*p=&mapTarget;return 0;}
HRESULT setRT(Com*,u32 i,Com* p){assert(i==0);if(mapFailRestore&&p==&oldTarget)return -22;currentTarget=p;return 0;}
HRESULT setDS(Com*,Com* p){currentDepth=p;return 0;}
HRESULT setVP(Com*,VP* p){currentVP=*p;return 0;}
HRESULT clearRT(Com*,u32 n,void*,u32 flags,u32,float,u32){assert(n==0&&flags==1&&currentTarget==&mapTarget&&currentDepth==nullptr);return 0;}
template<class T> void bind(void** v,int idx,T f){v[idx]=reinterpret_cast<void*>(f);}
}
int main(){
 DirtyRect rect{};
 assert(!previewDirtyRect(2048,2048,{0,0,1,1},rect));
 assert(!previewDirtyRect(2048,2048,{-1,0,1,1},rect));
 assert(previewDirtyRect(2048,2048,{.25f,.25f,.5f,.5f},rect));
 assert(rect.left==510&&rect.right==1539&&rect.top==510&&rect.bottom==1539);
 for(int x=0;x<64;x++)for(int w=1;w<=64-x;w++){
  View uv{x/64.f,0,w/64.f,1};
  if(previewDirtyRect(2048,2048,uv,rect)){
   assert(rect.left>=0&&rect.left<=32*x&&rect.right>=32*(x+w)&&rect.right<=2048);
   assert(rect.top==0&&rect.bottom==2048);
  }
 }
 bind(dv,9,creation);bind(dv,48,viewport);bind(dv,23,create);bind(tv,2,rel);bind(tv,19,lock);bind(tv,20,unlock);bind(tv,21,markDirty);bind(dv,31,update);bind(dv,59,stateCreate);bind(sv,2,rel);bind(sv,4,capture);bind(sv,5,apply);bind(dv,92,shader);bind(dv,107,shader);bind(dv,89,fvf);bind(dv,57,rs);bind(dv,65,texture);bind(dv,67,tss);bind(dv,69,tss);bind(dv,83,prim);
 auto p=probe(&dev);assert(!p.error&&p.creation.flags==0x10&&p.viewport.Width==100);flags=0x40;p=probe(&dev);assert(!p.error&&p.creation.flags==0x40);assert(probe(nullptr).error);failVP=1;p=probe(&dev);assert(p.error&&p.hr==-15);failVP=0;failParams=1;p=probe(&dev);assert(p.error&&p.hr==-14);failParams=0;
 u8 pixels[16];for(int i=0;i<16;i++)pixels[i]=i;src.resize(24);dst.resize(16);Surface s{};s.w=s.h=2;s.pixels=pixels;s.count=1;s.regions[0]={0,0,0,2,2};auto* t=upload(&dev,s);assert(t==&gpu&&created==2&&released==1&&equalbytes(dst.data(),pixels,16));assert(draw(&dev,t,{0,0,100,100},s,0,10,10));assert(captured==1&&applied==1&&draws==5);failDraw=1;assert(!draw(&dev,t,{0,0,100,100},s,0,-1,-1));assert(captured==2&&applied==2&&draws==6);release(t);assert(released==4);
 failDraw=0;failCreate=1;DrawStatus a{};assert(!draw(&dev,&gpu,{0,0,100,100},s,0,0,0,&a)&&a.hr==-11&&draws==6);failCreate=0;
 failCapture=1;DrawStatus b{};assert(!draw(&dev,&gpu,{0,0,100,100},s,0,0,0,&b)&&b.hr==-12&&draws==6&&applied==2);failCapture=0;
 failApply=1;DrawStatus c{};assert(!draw(&dev,&gpu,{0,0,100,100},s,0,-1,-1,&c)&&c.hr==-13&&c.restoreFailed&&applied==3);failApply=0;
 // The managed path retains a single texture and does not upload each frame.
 TextureCache cache;managedAllowed=1;int c0=created,l0=locks,u0=updates;
 for(int i=0;i<120;i++){auto f=cache.acquire(&dev,s,nullptr);assert(f.texture==&gpu&&!f.transient);f.finish();}
 assert(created-c0==1&&locks-l0==1&&updates-u0==0&&cache.managed);cache.clear();
 // Ex-style rejection falls back to persistent SYSTEMMEM and transient DEFAULT.
 managedAllowed=0;c0=created;l0=locks;u0=updates;
 for(int i=0;i<120;i++){auto f=cache.acquire(&dev,s,nullptr);assert(f.texture==&gpu&&f.transient);f.finish();}
 assert(created-c0==122&&locks-l0==1&&updates-u0==120&&!cache.managed);s.page=1;auto f=cache.acquire(&dev,s,nullptr);f.finish();assert(locks-l0==2);cache.clear();assert(!cache.stored&&!cache.owner);
 failDirty=1;DrawStatus dirtyStatus{};auto bad=cache.acquire(&dev,s,&dirtyStatus);assert(!bad.texture&&dirtyStatus.hr==-16);cache.clear();failDirty=0;
 // With caching disabled both textures are transient.
 c0=created;l0=locks;auto f2=cache.acquire(&dev,s,nullptr,false);f2.finish();assert(created-c0==2&&locks-l0==1&&!cache.stored);
 Surface hd{};hd.w=hd.h=2048;
 int baseline=fullCalls;
 for(int i=0;i<2;++i){
  rejectCrop=i!=0;
  Com* cropped=copyToGPU(&dev,&staging,hd,nullptr,{.25f,.25f,.5f,.5f});
  assert(cropped==&gpu&&partialCalls==i+1&&fullCalls==baseline+i);
  release(cropped);
 }
 bind(dv,23,mapCreate);bind(dv,38,getRT);bind(dv,40,getDS);bind(tv,18,getSurface);bind(dv,37,setRT);bind(dv,39,setDS);bind(dv,47,setVP);bind(dv,43,clearRT);
 auto native=[&](){assert(currentTarget==&mapTarget&&currentDepth==nullptr);nativeCalls++;};auto m=captureMap(&dev,currentVP,{10,10,80,80},native);assert(m.invoked&&m.drawn&&!m.restoreFailed&&nativeCalls==1&&currentTarget==&oldTarget&&currentDepth==&oldDepth);mapFailCreate=1;m=captureMap(&dev,currentVP,{10,10,80,80},native);assert(!m.invoked&&!m.drawn&&!m.restoreFailed&&nativeCalls==1);mapFailCreate=0;failDraw=1;m=captureMap(&dev,currentVP,{10,10,80,80},native);assert(m.invoked&&!m.drawn&&!m.restoreFailed&&nativeCalls==2&&currentTarget==&oldTarget);failDraw=0;mapFailRestore=1;m=captureMap(&dev,currentVP,{10,10,80,80},native);assert(m.invoked&&!m.drawn&&m.restoreFailed&&nativeCalls==3);mapFailRestore=0;currentTarget=&oldTarget;currentDepth=&oldDepth;Com* deferred=nullptr;m=captureMap(&dev,currentVP,{10,10,80,80},native,&deferred);assert(m.invoked&&m.drawn&&deferred==&gpu&&currentTarget==&oldTarget);release(deferred);View srcView{0,0,1920,1080},box{100,100,1600,800};auto fitted=fitViewport(srcView,box);int xx=-1,yy=-1;assert(inversePointer(srcView,fitted,int(fitted.x+fitted.w*.5f),int(fitted.y+fitted.h*.5f),xx,yy)&&xx>=959&&xx<=960&&yy==540);assert(!inversePointer(srcView,fitted,0,0,xx,yy));SpecialPresentation sp{5,100,srcView,fitted};assert(sp.valid(5,599)&&!sp.valid(5,600)&&!sp.valid(38,101));std::cout<<"Deferred special capture and inverse pointer passed\n";std::cout<<"Map capture invocation and restoration/failure tests passed\n";
 static TextBatch text;TextAtlas atlas{};atlas.width=2048;atlas.height=192;assert(text.quad(atlas,{0,0,20,20},{0,0,64,64},0xffeeeeee));DrawStatus txt{};int before=draws,restore=applied;assert(drawTextBatch(&dev,&gpu,text,&txt)&&draws==before+1&&applied==restore+1);failDraw=1;assert(!drawTextBatch(&dev,&gpu,text,&txt)&&applied==restore+2);failDraw=0;failCapture=1;assert(!drawTextBatch(&dev,&gpu,text,&txt)&&applied==restore+2);failCapture=0;failApply=1;assert(!drawTextBatch(&dev,&gpu,text,&txt)&&txt.restoreFailed);failApply=0;std::cout<<"Batched font drawing and state restoration passed\n";
 static QuadBatch<256> sprites;
 for(u32 limit:{16u,256u}){
  sprites.reset();
  for(u32 i=0;i<limit;i++)assert(sprites.clippedQuad(atlas,{-10,0,20,20},{0,0,64,64},{0,0,100,100},0x80ffffff));
  assert(sprites.count==limit&&sprites.vertices[0].x==-.5f&&sprites.vertices[0].u==32.f/2048);
  int previous=draws,saved=applied;
  assert(drawTextBatch(&dev,&gpu,sprites,nullptr)&&draws==previous+1&&applied==saved+1);
  failDraw=1;
  assert(!drawTextBatch(&dev,&gpu,sprites,nullptr)&&applied==saved+2);
  failDraw=0;
 }
 assert(!sprites.quad(atlas,{0,0,20,20},{0,0,64,64},0xffffffff));
 std::cout<<"PASS: clipped 16/256 sprite batches, one call, capacity, restoration on failure\n";
 SceneSpec motion;u32 hdr[]={0x314f4d48,41,1,8000,12};
 for(u32 i=1;i<=4;i++){
  hdr[2]=i;assert(motion.parse((u8*)hdr,20,41));
  for(u32 t=0;t<=8000;t+=8){
   auto uv=motion.crop(t);
   assert(uv.x>=0&&uv.y>=0&&uv.w>=.88f&&uv.x+uv.w<1.0001f&&uv.y+uv.h<1.0001f);
  }
 }
 assert(!motion.parse((u8*)hdr,19,41));hdr[3]=0;assert(!motion.parse((u8*)hdr,20,41));
 int sceneDraws=draws;
 assert(draw(&dev,&gpu,{0,0,100,100},s,-1,-1,-1,nullptr,0xffffffff,255,nullptr,nullptr,0,0,nullptr,0,0,0,1,&gpu,{.05f,.05f,.9f,.9f}));
 assert(draws==sceneDraws+2);
 int n0=draws;
 assert(draw(&dev,&gpu,{0,0,100,100},s,0,-1,-1,nullptr,0xffaa1122,255,nullptr,nullptr,0,0,nullptr,0,2,25,.5f));
 assert(draws==n0+3);
 const int expectedDraws[]={5,2,2,9,1,2};
 for(u32 marker=0;marker<6;marker++){
  int n=draws,states=applied;
  assert(draw(&dev,&gpu,{0,0,100,100},s,0,-1,-1,nullptr,0xffaa1122,255,nullptr,nullptr,0,0,nullptr,0,marker));
  assert(draws-n==expectedDraws[marker]&&applied==states+1);
 }
 std::cout<<"120-frame cache tests: classic 1 lock/0 updates; Ex fallback 1 lock/120 updates; page invalidation and cache-off passed\n";
 std::cout<<"Pure/non-pure probe, null device and HRESULT paths; state-block failure gates passed\n";std::cout<<"Mock COM upload, row pitch, quad, no synthetic cursor, selection, failure restoration and releases passed\n";
}
