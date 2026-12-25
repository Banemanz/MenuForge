#pragma once
#include "map_overview.hpp"
#include "guide.hpp"
inline GuideMesh& overlayScratch(){static GuideMesh scratch{};return scratch;}
#include "map_effects.hpp"
// COM vtable slot numbers correspond to IDirect3DDevice9 (also inherited by Ex).
// Each call uses stdcall on x86, with explicit interface pointer first.
struct Com {void** v;};
struct VP {DWORD X,Y,Width,Height;float MinZ,MaxZ;};
struct Creation {u32 adapter,type;HWND window;DWORD flags;};
struct Lock {int pitch;void* pixels;};
template<class... A> HRESULT call(Com* c,u32 slot,A... a){return ((HRESULT(WIN*)(Com*,A...))c->v[slot])(c,a...);}
inline void release(Com* c){if(c)call(c,2);}
struct DeviceProbe { Creation creation{}; VP viewport{}; HRESULT hr=0; const char* error=nullptr; };
// GetCreationParameters and GetViewport are permitted on pure D3D9 devices.
// State capture is separately checked before drawing; no GetRenderState calls.
inline DeviceProbe probe(Com* d){DeviceProbe p{};
 if(!d){p.error="device pointer is null";return p;}
 p.hr=call(d,9,&p.creation);if(failed(p.hr)){p.error="GetCreationParameters failed";return p;}
 p.hr=call(d,48,&p.viewport);if(failed(p.hr)){p.error="GetViewport failed";return p;}
 if(!p.viewport.Width||!p.viewport.Height){p.error="viewport has zero dimensions";return p;}
 return p;
}
inline bool focused(Com* d){Creation c{};return d&&!failed(call(d,9,&c))&&c.window&&GetForegroundWindow()==c.window;}
struct DrawStatus{const char* stage=nullptr;HRESULT hr=0;bool restoreFailed=false,effectsUnavailable=false;HRESULT effectsHR=0;void fail(const char* name,HRESULT h){if(!stage){stage=name;hr=h;}}};
// Managed (classic) and SYSTEMMEM textures survive normal D3D9 Reset.
// Never retain a DEFAULT-pool texture or state block between frames.
inline bool fillTexture(Com* t,const Surface& s,DrawStatus* status){
 auto failure=[&](const char* name,HRESULT h){if(status)status->fail(name,h);};
 Lock lr{};HRESULT hr=call(t,19,0u,&lr,(void*)nullptr,0u);
 if(failed(hr)){failure("LockRect",hr);return false;}
 if(lr.pitch<int(s.w*4)||!lr.pixels){call(t,20,0u);failure("LockRect invalid pitch/pixels",-1);return false;}
 for(u32 y=0;y<s.h;y++)copybytes((u8*)lr.pixels+y*lr.pitch,s.pixels+y*s.w*4,s.w*4);
 hr=call(t,20,0u);if(failed(hr))failure("UnlockRect",hr);return !failed(hr);
}
inline Com* makeTexture(Com* d,const Surface& s,u32 pool,DrawStatus* status){Com* t=nullptr;
 HRESULT hr=call(d,23,s.w,s.h,1u,0u,21u,pool,&t,(void*)nullptr);
 if(failed(hr)||!t){if(t)release(t);if(status)status->fail(pool==0?"CreateTexture default":pool==1?"CreateTexture managed":"CreateTexture staging",failed(hr)?hr:-1);return nullptr;}return t;
}
// Preview draws use clamp, bilinear filtering and a single mip. The UV
// range is shared by the quad and fade mesh. Include a conservative halo.
struct DirtyRect {int left,top,right,bottom;};
inline bool previewDirtyRect(u32 w,u32 h,View uv,DirtyRect& rect){
 if(!w||!h||w>2048||h>2048||!(uv.x>=0&&uv.y>=0&&uv.w>0&&uv.h>0&&uv.x+uv.w<=1&&uv.y+uv.h<=1))return false;
 int l=int(w*uv.x)-2,t=int(h*uv.y)-2,r=int(w*(uv.x+uv.w))+3,b=int(h*(uv.y+uv.h))+3;
 rect={l>0?l:0,t>0?t:0,r<int(w)?r:int(w),b<int(h)?b:int(h)};
 return rect.left||rect.top||rect.right<int(w)||rect.bottom<int(h);
}
inline Com* copyToGPU(Com* d,Com* staging,const Surface& s,DrawStatus* status,View uv={}){
 Com* gpu=makeTexture(d,s,0,status);if(!gpu)return nullptr;
 DirtyRect rect{};
 bool partial=previewDirtyRect(s.w,s.h,uv,rect);
 HRESULT hr=call(staging,21,partial?(void*)&rect:nullptr);
 if(partial&&failed(hr))hr=call(staging,21,(void*)nullptr);
 if(failed(hr)){if(status)status->fail("AddDirtyRect",hr);release(gpu);return nullptr;}
 hr=call(d,31,staging,gpu);if(failed(hr)){if(status)status->fail("UpdateTexture",hr);release(gpu);return nullptr;}return gpu;
}
inline Com* upload(Com* d,const Surface& s,DrawStatus* status=nullptr){
 Com* staging=makeTexture(d,s,2,status);if(!staging)return nullptr;
 Com* gpu=fillTexture(staging,s,status)?copyToGPU(d,staging,s,status):nullptr;release(staging);return gpu;
}
struct FrameTexture {Com* texture;bool transient;void finish(){if(transient)release(texture);texture=nullptr;}};
struct TextureCache {
 Com* owner=nullptr;Com* stored=nullptr;u32 page=44;bool managed=false;
 void clear(){release(stored);stored=nullptr;owner=nullptr;page=44;managed=false;}
 FrameTexture acquire(Com* d,const Surface& s,DrawStatus* status,bool enabled=true){
  if(!enabled){clear();return {upload(d,s,status),true};}
  if(owner!=d||page!=s.page)clear();
  if(!stored){
   // D3D9Ex rejects MANAGED; try it once, fall back to SYSTEMMEM. An
   // unsuccessful managed attempt must not contaminate the real error.
   stored=makeTexture(d,s,1,nullptr);managed=stored!=nullptr;
   if(stored&&!fillTexture(stored,s,nullptr)){clear();}
   if(!stored){stored=makeTexture(d,s,2,status);managed=false;if(!stored)return {nullptr,false};if(!fillTexture(stored,s,status)){clear();return {nullptr,false};}}
   owner=d;page=s.page;
  }
  return managed?FrameTexture{stored,false}:FrameTexture{copyToGPU(d,stored,s,status),true};
 }
};
// Normalized destination and source bands for a captured controls panel.
struct PanelBand {float top,bottom,srcTop,srcBottom;};
inline u32 dimRGB(u32 c,u32 alpha){return 0xff000000u|(((c>>16&255)*alpha/255)<<16)|(((c>>8&255)*alpha/255)<<8)|((c&255)*alpha/255);}
// Pixel shader resources are reset-safe on D3D9 and Ex. Keep one per device.
inline Com* mapPostShader(Com* d,HRESULT& hr){
 static Com* owner=nullptr;static Com* shader=nullptr;static HRESULT result=0;
 if(d!=owner){release(shader);shader=nullptr;owner=d;result=call(d,106,MapPS::code,&shader);if(failed(result)||!shader){release(shader);shader=nullptr;if(!failed(result))result=-1;}}
 hr=result;return shader;
}
inline bool draw(Com* d,Com* gpu,View v,const Surface& s,int selected,int mx,int my,DrawStatus* status=nullptr,u32 selection=0xffffcc66,u32 alpha=255,const u8* bars=nullptr,const u8* segments=nullptr,u32 fill=0,u32 empty=0,const PanelBand* bands=nullptr,u32 count=0,u32 marker=0,u32 focusTint=0,float progress=1.f,Com* scene=nullptr,View crop={},MapDot dot={},MapDot waypoint={},const MapDotList* points=nullptr,const MapEffects* effects=nullptr,View mapUV={0,0,1,1},bool keyedTexture=false,Guide guide={},float buttonScale=1){
 auto failure=[&](const char* name,HRESULT h){if(status)status->fail(name,h);};
 Com* state=nullptr;HRESULT hr=call(d,59,1u,&state);if(failed(hr)||!state){failure("CreateStateBlock",failed(hr)?hr:-1);return false;}
 hr=call(state,4);if(failed(hr)){failure("StateBlock Capture",hr);release(state);return false;}
 struct V{float x,y,z,rhw,u,v;};float l=v.x-.5f,t=v.y-.5f,r=l+v.w,b=t+v.h;V verts[]={{l,t,0,1,mapUV.x,mapUV.y},{r,t,0,1,mapUV.x+mapUV.w,mapUV.y},{l,b,0,1,mapUV.x,mapUV.y+mapUV.h},{r,b,0,1,mapUV.x+mapUV.w,mapUV.y+mapUV.h}};
 bool ok=true;auto set=[&](HRESULT h){if(failed(h)){ok=false;failure("SetState/DrawPrimitiveUP",h);}};
 set(call(d,92,(void*)nullptr));set(call(d,107,(void*)nullptr));set(call(d,89,0x104u));
 const u32 rs[][2]={{7,0},{14,0},{137,0},{22,1},{28,0},{15,0},{27,0},{174,0},{52,0},{194,0},{168,15},{152,0},{8,3},{16,1},{136,1},{29,0},{128,0},{171,1},{206,0}};
 for(auto& a:rs)set(call(d,57,a[0],a[1]));
 set(call(d,65,0u,gpu));const u32 ts[][3]={{0,1,2},{0,2,2},{0,4,2},{0,5,2},{0,11,0},{0,24,0},{0,28,1},{1,1,1},{1,4,1}};
 for(auto& a:ts)set(call(d,67,a[0],a[1],a[2]));
 const u32 ss[][2]={{1,3},{2,3},{11,0},{6,2},{5,2},{7,0}};for(auto& a:ss)set(call(d,69,0u,a[0],a[1]));
 // Composite a scrolling opaque image and a premultiplied overlay in
 // the same state block. The static texture handles the initial fade.
 if(ok&&scene&&alpha==255&&!count){
  V backdrop[4];
  for(int i=0;i<4;i++){
   backdrop[i]=verts[i];
   backdrop[i].u=crop.x+verts[i].u*crop.w;
   backdrop[i].v=crop.y+verts[i].v*crop.h;
  }
  set(call(d,65,0u,scene));
  if(ok)set(call(d,83,5u,2u,(void*)backdrop,u32(sizeof(V))));
  set(call(d,65,0u,gpu));
  set(call(d,57,19u,2u));set(call(d,57,20u,6u));set(call(d,57,27u,1u));
 }
 // Fade through black, not the previously drawn native menu. The base quad
 // stays opaque even at zero brightness. Never blend it with the backbuffer.
 if(alpha<255){set(call(d,57,60u,0xff000000u|alpha*0x010101u));set(call(d,67,0u,1u,4u));set(call(d,67,0u,3u,3u));selection=dimRGB(selection,alpha);}
 // Water key/recolor uses the optional shader. Edge-only fades never need
 // a programmable shader; a failed creation/bind/constant upload keeps the
 // fixed-function edge fade instead of silently drawing an opaque map.
 Com* mapShader=nullptr;bool meshFade=false;
 if(ok&&effects&&(effects->active()||keyedTexture)&&!scene&&!count){
  if(effects->hasWater()&&!keyedTexture&&!effects->viewport()){
   HRESULT ph=0;mapShader=mapPostShader(d,ph);
   if(mapShader){float constants[20];effects->constants(constants,alpha);
    ph=call(d,107,(void*)mapShader);if(!failed(ph))ph=call(d,109,0u,constants,5u);
    if(failed(ph)){set(call(d,107,(void*)nullptr));mapShader=nullptr;}
   }
   if(!mapShader&&status){status->effectsUnavailable=true;status->effectsHR=ph;}
  }
  meshFade=!mapShader&&(effects->hasEdges()||keyedTexture);
  if(mapShader||meshFade){set(call(d,57,19u,5u));set(call(d,57,20u,6u));set(call(d,57,27u,1u));}
  if(meshFade){
   // XYZRHW | DIFFUSE | TEX1. RGB = texture * diffuse brightness;
   // alpha = vertex ramp (ignore undefined alpha in the native capture).
   set(call(d,89,0x144u));set(call(d,57,9u,2u));
   set(call(d,67,0u,1u,4u));set(call(d,67,0u,2u,2u));set(call(d,67,0u,3u,0u));
   set(call(d,67,0u,4u,keyedTexture?4u:2u));set(call(d,67,0u,5u,0u));if(keyedTexture)set(call(d,67,0u,6u,2u));
  }
 }
 if(ok&&count){
 for(u32 i=0;i<count&&ok;i++){
 const auto& bnd=bands[i];
 for(int j=0;j<4;j++){
 verts[j].y=t+v.h*(j<2?bnd.top:bnd.bottom);
 verts[j].v=j<2?bnd.srcTop:bnd.srcBottom;
 }
 set(call(d,83,5u,2u,(void*)verts,u32(sizeof(V))));
 }
 }else if(ok&&meshFade){
  static MapFadeMesh mesh{};mesh.build(v,*effects,alpha,mapUV);
  if(mesh.count)set(call(d,83,4u,mesh.count/3,(void*)mesh.vertices,u32(sizeof(MapFadeVertex))));
 }else if(ok)set(call(d,83,5u,2u,(void*)verts,u32(sizeof(V))));
 if(mapShader)set(call(d,107,(void*)nullptr));
 if(mapShader||meshFade){set(call(d,57,27u,0u));set(call(d,67,0u,1u,2u));}
 struct CV{float x,y,z,rhw;DWORD color;};
 auto line=[&](float x,float y,float x2,float y2,DWORD c){CV a[]={{x-.5f,y-.5f,0,1,c},{x2-.5f,y2-.5f,0,1,c}};set(call(d,83,2u,1u,(void*)a,u32(sizeof(CV))));};
 if(ok){if(scene)set(call(d,57,27u,0u));set(call(d,65,0u,(Com*)nullptr));set(call(d,89,0x44u));set(call(d,67,0u,2u,0u));set(call(d,67,0u,5u,0u));
 if(ok)for(u32 i=0;i<s.count;i++){const auto& q=s.regions[i];if(int(q.slot)==selected){float x=v.x+q.l*v.w/s.w,y=v.y+q.t*v.h/s.h,x2=v.x+q.r*v.w/s.w,y2=v.y+q.b*v.h/s.h;
 if(buttonScale!=1){
  float dx=(x2-x)*(1-buttonScale)*.5f,dy=(y2-y)*(1-buttonScale)*.5f;
  x+=dx;x2-=dx;y+=dy;y2-=dy;
 }
 if(focusTint&&progress>0){
  DWORD c=(selection&0xffffff)|((focusTint*alpha/100)<<24);
  float right=x+(x2-x)*progress;
  CV a[]={{x,y,0,1,c},{right,y,0,1,c},{x,y2,0,1,c},{right,y2,0,1,c}};
  set(call(d,57,19u,5u));set(call(d,57,20u,6u));set(call(d,57,27u,1u));
  if(ok)set(call(d,83,5u,2u,(void*)a,u32(sizeof(CV))));
  set(call(d,57,27u,0u));
 }
 if(marker==1||marker==5)x2=x+(x2-x)*progress;
 if(marker==2)y2=y+(y2-y)*progress;
 float thickness=(y2-y)*.11f;if(thickness<1)thickness=1;if(thickness>x2-x)thickness=x2-x;
 if(marker==1||marker==2||marker==5){
  float l=x,r=marker==2?x+thickness:x2,t=marker==1?y2-thickness:y,b=marker==5?y+thickness:y2;
  CV a[]={{l,t,0,1,selection},{r,t,0,1,selection},{l,b,0,1,selection},{r,b,0,1,selection}};
  set(call(d,83,5u,2u,(void*)a,u32(sizeof(CV))));
 }else if(marker==3){
  float w=(x2-x)*.12f,h=(y2-y)*.32f;
  for(int j=0;j<4;j++){
   float l=j&1?x2:x,t=j&2?y2:y;
   line(l,t,l+(j&1?-w:w),t,selection);
   line(l,t,l,t+(j&2?-h:h),selection);
  }
 }else if(!marker){
  line(x,y,x2,y,selection);line(x2,y,x2,y2,selection);line(x2,y2,x,y2,selection);line(x,y2,x,y,selection);
 }
}}
 if(ok&&bars&&segments)for(u32 i=0;i<s.count;i++){auto& q=s.regions[i];if(segments[q.slot]!=16)continue;float x=v.x+q.l*v.w/s.w,y=v.y+q.t*v.h/s.h,w=(q.r-q.l)*v.w/s.w,h=(q.b-q.t)*v.h/s.h;for(u32 j=0;j<16;j++){float l=x+w*.56f+w*.025f*j,r=l+w*.019f,t=y+h*.32f,b=y+h*.68f;DWORD c=j<bars[q.slot]?(fill?fill:0xffaccbf1):(empty?empty:0xff4a5a6b);CV a[]={{l,t,0,1,c},{r,t,0,1,c},{l,b,0,1,c},{r,b,0,1,c}};set(call(d,83,5u,2u,(void*)a,u32(sizeof(CV))));}}
 if(ok&&(guide.road||guide.a.valid||guide.info)){
  auto& route=overlayScratch();
  route.build(guide);
  if(guide.opacity<100){
   set(call(d,57,19u,5u));set(call(d,57,20u,6u));set(call(d,57,27u,1u));
  }
  if(ok&&route.count)set(call(d,83,4u,route.count/3,(void*)route.vertices,u32(sizeof(MapMarkerVertex))));
  if(guide.opacity<100)set(call(d,57,27u,0u));
 }
 if(ok&&alpha==255&&(dot.valid||waypoint.valid||(points&&points->count))){
  // Static scratch avoids a large Win32 stack frame and an extra GPU buffer.
  // All map markers share the existing compositor state block and one draw.
  static MapMarkerBatch batch{};batch.build(points,dot,waypoint);
  if(batch.count)set(call(d,83,4u,batch.count/3,(void*)batch.vertices,u32(sizeof(MapMarkerVertex))));
 }
 (void)mx;(void)my;} // Cursor is handled by the deferred native cursor hook.
 hr=call(state,5);if(failed(hr)){ok=false;if(status)status->restoreFailed=true;failure("StateBlock Apply",hr);}release(state);return ok;
}

// The driving overlay has no menu texture or render target.
inline bool drawRadarRoad(Com* d,GuideMesh& mesh,bool& restoreFailed,bool blend=false){
 restoreFailed=false;if(!mesh.count)return true;
 Com* state=nullptr;
 if(failed(call(d,59,1u,&state))||!state)return false;
 if(failed(call(state,4))){release(state);return false;}
 bool ok=true;
 auto set=[&](HRESULT hr){if(failed(hr))ok=false;};
 set(call(d,92,(void*)nullptr));set(call(d,107,(void*)nullptr));set(call(d,89,0x44u));
 set(call(d,65,0u,(Com*)nullptr));
 // The mesh is already clipped to the radar. Discard stale scissor state until Apply.
 const u32 rs[][2]={{7,0},{14,0},{137,0},{22,1},{28,0},{15,0},{27,0},{52,0},{168,15},{8,3},{29,0},{206,0},{174,0}};
 for(auto& a:rs)set(call(d,57,a[0],a[1]));
 const u32 ts[][3]={{0,1,2},{0,2,0},{0,4,2},{0,5,0},{1,1,1},{1,4,1}};
 for(auto& a:ts)set(call(d,67,a[0],a[1],a[2]));
 if(blend){
  set(call(d,57,19u,5u));set(call(d,57,20u,6u));set(call(d,57,171u,1u));set(call(d,57,27u,1u));
 }
 if(ok)set(call(d,83,4u,mesh.count/3,(void*)mesh.vertices,u32(sizeof(MapMarkerVertex))));
 restoreFailed=failed(call(state,5));
 release(state);
 return ok&&!restoreFailed;
}
