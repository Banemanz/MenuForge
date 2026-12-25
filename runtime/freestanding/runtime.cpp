#include "core.hpp"
#include "packed_assets.hpp"
#include "win.hpp"
#include "d3d.hpp"
#include "map_quality.hpp"
#include "live.hpp"
#include "map_components.hpp"
#include "scene.hpp"
#include "sprites.hpp"
#include "rows.hpp"
#include "widget_layout.hpp"
#include "dynamic_rows.hpp"
#include "panel.hpp"
#include "map_capture.hpp"
#include "special.hpp"
#include "text_atlas.hpp"
#include "text_draw.hpp"
#include "key_rows.hpp"
#include "cursor.hpp"
#include "os_cursor.hpp"
extern "C" int _fltused=0;
extern "C" void* __cdecl memcpy(void* d,const void* s,unsigned n){copybytes(d,s,n);return d;}
extern "C" void* __cdecl memset(void* d,int c,unsigned n){auto* p=(u8*)d;while(n--)*p++=u8(c);return d;}
namespace {
constexpr u32 manager=0xBA6748,table=0x8CE008,device=0xC97C28;
using Draw=char(__thiscall*)(void*);using Process=void(__thiscall*)(void*,int,int,int,int,int);using Flush=void(__cdecl*)();
constexpr u32 drawAddr=0x57B750,inputAddr=0x57B480;
wchar_t root[260],logPath[260];u32 rootLen,toggleVK,visible=44,loaded=44,stamp,lastBackground=44,failedPage=44;u32 failedBackground=0;bool initialized,disabled,preview=true,toggleHeld,cacheEnabled=true,extendedMenus=true,backgroundEnabled=false,modloaderSeen=false;u32 loadedBackground=0;
Surface surface{},sourceSurface{};RowPlan composedPlan{};u8* composedPixels=nullptr;u8 presentedPage[226]{};u32 presentedMask=0;bool presentedDynamic=false;View view{};Pointer pointer{44,-1,-1,false};u8* pageData=nullptr;const char* lastMsg=nullptr;HRESULT lastHR=0;Com* lastDevice=nullptr;DWORD lastFlags=~0u;TextureCache textureCache{};
LiveStyle styles[44]{}; LabelSet labels[44]{}; bool stylesRead[44]{}; const LiveStyle* live=nullptr; LabelSet* liveLabels=nullptr;u32 lastPresented=44,fadeStart=0;bool liveEnabled=true,mapEnabled=true,mapCaptureFailed[2]{};
RowFrame rows{}; RadioFrame radio{};RadioTargets radioTargets{};RadioClick radioClick{};bool radioDirect=true; PanelFrame panel{}; bool panelHooks=false,radioHooks=false; WidgetLayout widgetLayouts[44]{};bool rowEnabled=true,rowHooks=false,visibleRows=false,rowUnavailable[44]{};u32 lastVisit=44,lastRowFallback=44;bool tableFailureLogged=false,optionsFailureLogged=false;
TextAtlas textAtlasData{};Surface textSurface{};TextBatch textBatch{};TextureCache textCache{};u8* textPixels=nullptr;u32 textPage=44;bool textEnabled=true,textQueue=false;
void clearText(){textCache.clear();freebuf(textPixels);textPixels=nullptr;textPage=44;textQueue=false;textBatch.reset();}
SpecialPresentation specialShown{};Com* specialTexture=nullptr;View specialSource{},specialDest{};u32 specialCaptured=44;bool mapInputInstalled=false,keyInputInstalled=false;
FocusMotion motion{};
bool previewUpscale=true;
ActionBoxes widgetActions{};
View presentedPreview{};
void resetPreviewKey();
MapDrag mapDrag{};
void hide(){widgetActions.reset();mapDrag={};presentedPreview={};if(visible<44)resetPreviewKey();motion.page=44;radioTargets.clear();radioClick.clear();specialShown.clear();presentedDynamic=false;presentedMask=0;visibleRows=false;visible=44;pointer.clear();}
struct SceneCache {
 SceneSpec spec{};
 TextureCache bgCache{},fgCache{};
 Surface bg{},fg{};
 u8 *background=nullptr,*overlay=nullptr;
 bool ready=false;
 void clear(){
  bgCache.clear();fgCache.clear();freebuf(background);freebuf(overlay);
  background=overlay=nullptr;ready=false;
 }
} scene;
struct Artwork {
 SpriteSheet sheet{};
 TextureCache cache{};
 Surface surface{};
 u8* bytes=nullptr;
 struct Dimensions{u32 width,height;} atlas{};
 QuadBatch<256> batch{};
 // A native sprite is only borrowed inside this PrintMap invocation.
 struct Original {void* sprite;LiveRect rect;u32 color;} originals[256]{};
 bool replace(void* sprite,LiveRect rect,u32 color,View dst,View src,u32 argb){
  if(!batch.quad(atlas,dst,src,argb))return false;
  originals[batch.count-1]={sprite,rect,color};
  return true;
 }
 FrameTexture frame{};
 Com* device=nullptr;
 void clear(){frame.finish();cache.clear();freebuf(bytes);bytes=nullptr;sheet={};batch.reset();device=nullptr;}
 void begin(Com* d){
  batch.reset();device=d;
  if(sheet.count)frame=cache.acquire(d,surface,nullptr,cacheEnabled);
 }
 bool failedFrame=false;
 void flush(){
  if(!batch.count)return;
  DrawStatus st{};
  if(!drawTextBatch(device,frame.texture,batch,&st)){
   failedFrame=true;
   if(st.restoreFailed)disabled=true;
   else if(surface.page==5){
    auto native=(void(__thiscall*)(void*,const LiveRect*,const u32*))0x728350;
    for(u32 i=0;i<batch.count;i++){
     auto& original=originals[i];
     native(original.sprite,&original.rect,&original.color);
    }
   }
  }
  batch.reset();
 }
 void end(){flush();frame.finish();device=nullptr;}
 void animate(Com* d,View v,u32 elapsed,u32 brightness,int selected,bool pressed){
  widgetActions.reset(surface.page);failedFrame=false;
  if(!sheet.count||surface.page==5)return;
  u32 minutes=1440;auto& text=overlayScratch();text.count=0;
  BindingFrame data{};
  if(sheet.links){
   data.value[1]=selected<0?0:u32(selected)*100/11;
   data.value[2]=pressed?100:0;
   auto handle=*(u32*)(manager+0x2c);
   data.value[3]=handle&&handle!=0xffffffffu&&(handle&65535)<175?100:0;
   data.value[4]=v.w*3>v.h*4?100:0;
   data.value[5]=elapsed>=10000?100:elapsed/100;
   u32 hour=*(u8*)0xb70153,minute=*(u8*)0xb70152;
   if(hour<24&&minute<60){
    minutes=hour*60+minute;data.value[6]=(hour*60+minute)*100/1439;
    data.value[7]=hour>=20||hour<6?100:0;
    data.value[8]=minute*100/59;
   }
   u32 ped=*(u32*)0xb7cd98;
   data.value[9]=ped?100:0;
   // Same player-zero HUD ratios as Hoodlum 5892F1 and 589109.
   if(sheet.vitals&&ped>=0x10000&&ped<0xfffff000&&readable(ped+0x540,12)){
    data.value[11]=BindingFrame::percent(*(float*)(ped+0x540),*(u8*)0xb7cee7);
    data.value[12]=BindingFrame::percent(*(float*)(ped+0x548),*(u8*)0xb7cee8);
   }
   data.value[10]=surface.page*100/43;
  }
  SpritePose poses[16]{};
  bool acquired=false;
  for(u32 i=0;i<sheet.count;i++){
   if(!sheet.resolve(i,v,selected,pressed,elapsed,data,poses))continue;
   auto q=sheet.records+48*i;auto dst=poses[i].dst,src=SpriteSheet::src(q);
   auto a=poses[i].alpha;
   poses[i].crop(dst);poses[i].crop(src);
   if(!acquired){begin(d);acquired=true;if(!frame.texture)break;}
   if(batch.count==batch.Capacity)flush();
   if(failedFrame)break;
   if(a&&batch.clippedQuad(atlas,dst,src,v,(a<<24)|brightness*0x010101u)&&sheet.links){
    auto link=sheet.links+i*4;u32 mode=link[2]&127,source=link[1]&15;
    u32 extra=sheet.extras?rd(sheet.extras+4*i):0;
    u32 rank=extra>>24,one=link[1]>>4;
    bool shown=dst.x<v.x+v.w&&dst.y<v.y+v.h&&dst.x+dst.w>v.x&&dst.y+dst.h>v.y;
    if(shown)widgetActions.add(i,one,dst,rank);
    if(rank&&shown&&selected==int(one)-1&&(widgetActions.used&(1u<<i))){
     float l=dst.x<v.x?v.x:dst.x,r=dst.x+dst.w>v.x+v.w?v.x+v.w:dst.x+dst.w;
     float bottom=dst.y+dst.h>v.y+v.h?v.y+v.h:dst.y+dst.h;
     float h=v.h/280.f;
     if(bottom-h>=v.y&&h<=dst.h)text.box(l,bottom-h,r-l,h,(a<<24)|(extra&0xffffff));
    }
    if(sheet.captions[i]){
     LiveCaption caption;
     caption.format(sheet.captions[i],data,source,minutes,surface.page,selected,elapsed);
     CaptionLayout layout{};layout.fit(caption,dst);
     u32 style=sheet.captionStyle?rd(sheet.captionStyle+4*i):0xffffff;
     auto tint=[&](u32 color){
      u32 ink=a<<24;
      for(u32 shift=0;shift<24;shift+=8)ink|=((((color>>shift)&255)*brightness+127)/255)<<shift;
      return ink;
     };
     u32 normal=tint(style),accent=tint(extra);
     u32 line=0,start=0;
     float left=layout.left(dst,0,style>>24);
     for(u32 j=0;j<caption.size;j++){
      u32 c=caption.chars[j];if(c==32)continue;
      if(c==10){start=j+1;left=layout.left(dst,++line,style>>24);continue;}
      u32 flags=caption.emphasis[j],ink=(flags&1)?accent:normal;
      if(flags&8)ink=(ink&0xff000000)|(((ink>>16)&255)*3/5<<16)|(((ink>>8)&255)*3/5<<8)|(ink&255)*3/5;
      for(u32 pass=0;pass<((flags&2)?2u:1u);pass++){
       if(batch.count==batch.Capacity)flush();
       if(failedFrame)break;
       u32 before=batch.count;
       batch.clippedQuad(atlas,{left+(j-start+pass*.045f)*layout.w,layout.top+line*layout.h,layout.w,layout.h},{float((c%16)*24),float((c/16)*36),24,36},v,ink);
       if((flags&4)&&batch.count!=before){
        float mid=layout.top+(line+.5f)*layout.h-.5f;
        for(u32 k=0;k<6;k++){
         auto& vertex=batch.vertices[before*6+k];
         float x=vertex.x+.16f*(mid-vertex.y);
         vertex.x=x<v.x-.5f?v.x-.5f:x>v.x+v.w-.5f?v.x+v.w-.5f:x;
        }
       }
      }
      if(failedFrame)break;
     }
    }else if(mode==8||mode==9)text.readout(dst,v,mode==9?minutes:source?data.value[source]:100,mode==9,(a<<24)|brightness*0x010101u);
   }
  }
  if(acquired)end();
  if(failedFrame||disabled){widgetActions.reset();return;}
  if(text.count){bool restore=false;drawRadarRoad(d,text,restore,true);if(restore)disabled=true;}
 }
} artwork;
void invalidate(){hide();artwork.clear();loaded=44;scene.clear();textureCache.clear();clearText();lastPresented=44;}
void debug(const char* s){OutputDebugStringA(s);if(!logPath[0])return;HANDLE f=CreateFileW(logPath,4,3,nullptr,4,0x80,nullptr);if(f==(HANDLE)-1)return;DWORD n=0,len=0;while(s[len])len++;WriteFile(f,s,len,&n,nullptr);CloseHandle(f);}
void report(const char* s){if(s!=lastMsg){lastMsg=s;lastHR=0;debug(s);}}
void detail(const char* prefix,const char* name,u32 value){char msg[160];u32 n=0;auto append=[&](const char* p){while(*p&&n<140)msg[n++]=*p++;};append(prefix);append(name);append(" 0x");for(int i=28;i>=0;i-=4)msg[n++]="0123456789ABCDEF"[(value>>i)&15];msg[n++]='\n';msg[n]=0;debug(msg);}
void reportHR(const char* s,HRESULT hr){if(s!=lastMsg||hr!=lastHR){lastMsg=s;lastHR=hr;detail("MenuForge: vanilla fallback: ",s,u32(hr));}}
void reportMapShader(HRESULT hr){static bool logged=false;static HRESULT last=0;if(!logged||hr!=last){logged=true;last=hr;detail("MenuForge: map water shader unavailable; edge fades retained: ","HRESULT",u32(hr));}}
Com* getDevice(){if(!readable(device,4))return nullptr;Com* d=*(Com**)device;if(!d||!readable((u32)d,4)||!d->v||!readable((u32)d->v,110*4))return nullptr;return d;}
bool path(wchar_t* out,const wchar_t* suffix,u32 page=44){u32 n=rootLen;if(n>=260)return false;copybytes(out,root,n*2);if(page<44){if(n+3>=260)return false;out[n++]=wchar_t('0'+page/10);out[n++]=wchar_t('0'+page%10);out[n++]=L'\\';}while(*suffix){if(n>=259)return false;out[n++]=*suffix++;}out[n]=0;return true;}
u8* readfile(const wchar_t* name,u32 limit,u32& n){n=0;HANDLE f=CreateFileW(name,0x80000000,1,nullptr,3,0x80,nullptr);if(f==(HANDLE)-1)return nullptr;long long len=0;u8* b=nullptr;if(GetFileSizeEx(f,&len)&&len>0&&len<=limit){b=(u8*)alloc(u32(len));if(b){DWORD got=0;if(!ReadFile(f,b,u32(len),&got,nullptr)||got!=u32(len)){freebuf(b);b=nullptr;}else n=got;}}CloseHandle(f);if(b&&n>=4&&rd(b)==0x3143464du){u32 size=packedSize(b,n,limit);u8* raw=size?(u8*)alloc(size):nullptr;bool ok=raw&&unpackAsset(b,n,raw,size);freebuf(b);if(!ok){freebuf(raw);n=0;return nullptr;}b=raw;n=size;}return b;}
// Hide only the Win32 client-area pointer, never change ShowCursor's counter.
// A verified menu-close hook restores it even if DrawBackground stops running.
bool hideOSCursor=true,closeHookInstalled=false,osCursorCustom=false,osCursorHidden=false;
HWND cursorWindow=nullptr; WndProc previousWndProc=nullptr; void* previousOSCursor=nullptr;
void restoreOSCursor(){osCursorCustom=false;if(osCursorHidden){if(GetForegroundWindow()==cursorWindow&&!GetCursor())SetCursor(previousOSCursor?previousOSCursor:LoadCursorW(nullptr,(const wchar_t*)32512));osCursorHidden=false;previousOSCursor=nullptr;}}
bool menuActive(){return readable(manager+0x5c,1)&&*(u8*)(manager+0x5c)!=0;}
void hideOSPointer(){void* c=SetCursor(nullptr);if(c)previousOSCursor=c;osCursorHidden=true;}
long WIN cursorWindowProc(HWND w,unsigned int msg,unsigned int wp,long lp){
 if(msg==0x0008||msg==0x001c&&!wp||msg==0x0002||msg==0x0082)restoreOSCursor();
 if(msg==0x0020){if(suppressSystemCursor(hideOSCursor,closeHookInstalled,osCursorCustom,menuActive(),GetForegroundWindow()==w,(lp&0xffff)==1&&wp==(u32)w)){hideOSPointer();return 1;}restoreOSCursor();}
 auto prev=previousWndProc;long result=CallWindowProcW(prev,w,msg,wp,lp);if(msg==0x0082&&w==cursorWindow){cursorWindow=nullptr;previousWndProc=nullptr;}return result;
}
void syncOSCursor(bool custom){
 if(!custom||disabled||!preview||!hideOSCursor||!closeHookInstalled||!menuActive()){restoreOSCursor();return;}
 Com* d=getDevice();Creation c{};if(!d||failed(call(d,9,&c))||!c.window||GetForegroundWindow()!=c.window){restoreOSCursor();return;}
 if(!cursorWindow){if(GetWindowThreadProcessId(c.window,nullptr)!=GetCurrentThreadId())return;auto prev=(WndProc)GetWindowLongW(c.window,-4);if(!prev)return;previousWndProc=prev;auto old=(WndProc)SetWindowLongW(c.window,-4,(long)&cursorWindowProc);if(!old){previousWndProc=nullptr;return;}previousWndProc=old;cursorWindow=c.window;debug("MenuForge: scoped Windows cursor suppression installed\n");}
 if(c.window!=cursorWindow){restoreOSCursor();return;}osCursorCustom=true;WinPoint pt{};WinRect rc{};if(GetCursorPos(&pt)&&WindowFromPoint(pt)==c.window&&ScreenToClient(c.window,&pt)&&GetClientRect(c.window,&rc)&&pt.x>=rc.l&&pt.x<rc.r&&pt.y>=rc.t&&pt.y<rc.b)hideOSPointer();else{restoreOSCursor();osCursorCustom=true;}
}
void __fastcall menuCloseHook(void* m,void*){((void(__thiscall*)(void*))0x576B70)(m);if((u32)m==manager&&!menuActive())restoreOSCursor();}
struct OSCursorFrame{bool ours;explicit OSCursorFrame(void* m):ours((u32)m==manager){}~OSCursorFrame();};
// Cursor draws occur at the tail of DrawBackground. Defer both stock sprite
// passes until after our compositor, then draw either stock or custom, never both.
using CursorDraw=void(__thiscall*)(void*,const float*,const u32*);
struct CursorCall{void* sprite;float rect[4];u32 color;bool shadow;};
struct CursorFrame{bool active=false,custom=false,overflow=false;u32 count=0;CursorCall calls[4]{};};CursorFrame cursorFrame{};
OSCursorFrame::~OSCursorFrame(){if(ours)syncOSCursor(cursorFrame.custom);}
CursorSpec cursorSpec{};Surface cursorSurface{};TextAtlas cursorAtlas{};TextureCache cursorCache{};u8* cursorPixels=nullptr;bool cursorRead=false,cursorHooks=false,keepCursorShadow=false;
void resetCursor(){cursorCache.clear();freebuf(cursorPixels);cursorPixels=nullptr;cursorRead=false;}
bool loadCursor(){if(cursorRead)return cursorPixels!=nullptr;cursorRead=true;wchar_t fn[260];u32 n=0;u8* b=nullptr;if(path(fn,L"cursor.hcr"))b=readfile(fn,24,n);bool ok=readCursor(b,n,cursorSpec);freebuf(b);if(!ok)return false;if(path(fn,L"cursor.txd"))cursorPixels=readfile(fn,128*128*4+256,n);u32 meta[6]={0x314d4653,1|(43u<<16),cursorSpec.w,cursorSpec.h,0,cursorSpec.w*cursorSpec.h*4};if(!cursorPixels||!decode(cursorPixels,n,(const u8*)meta,24,43,cursorSurface)){freebuf(cursorPixels);cursorPixels=nullptr;return false;}return true;}
void replayCursorCalls(){CursorPass passes[4]{};for(u32 i=0;i<cursorFrame.count;i++)passes[i]={cursorFrame.calls[i].shadow,cursorFrame.calls[i].sprite};for(u32 i=0;i<cursorFrame.count;i++){auto& q=cursorFrame.calls[i];if(replayCursorPass(passes,cursorFrame.count,i,cursorFrame.custom&&!disabled&&!cursorFrame.overflow,keepCursorShadow))((CursorDraw)0x728350)(q.sprite,q.rect,&q.color);}cursorFrame.count=0;}
void captureCursor(void* sprite,const float* rect,const u32* color,bool shadow){if(cursorFrame.active&&!cursorFrame.overflow){if(cursorFrame.count<4&&rect&&color&&readable((u32)rect,16)&&readable((u32)color,4)){auto& q=cursorFrame.calls[cursorFrame.count++];q.sprite=sprite;copybytes(q.rect,rect,16);q.color=*color;q.shadow=shadow;return;}cursorFrame.overflow=true;replayCursorCalls();}((CursorDraw)0x728350)(sprite,rect,color);}
void __fastcall cursorHook(void* sprite,void*,const float* rect,const u32* color){captureCursor(sprite,rect,color,false);}
void __fastcall cursorShadowHook(void* sprite,void*,const float* rect,const u32* color){captureCursor(sprite,rect,color,true);}
struct CursorGuard{bool owns=false;void* m;explicit CursorGuard(void* self):m(self){if(cursorHooks&&(u32)m==manager&&!cursorFrame.active){cursorFrame.active=true;cursorFrame.custom=false;cursorFrame.overflow=false;cursorFrame.count=0;owns=true;}}~CursorGuard(){if(!owns)return;cursorFrame.active=false;bool foreground=false;for(u32 i=0;i<cursorFrame.count;i++)if(!cursorFrame.calls[i].shadow)foreground=true;if(foreground&&cursorFrame.custom&&!cursorFrame.overflow&&!disabled&&loadCursor()){Com* d=getDevice();auto pr=probe(d);if(!pr.error){View v{float(pr.viewport.X),float(pr.viewport.Y),float(pr.viewport.Width),float(pr.viewport.Height)};DrawStatus st{};auto f=cursorCache.acquire(d,cursorSurface,&st,cacheEnabled);if(f.texture){auto& a=cursorAtlas;a.width=cursorSpec.w;a.height=cursorSpec.h;textBatch.reset();auto box=cursorRect(cursorSpec,v,float(*(int*)((u8*)m+0xbc)),float(*(int*)((u8*)m+0xc0)));bool ok=textBatch.quad(a,box,{0,0,float(a.width),float(a.height)},0xffffffff)&&drawTextBatch(d,f.texture,textBatch,&st);f.finish();if(ok){cursorFrame.count=0;return;}if(st.restoreFailed){disabled=true;cursorFrame.count=0;return;}}}}replayCursorCalls();}};
bool loadText(u32 p){if(!textEnabled||p>=44)return false;if(textPage==p)return textPixels!=nullptr;clearText();textPage=p;wchar_t fn[260];u32 n=0;u8* meta=nullptr;if(path(fn,L"text.hat",p))meta=readfile(fn,16384,n);bool ok=meta&&readTextAtlas(meta,n,p,textAtlasData);freebuf(meta);if(!ok)return false;if(path(fn,L"text.txd",p))textPixels=readfile(fn,67109000,n);ok=textPixels&&atlasSurface(textAtlasData,textPixels,n,textSurface);if(!ok){freebuf(textPixels);textPixels=nullptr;detail("MenuForge: invalid text atlas ","page",p);}return ok;}
bool init(){wchar_t fn[260];u32 n;if(!path(fn,L"menu_table.bin"))return false;u8* data=readfile(fn,sizeof(kNativeTable),n);bool ok=data&&n==sizeof(kNativeTable)&&equalbytes(data,kNativeTable,n);if(!ok)detail("MenuForge: workspace ","menu_table.bin size",n);freebuf(data);return ok;}
bool workspaceOK(){if(!initialized){initialized=true;if(!init()){disabled=true;invalidate();debug("MenuForge: workspace native table mismatch; use a complete exported menuforge folder; vanilla retained\n");}}return !disabled;}
RadarTable radarTable{};
void loadStyle(u32 p){if(p>=44||stylesRead[p])return;stylesRead[p]=true;wchar_t fn[260];u32 n=0;if(path(fn,L"style.hst",p)){u8* b=readfile(fn,688,n);if(b&&!readStyle(b,n,p,styles[p],&radarTable))detail("MenuForge: invalid style record ","page",p);freebuf(b);}if(path(fn,L"labels.hlt",p)){u8* b=readfile(fn,12+13*104,n);if(b&&!readLabels(b,n,p,labels[p]))detail("MenuForge: invalid label record ","page",p);freebuf(b);}if(path(fn,L"widgets.hwr",p)){u8* b=readfile(fn,16+19*32,n);if(b){if(!readWidgetLayout(b,n,p,widgetLayouts[p]))detail("MenuForge: invalid widget layout ","page",p);else if(widgetLayouts[p].box[15].placed()||widgetLayouts[p].effects.active()){detail("MenuForge: map widget loaded ","page",p);detail("MenuForge: map effects ","flags",widgetLayouts[p].effects.flags);}}freebuf(b);}}
void loadScene(u32 p,u32 layer,const u8* meta,u32 ms){
 if((layer!=0&&layer!=2)||p==7||p==33)return;
 wchar_t fn[260];u32 n=0;
 if(!path(fn,L"motion.hmo",p))return;
 u8* b=readfile(fn,20,n);bool valid=scene.spec.parse(b,n,p);freebuf(b);
 if(!valid)return;
 auto get=[&](const wchar_t* file,u8*& bytes,Surface& target){
  if(!path(fn,file,p))return false;
  bytes=readfile(fn,67109000,n);
  return bytes&&decode(bytes,n,meta,ms,p,target);
 };
 scene.ready=get(L"scene.txd",scene.background,scene.bg)&&get(L"overlay.txd",scene.overlay,scene.fg);
 if(!scene.ready)scene.clear();
}
bool load(u32 p,u32 bg=0){if(loaded==p&&loadedBackground==bg&&pageData)return true;if(failedPage==p&&failedBackground==bg)return false;failedPage=p;failedBackground=bg;artwork.clear();scene.clear();textureCache.clear();freebuf(composedPixels);composedPixels=nullptr;composedPlan=RowPlan{};freebuf(pageData);pageData=nullptr;loaded=44;wchar_t fn[260];u32 n=0,m=0;if(!path(fn,bg==2?L"live.txd":bg==1?L"background.txd":L"menu.txd",p))return false;u8* data=readfile(fn,67109000,n);if(!data)return false;if(!path(fn,bg==2?L"live.sfm":bg==1?L"background.sfm":L"layout.sfm",p)){freebuf(data);return false;}u8* meta=readfile(fn,264,m);Surface next{};bool ok=meta&&decode(data,n,meta,m,p,next)&&(bg==2?rowReady(next,p):bg==1?backgroundReady(next,p):bg==3?specialReady(next,p):ready(next,p));if(ok)loadScene(p,bg,meta,m);freebuf(meta);if(!ok){freebuf(data);return false;}if(bg!=1&&path(fn,L"sprites.mfq",p)){
 u32 size=0;artwork.bytes=readfile(fn,67109376,size);
 if(artwork.bytes){
  if(artwork.sheet.parse(artwork.bytes,size,p,artwork.surface))artwork.atlas={artwork.surface.w,artwork.surface.h};
  else{report("MenuForge: invalid sprite sheet, using native icons\n");artwork.clear();}
 }
}
pageData=data;sourceSurface=surface=next;loaded=p;loadedBackground=bg;failedPage=44;return true;}
template<class T>T& field(void* m,u32 off){return *(T*)((u8*)m+off);}
bool active(void* m){return (u32)m==manager&&field<u8>(m,0x5c)&&field<u8>(m,0x15c)&&!field<u8>(m,0x32)&&!field<u8>(m,0x1aea)&&!field<u8>(m,0x1aeb);}
const u8* menuTable(){constexpr u32 a=0x5798D4,b=0x57B4EF,c=0x57B586;if(!readable(a,6)||!readable(b,7)||!readable(c,6))return nullptr;u32 base=resolveTableOperands((const u8*)a,(const u8*)b,(const u8*)c);if(!base||!readable(base,sizeof(kNativeTable))){if(!tableFailureLogged){tableFailureLogged=true;debug("MenuForge: live menu table operands disagree; native retained\n");}return nullptr;}return (const u8*)base;}
const u8* livePage(u32 p){const u8* t=menuTable();return p<44&&t?t+p*226:nullptr;}
bool modOptions(u32 p){if(p!=33)return false;const u8* t=menuTable();bool mod=!compatible(t,p)||GetModuleHandleW(L"modloader.asi")!=nullptr;if(mod&&!modloaderSeen){modloaderSeen=true;detail("MenuForge: extended Options: ","live table",(u32)t);}return mod;}
bool rowEligible(void* m,u32 p){if(!rowEnabled||!rowHooks||!active(m)||!rowPage(p)||(p==3&&!radioHooks)||((p==0||p==2)&&!panelHooks))return false;auto* t=menuTable();if(!t)return false;if(p==33){modOptions(p);bool ok=optionsShape(t+p*226);if(!ok&&!optionsFailureLogged){optionsFailureLogged=true;debug("MenuForge: unsupported live Options shape; native retained\n");for(u32 i=0;i<12;i++){const u8* e=t+p*226+10+18*i;if(e[0]){detail("MenuForge: Options slot ","index",i);detail("MenuForge: Options slot ","action",e[0]);}}}return ok;}if(p==7)return missionShape(t+p*226);return compatible(t,p);}
bool eligible(void* m,u32 p){return active(m)&&supported(p)&&(extendedMenus||p==33||p==34||p==41)&&!modOptions(p)&&compatible(menuTable(),p);}
Region extensionRect(const Surface& s,const WidgetBox& q){WidgetBox b=q.placed()?q:WidgetBox{700,8700,8600,1000};return {0,int(s.w*b.x/10000),int(s.h*b.y/10000),int(s.w*(b.x+b.w)/10000),int(s.h*(b.y+b.h)/10000)};}
bool prepareDynamic(u32 p,RowPlan& plan){auto* t=livePage(p);if(!t)return false;if(p==33)return buildOptionsPlan(sourceSurface,t,extensionRect(sourceSurface,widgetLayouts[p].box[14]),plan);if(p==7)return buildMissionPlan(sourceSurface,t,plan);return false;}
bool composeDynamic(u32 p,const RowPlan& plan){if(composedPixels&&samePlan(composedPlan,plan))return true;wchar_t fn[260];u32 n=0,m=0;u8* data=nullptr;u8* meta=nullptr;if(path(fn,L"background.txd",p))data=readfile(fn,67109000,n);if(path(fn,L"background.sfm",p))meta=readfile(fn,264,m);Surface bg{},out{};u8* pixels=nullptr;bool ok=data&&meta&&decode(data,n,meta,m,p,bg)&&backgroundReady(bg,p)&&bg.w==sourceSurface.w&&bg.h==sourceSurface.h;if(ok){pixels=(u8*)alloc(bg.w*bg.h*4);ok=pixels&&composePlan(sourceSurface,bg,plan,pixels,out);}freebuf(data);freebuf(meta);if(!ok){freebuf(pixels);return false;}textureCache.clear();freebuf(composedPixels);composedPixels=pixels;composedPlan=plan;surface=out;return true;}
void toggle(){Com* d=getDevice();if(toggleVK&&focused(d)){bool held=(GetAsyncKeyState(int(toggleVK))&0x8000)!=0;if(held&&!toggleHeld){preview=!preview;resetPreviewKey();invalidate();resetCursor();failedPage=44;lastBackground=44;mapCaptureFailed[0]=mapCaptureFailed[1]=false;for(u32 i=0;i<44;i++){stylesRead[i]=false;rowUnavailable[i]=false;styles[i]=LiveStyle{};labels[i].count=0;widgetLayouts[i]=WidgetLayout{};}debug(preview?"MenuForge: custom display enabled\n":"MenuForge: vanilla comparison enabled\n");}toggleHeld=held;}else toggleHeld=false;}
// DrawBackground calls this before native standard labels/values. Background-only
// texture has no hit regions; native input and all live content remain authoritative.
using Standard=void(__thiscall*)(void*,unsigned char);
using NativeContent=void(__thiscall*)(void*);
void nativeLayer(void* m,u32 p){if(!disabled&&preview&&backgroundEnabled&&active(m)&&backgroundPage(p)&&!eligible(m,p)&&workspaceOK()&&load(p,true)){Com* d=getDevice();auto pr=probe(d);if(!pr.error){View v{float(pr.viewport.X),float(pr.viewport.Y),float(pr.viewport.Width),float(pr.viewport.Height)};DrawStatus st{};auto f=textureCache.acquire(d,surface,&st,cacheEnabled);bool ok=f.texture&&draw(d,f.texture,v,surface,-1,-1,-1,&st);f.finish();if(!ok){reportHR(st.stage?st.stage:"background draw",st.hr);if(st.restoreFailed)disabled=true;invalidate();}else if(lastBackground!=p){lastBackground=p;detail("MenuForge: native-content background ","page",p);}}}}
void __fastcall standardHook(void* m,void*,unsigned char arg){u32 p=field<u8>(m,0x15d);bool wantsRows=!disabled&&preview&&rowEligible(m,p)&&workspaceOK()&&!rowUnavailable[p];bool capture=wantsRows&&load(p,2);if(wantsRows&&!capture){rowUnavailable[p]=true;detail("MenuForge: live assets absent/invalid; native retained ","page",p);}if(capture){rows.begin(p);radio.reset();panel.reset();}else if(p!=5)nativeLayer(m,p);const LiveStyle* previous=live;LabelSet* prevLabels=liveLabels;
 if(liveEnabled&&!disabled&&preview&&p<44&&active(m)&&!eligible(m,p)&&workspaceOK()){loadStyle(p);live=&styles[p];liveLabels=(compatible(menuTable(),p)||(p==33&&optionsShape(livePage(p))))?&labels[p]:nullptr;}
 ((Standard)0x5794A0)(m,arg);if(capture)rows.collecting=false;live=previous;liveLabels=prevLabels;}
void __cdecl fontStyleHook(int n){((void(__cdecl*)(int))0x719490)(live&&live->font?int(live->font-1):n);}
void __cdecl rowStyleHook(int n){rows.next();fontStyleHook(n);}
constexpr u32 fontState=0xC71A60;
using Print=void(__cdecl*)(float,float,char*);
bool copyNativeText(RowText& t,float x,float y,const char* text){if(!text||!readable(fontState,fontBytes)||!readable((u32)text,1))return false;u32 n=0;while(n<sizeof(t.text)-1){if(((((u32)text+n)&4095)==0)&&!readable((u32)(text+n),1))return false;if(!text[n])break;t.text[n]=text[n];n++;}if(!readable((u32)(text+n),1)||text[n])return false;t.text[n]=0;t.x=x;t.y=y;copybytes(t.font,(void*)fontState,fontBytes);t.valid=true;return true;}
void saveText(RowText& t,float x,float y,char* text){if(rows.collecting&&(t.valid||!copyNativeText(t,x,y,text)))rows.bad=true;}
void __cdecl rowLabelHook(float x,float y,char* t){if(rows.validRow()){saveText(rows.name[rows.row],x,y,t);if(rows.name[rows.row].valid)rows.labels|=1u<<rows.row;}((Print)0x71A700)(x,y,t);}
void __cdecl rowValueHook(float x,float y,char* t){if(rows.validRow())saveText(rows.value[rows.row],x,y,t);((Print)0x71A700)(x,y,t);}
void __cdecl rowTitleHook(float x,float y,char* t){saveText(rows.title,x,y,t);((Print)0x71A700)(x,y,t);}
void __cdecl rowInfoHook(float x,float y,char* t){saveText(rows.info,x,y,t);((Print)0x71A700)(x,y,t);}
char __cdecl rowHelperHook(float x,float y,char* t){saveText(rows.helper,x,y,t);return ((char(__cdecl*)(float,float,char*))0x71A820)(x,y,t);}
bool queueStyle(RowText& t,TextStyle style,View box,float screenW,bool extension=false,int align=-1,bool wrap=false){if(!textQueue||!t.valid)return false;if(align>=0)style.align=u32(align);if(style.flags&1){u32 c=rd(t.font);style.color=(c&0xff00ff00)|((c&255)<<16)|((c>>16)&255);}else style.color=(style.color&0xffffff)|(rd(t.font)&0xff000000);u32 image=style.labelImage;if(image&&!extension&&textBatch.image(textAtlasData,image,box,style.align))return true;return textBatch.text(textAtlasData,style,t.text,box,screenW,wrap);}
bool queueText(RowText& t,u32 slot,View box,float screenW,bool value=false,bool extension=false,int align=-1,bool wrap=false){if(slot>=atlasRecordCount||(value&&slot>=12))return false;return queueStyle(t,textAtlasData.styles[value?slot+15:slot],box,screenW,extension,align,wrap);}
View anchoredTextBox(RowText& t,View bounds,float x,float y,float h,int& align){align=t.font[26]?2:t.font[25]?1:0;float l=bounds.x,r=bounds.x+bounds.w;if(align==1){float w=x-l;if(r-x<w)w=r-x;if(w<=0)return {};return {x-w,y,w*2,h};}if(align==2)return {l,y,x-l,h};return {x,y,r-x,h};}
void replayText(RowText& t,float x,float y,float width,float height,int align,const WidgetBox* style=nullptr){if(!t.valid)return;copybytes((void*)fontState,t.font,fontBytes);if(style&&style->font)((void(__cdecl*)(int))0x719490)(int(style->font-1));if(style&&style->color){u32 c=rgbToRGBA(style->color,rd(t.font));copybytes((void*)fontState,&c,4);((void(__cdecl*)(int))0x719590)(0);}if(align>=0){float sx,sy;copybytes(&sx,t.font+4,4);copybytes(&sy,t.font+8,4);if(style&&style->scale){sx*=style->scale*.01f;sy*=style->scale*.01f;}u32 n=0;while(t.text[n])n++;float fx=width/(float(n?n:1)*32.0f),fy=height/36.0f;if(sx>fx)sx=fx;if(sy>fy)sy=fy;((void(__cdecl*)(float,float))0x719380)(sx,sy);((void(__cdecl*)(int))0x719610)(align);((void(__cdecl*)(float))0x7194D0)(x+width);((void(__cdecl*)(float))0x7194F0)(x-width);}
 ((Print)0x71A700)(x,y,t.text);}
using RadioDraw=void(__thiscall*)(void*,float,float,float,float,const u32*);
void __fastcall radioSpriteHook(void* self,void*,float x,float y,float w,float h,const u32* c){if(rows.collecting&&rows.page==3){if((u32)self<manager+0xfc||(u32)self>manager+0x128||!c)radio.bad=true;else radio.add(self,x,y,w,h,*c);}((RadioDraw)0x7282C0)(self,x,y,w,h,c);}
using BarDraw=void(__cdecl*)(float,float,u32,u32,float,u32,u32,u32,u32,u32);
using PolyDraw=void(__cdecl*)(float,float,float,float,float,float,float,float,const u32*);
void __fastcall statsPanelHook(void* m,void*){if(rows.collecting&&rows.page==0)panel.invoked=true;((NativeContent)0x574900)(m);}
void __fastcall briefPanelHook(void* m,void*){if(rows.collecting&&rows.page==2)panel.invoked=true;((NativeContent)0x576320)(m);}
void capturePanelText(float x,float y,char* t,u32 role){if(rows.collecting&&(rows.page==0||rows.page==2)){if(panel.textCount>=128)panel.bad=true;else{panel.roles[panel.textCount]=u8(role);auto& q=panel.texts[panel.textCount++];q.valid=false;saveText(q,x,y,t);if(!q.valid)panel.bad=true;}}((Print)0x71A700)(x,y,t);}
void __cdecl panelTextHook(float x,float y,char* t){capturePanelText(x,y,t,0);}
void __cdecl panelValueHook(float x,float y,char* t){capturePanelText(x,y,t,1);}
void __cdecl panelBarHook(float x,float y,u32 w,u32 h,float progress,u32 added,u32 percent,u32 border,u32 c,u32 ac){if(rows.collecting&&rows.page==0){if(panel.barCount>=64)panel.bad=true;else panel.bars[panel.barCount++]={x,y,progress,w&65535,h&255,added,percent,border,c,ac};}((BarDraw)0x728640)(x,y,w,h,progress,added,percent,border,c,ac);}
void __cdecl panelPolyHook(float a,float b,float c,float d,float e,float f,float g,float h,const u32* color){if(rows.collecting&&rows.page==2){if(panel.polyCount>=8||!color)panel.bad=true;else panel.polys[panel.polyCount++]={{a,b,c,d,e,f,g,h},*color};}((PolyDraw)0x7285B0)(a,b,c,d,e,f,g,h,color);}
void replayPanel(View v){u32 p=rows.page;if((p!=0&&p!=2)||!panel.complete(p))return;auto tr=panelTransform(p,v,widgetLayouts[p].box[14]);u8 previous[fontBytes];copybytes(previous,(void*)fontState,fontBytes);
 for(u32 i=0;i<panel.barCount;i++){auto& q=panel.bars[i];float w=tr.sx(float(q.width)),h=tr.sy(float(q.height));if(w<1||h<1||w>65535||h>255)continue;((BarDraw)0x728640)(tr.x(q.x),tr.y(q.y),u32(w),u32(h),q.progress,q.added,q.percentage,q.border,q.color,q.addedColor);}
 for(u32 i=0;i<panel.polyCount;i++){auto& q=panel.polys[i];((PolyDraw)0x7285B0)(tr.x(q.xy[0]),tr.y(q.xy[1]),tr.x(q.xy[2]),tr.y(q.xy[3]),tr.x(q.xy[4]),tr.y(q.xy[5]),tr.x(q.xy[6]),tr.y(q.xy[7]),&q.color);}
 for(u32 i=0;i<panel.textCount;i++){auto& q=panel.texts[i];if(p==2){View box{tr.dst.x+tr.dst.w*.02f,tr.dst.y+tr.dst.h*(.02f+i*.24f),tr.dst.w*.96f,tr.dst.h*.22f};auto st=textAtlasData.styles[14];u32 leading=120;if(textAtlasData.extraCount==4&&i<4){auto& b=textAtlasData.extras[i];box=b.bounds(tr.dst);st=b.style;leading=b.leading;}if(textQueue){if(st.labelImage&&textBatch.image(textAtlasData,st.labelImage,box,st.align))continue;if(textBatch.text(textAtlasData,st,q.text,box,v.w,true,leading,true))continue;} // fallback: preserve native token handling, but position inside the authored rectangle.
 if(textQueue&&i<4){WidgetBox wb{};wb.color=st.color;float x=box.x+(st.align==2?box.w:st.align==1?box.w*.5f:0);replayText(q,x,box.y,box.w,box.h,st.align==1?0:st.align==2?2:1,&wb);continue;}}
 if(textQueue&&p!=2){auto st=textAtlasData.extraCount==2?textAtlasData.extras[panel.roles[i]].style:textAtlasData.styles[14];float y=tr.y(q.y),h=v.w*st.size*.000016f;float maxH=tr.dst.y+tr.dst.h-y;if(p==2){h*=3;for(u32 j=0;j<panel.textCount;j++)if(panel.texts[j].y>q.y+2){float gap=tr.y(panel.texts[j].y)-y;if(gap<maxH)maxH=gap;}}else{for(u32 j=0;j<panel.textCount;j++)if(panel.texts[j].y>q.y+2){float gap=tr.y(panel.texts[j].y)-y;if(gap<maxH)maxH=gap;}}if(h>maxH)h=maxH;int align=0;auto box=anchoredTextBox(q,tr.dst,tr.x(q.x),y,h,align);if(queueStyle(q,st,box,v.w,false,align,false))continue;}copybytes((void*)fontState,q.font,fontBytes);float sx,sy,wrap,centre,right;copybytes(&sx,q.font+4,4);copybytes(&sy,q.font+8,4);copybytes(&wrap,q.font+40,4);copybytes(&centre,q.font+44,4);copybytes(&right,q.font+48,4);((void(__cdecl*)(float,float))0x719380)(tr.sx(sx),tr.sy(sy));((void(__cdecl*)(float))0x7194D0)(tr.x(wrap));((void(__cdecl*)(float))0x7194E0)(tr.sx(centre));((void(__cdecl*)(float))0x7194F0)(tr.x(right));auto& st=widgetLayouts[p].box[14];if(st.color){u32 c=rgbToRGBA(st.color,rd(q.font));copybytes((void*)fontState,&c,4);((void(__cdecl*)(int))0x719590)(0);}if(st.font)((void(__cdecl*)(int))0x719490)(int(st.font-1));if(st.scale)((void(__cdecl*)(float,float))0x719380)(tr.sx(sx)*st.scale*.01f,tr.sy(sy)*st.scale*.01f);((Print)0x71A700)(tr.x(q.x),tr.y(q.y),q.text);}
 ((Flush)0x71A210)();copybytes((void*)fontState,previous,fontBytes);}
void replayRadio(View v){if(rows.page!=3||!radio.complete())return;radioTargets.clear();auto& b=widgetLayouts[3].box[13];StationGrid grid(b.rect(v));for(u32 i=0;i<radio.count;i++){auto q=radio.sprites[i];u32 off=(u32)q.self-manager;bool valid=off>=0xfc&&off<=0x128&&!(off&3);u32 station=valid?1+(off-0xfc)/4:0;View rect{q.x,q.y,q.w,q.h};
 if(valid&&b.placed())rect=grid.at(station);
 if(!textQueue||!textBatch.radioIcon(textAtlasData,station,rect,q.color))((RadioDraw)0x7282C0)(q.self,rect.x,rect.y,rect.w,rect.h,&q.color);if(valid)radioTargets.add(station,rect);else radioTargets.bad=true;}}
void replayPlaced(RowText& t,View v,const WidgetBox& b,u32 slot){if(!t.valid)return;if(b.placed()){auto r=b.rect(v);if(queueText(t,slot,r,v.w,false,false,-1,true))return;replayText(t,r.x,r.y,r.w,r.h,1,&b);}else{int a=0;auto r=anchoredTextBox(t,v,t.x,t.y,v.h*.10f,a);if(!queueText(t,slot,r,v.w,false,false,a,true))replayText(t,t.x,t.y,0,0,-1,&b);}}
void replayRowsNative(View v){u8 previous[fontBytes];copybytes(previous,(void*)fontState,fontBytes);auto& wl=widgetLayouts[rows.page];if(!styles[rows.page].bakedTitle)replayPlaced(rows.title,v,wl.box[12],12);u32 infoSlot=12;for(u32 i=0;i<12;i++)if(rowAction(rows.page,i)==1){infoSlot=i;break;}if(infoSlot<12)replayPlaced(rows.info,v,wl.box[infoSlot],infoSlot);else replayText(rows.info,rows.info.x,rows.info.y,0,0,-1);
 for(u32 i=0;i<surface.count;i++){auto& q=surface.regions[i];u32 styleSlot=q.slot;if(rows.page==33&&composedPixels)styleSlot=composedPlan.styleSlot[i];float x=v.x+q.l*v.w/surface.w,y=v.y+q.t*v.h/surface.h,w=(q.r-q.l)*v.w/surface.w,h=(q.b-q.t)*v.h/surface.h;bool split=rows.value[q.slot].valid||rows.segments[q.slot];bool extension=rows.page==33&&composedPixels&&!(composedPlan.stockMask&(1u<<q.slot));if(!queueText(rows.name[q.slot],styleSlot,{x+w*.025f,y,w*(split?.52f:.95f),h},v.w,false,extension))replayText(rows.name[q.slot],x+w*.025f,y+h*.14f,w*(split?.52f:.93f),h,1,&wl.box[styleSlot]);if(!queueText(rows.value[q.slot],styleSlot,{x+w*.57f,y,w*.405f,h},v.w,true,extension,2))replayText(rows.value[q.slot],x+w*.975f,y+h*.14f,w*.40f,h,2,&wl.box[styleSlot]);}
 for(u32 j=0;j<12;j++)if(rows.page!=33&&rows.page!=7&&!(kNativeHitSlots[rows.page]&(1u<<j))&&rows.name[j].valid&&!(j==infoSlot&&rows.info.valid))replayPlaced(rows.name[j],v,wl.box[j],j);if(rows.helper.valid&&!queueText(rows.helper,13,textAtlasData.helperRect(v),v.w,false,false,2,true)){copybytes((void*)fontState,rows.helper.font,fontBytes);((char(__cdecl*)(float,float,char*))0x71A820)(rows.helper.x,rows.helper.y,rows.helper.text);}((Flush)0x71A210)();copybytes((void*)fontState,previous,fontBytes);replayRadio(v);replayPanel(v);}
void replayRows(Com* d,View v){textQueue=false;textBatch.reset();if(loadText(rows.page)){DrawStatus st{};auto f=textCache.acquire(d,textSurface,&st,cacheEnabled);if(f.texture){textQueue=true;replayRowsNative(v);textQueue=false;bool ok=drawTextBatch(d,f.texture,textBatch,&st);f.finish();if(ok)return;reportHR(st.stage?st.stage:"live text",st.hr);textCache.clear();if(st.restoreFailed){disabled=true;return;}}}replayRowsNative(v);}
void __cdecl fontScaleHook(float x,float y){float f=live?live->scale*.01f:1.0f;((void(__cdecl*)(float,float))0x719380)(x*f,y*f);}
void __cdecl fontLanguageScaleHook(float x,float y){float f=live?live->scale*.01f:1.0f;((void(__cdecl*)(float,float))0x7193A0)(x*f,y*f);}
void __cdecl fontColorHook(u32 c){((void(__cdecl*)(u32))0x719430)(live?tintRGBA(c,live->tint):c);}
char* __fastcall textHook(void* self,void*,const char* key){if(liveLabels){char* s=lookupLabel(*liveLabels,key);if(s)return s;}return ((char*(__thiscall*)(void*,const char*))0x6A0050)(self,key);}
void __cdecl sliderRectHook(const LiveRect* r,const u32* c){using Rect=void(__cdecl*)(const LiveRect*,const u32*);if(rows.collecting)rows.segment(*c);if(live){LiveRect q=resizeSegment(*r,live->sliderHeight);u32 color=sliderRGBA(*c,*live);((Rect)0x727B60)(&q,&color);}else ((Rect)0x727B60)(r,c);}

// Keep native controller/map logic intact. Only the native coordinate consumers
// see the inverse-mapped pointer; the final on-screen cursor stays physical.
KeyOrder capturedOrder{},shownOrder{};
struct ScopedPointer{void* m;int x,y;u8 mode;bool changed=false;ScopedPointer(void* self,View src,View dst,const KeyOrder* order=nullptr):m(self),x(field<int>(self,0xbc)),y(field<int>(self,0xc0)),mode(field<u8>(self,0xb8)){if(!mode)return;int a,b;changed=true;if(inversePointer(src,dst,x,y,a,b)){field<int>(m,0xbc)=a;field<int>(m,0xc0)=order?order->nativeY(b,src):b;}else{field<int>(m,0xbc)=-10000;field<int>(m,0xc0)=-10000;}}
 ~ScopedPointer(){if(changed){field<int>(m,0xbc)=x;field<int>(m,0xc0)=y;}}};
using ExtraInput=char(__thiscall*)(void*,u8*,u8*);
// The presented map remains owned until it is actually replaced or hidden.
bool roadRouting=true;
bool ownMap=true,sharedOverlay=false,externalGPS=false;
bool gpsPlugin(){return GetModuleHandleW(L"SA.GPS.REDUX.asi")||GetModuleHandleW(L"GPS.asi")||GetModuleHandleW(L"GPSLine.asi");}
bool originalMapCanvas(){
 const u8 scale[]={0xd9,5,0x34,0x8b,0x85,0},frame[]={0xe8,0x65,0x1f,0x1b,0};
 return readable(0x57526e,6)&&equalbytes((void*)0x57526e,scale,6)&&readable(0x575bf6,5)&&equalbytes((void*)0x575bf6,frame,5);
}
bool mapPresented(u32 p){return ownMap&&p==5&&visible==5&&specialShown.page==5&&specialShown.dst.w>0&&specialShown.dst.h>0&&!disabled&&preview;}
struct ScopedMapMouse{
 void* m;u8 mode;u8 now[5]{},old[5]{};bool blocked=false,leftOnly=false;
 ScopedMapMouse(void* self,View dst):m(self),mode(field<u8>(self,0xb8)){
  if(!mode){mapDrag={};return;}
  bool inside=mode&&contains(dst,float(field<int>(m,0xbc)),float(field<int>(m,0xc0)));
  if(inside&&!mapDrag.suppress(true,*(u8*)0xb73418!=0,*(u8*)0xb7342c!=0))return;
  if(!inside)mapDrag={};
  if(!readable(0xb73418,5)||!readable(0xb7342c,5))return;
  copybytes(now,(void*)0xb73418,5);copybytes(old,(void*)0xb7342c,5);u8 zero[5]{};
  if(inside){
   // Leave independent wheel and right-click input available.
   *(u8*)0xb73418=*(u8*)0xb7342c=0;leftOnly=true;return;
  }
  copybytes((void*)0xb73418,zero,5);copybytes((void*)0xb7342c,zero,5);field<u8>(m,0xb8)=0;blocked=true;
 }
 ~ScopedMapMouse(){if(leftOnly){*(u8*)0xb73418=now[0];*(u8*)0xb7342c=old[0];}else if(blocked){copybytes((void*)0xb73418,now,5);copybytes((void*)0xb7342c,old,5);field<u8>(m,0xb8)=mode;}}
};
char __fastcall mapInputHook(void* m,void*,u8* a,u8* b){auto native=(ExtraInput)0x5773D0;if((u32)m==manager&&mapPresented(field<u8>(m,0x15d))){ScopedMapMouse mouse(m,specialShown.dst);ScopedPointer ptr(m,specialShown.src,specialShown.dst);return native(m,a,b);}return native(m,a,b);}
char __fastcall keyInputHook(void* m,void*,u8* a,u8* b){auto native=(ExtraInput)0x57EF50;if((u32)m==manager&&specialShown.valid(38,GetTickCount())&&field<u8>(m,0x15d)==38){ScopedPointer ptr(m,specialShown.src,specialShown.dst,&shownOrder);return native(m,a,b);}return native(m,a,b);}
// Special-screen text is scoped strictly to the existing offscreen native capture.
// Preserve per-call native colour/alpha by default (important for binding focus).
struct SpecialTextFrame{bool active=false;View bounds{};u32 count=0;RowText saved[192]{};};SpecialTextFrame specialText{};
void specialPrint(float x,float y,char* t,float widthLimit,u32 role,float sizeFactor=1){if(specialText.active&&specialText.count<192&&readable(fontState,fontBytes)&&!*(u8*)(fontState+27)){auto& q=specialText.saved[specialText.count];q.valid=false;if(copyNativeText(q,x,y,t)&&q.text[0]&&q.text[0]!='*'){auto v=specialText.bounds;float sy=0;copybytes(&sy,q.font+8,4);auto st=role<textAtlasData.extraCount?textAtlasData.extras[role].style:textAtlasData.styles[14];st.size=u32(st.size*sizeFactor+.5f);float h=v.w*st.size*.000016f;float cap=sy*36.f;if(cap>0&&h>cap)h=cap;if(y+h>v.y+v.h)h=v.y+v.h-y;int a=0;auto box=anchoredTextBox(q,v,x,y,h,a);float maxW=v.w*widthLimit;if(box.w>maxW){if(a==2)box.x=x-maxW;else if(a==1)box.x=x-maxW*.5f;box.w=maxW;}
 if(textAtlasData.page==38&&role<2){u32 mode=field<u8>((void*)manager,0xb7);bool joy=field<u8>((void*)manager,0xd0)!=0;int row=keyRowIndex(mode,joy,y,v);if(row>=0){if(textAtlasData.extraCount==110)st=textAtlasData.extras[4+2*row+role].style;box=keyTextBox(mode,joy,v,x,y,role==1);if(textAtlasData.extraCount==110)box=shiftKeyBox(box,v,textAtlasData.extras[4+2*row+role].rect,role==1);a=0;if(st.flags&1){st.flags=0;st.color=0xffeeeeee;} // native dark labels are intentionally replaced by theme contrast
 // Preserve actual blink/rebind behavior (native call may be omitted); label alpha is cosmetic.
 if(role==0)q.font[3]=255;
 }}
 if(queueStyle(q,st,box,v.w,false,a,false)){specialText.count++;return;}}}((Print)0x71A700)(x,y,t);}
// Verified native rectangle sites: retain exact hit geometry; theme controls panel and highlight colors.
void __cdecl keyPanelRect(const float* r,const u32* c){if(specialText.active&&textAtlasData.page==38&&r&&c){u32 color=widgetLayouts[38].box[14].color;u32 rgba=rgbToRGBA(color?color:0xff24292e,0xff000000);((void(__cdecl*)(const float*,const u32*))0x727B60)(r,&rgba);}else ((void(__cdecl*)(const float*,const u32*))0x727B60)(r,c);}
void __cdecl keyHighlightRect(const float* r,const u32* c){if(specialText.active&&textAtlasData.page==38&&r&&c){u32 rgba=rgbToRGBA(styles[38].selection,0xff000000); // subdued selection fill avoids washing out white glyphs
 rgba=(rgba&0xff000000)|((rgba&0xfefefe)>>1);((void(__cdecl*)(const float*,const u32*))0x727B60)(r,&rgba);}else ((void(__cdecl*)(const float*,const u32*))0x727B60)(r,c);}

void __cdecl specialMapTextHook(float x,float y,char* t){specialPrint(x,y,t,.8f,0);}
LegendTransform legendTransform{};
bool scaleRows=false,inLegendRow=false,inLegendWindow=false;
u32 legendSites=0;
void legendPrint(float x,float y,char* text,bool title){
 auto& tr=legendTransform;
 float sx,sy;
 copybytes(&sx,(void*)(fontState+4),4);copybytes(&sy,(void*)(fontState+8),4);
 auto set=(void(__cdecl*)(float,float))0x719380;
 set(sx*tr.k,sy*tr.k);
 if(title)((Print)0x71A700)(tr.left+(x-tr.left)*tr.k,tr.top+(y-tr.top)*tr.k,text);
 else specialPrint(tr.x(x),tr.y(y),text,.30f*tr.k,1,tr.k);
 set(sx,sy);
}
void __cdecl legendTitleHook(float x,float y,char* t){
 if(inLegendWindow)legendPrint(x,y,t,true);
 else ((Print)0x71A700)(x,y,t);
}
void __cdecl specialLegendTextHook(float x,float y,char* t){
 if(inLegendRow)legendPrint(x,y,t,false);
 else specialPrint(x,y,t,.30f,1);
}
void __cdecl legendRectHook(const LiveRect* r,const u32* color){
 auto draw=(void(__cdecl*)(const LiveRect*,const u32*))0x727B60;
 if(!inLegendRow||!r){draw(r,color);return;}
 auto scaled=legendTransform.rect(*r);draw(&scaled,color);
}
void __cdecl legendPolygonHook(float a,float b,float c,float d,float e,float f,float g,float h,const u32* color){
 auto draw=(void(__cdecl*)(float,float,float,float,float,float,float,float,const u32*))0x7285B0;
 auto& tr=legendTransform;
 if(inLegendRow)draw(tr.x(a),tr.y(b),tr.x(c),tr.y(d),tr.x(e),tr.y(f),tr.x(g),tr.y(h),color);
 else draw(a,b,c,d,e,f,g,h,color);
}
void __cdecl specialKeyTextHook(float x,float y,char* t){specialPrint(x,y,t,.42f,0);}
void __cdecl specialKeyValueHook(float x,float y,char* t){specialPrint(x,y,t,.42f,1);}
void __cdecl specialKeyHeadingHook(float x,float y,char* t){specialPrint(x,y,t,.42f,2);}
void __cdecl specialKeyHelpHook(float x,float y,char* t){specialPrint(x,y,t,.65f,3);}
void fallbackSpecialText(){u8 prev[fontBytes];copybytes(prev,(void*)fontState,fontBytes);for(u32 i=0;i<specialText.count;i++){auto& q=specialText.saved[i];copybytes((void*)fontState,q.font,fontBytes);((Print)0x71A700)(q.x,q.y,q.text);}((Flush)0x71A210)();copybytes((void*)fontState,prev,fontBytes);}
// Only the verified PrintMap capture may enable these presentation changes.
const LiveStyle* mapAppearance=nullptr;
LegendFlow legendFlow{};LegendOffset legendShift{};bool legendWindowInstalled=false,legendRowsInstalled=false;
struct ScopedMapAppearance{
 void* m;u8 legend;const LiveStyle* prev;
 ScopedMapAppearance(void* self,const LiveStyle* style):m(self),legend(field<u8>(self,0x4a)),prev(mapAppearance){
  mapAppearance=style;legendShift={};scaleRows=false;
  if(style&&(style->mapFlags&1))field<u8>(m,0x4a)=0;
 }
 ~ScopedMapAppearance(){if(mapAppearance&&(mapAppearance->mapFlags&1))field<u8>(m,0x4a)=legend;mapAppearance=prev;}
};
void __cdecl mapBlipsHook(){
 if(!mapAppearance||!(mapAppearance->mapFlags&2))((void(__cdecl*)())0x588050)();
 if(mapAppearance)artwork.flush();
}
View worldMap{};
void mainTerrain();
Guide waypointGuide(View src,View dst);
void __cdecl terrainPass(){
 // Mirror PrintMap's conditional skip before the overlay call.
 if(sharedOverlay&&!*(u8*)0xba8270&&*(u8*)(0xba6748+0x78))return;
 if(mapAppearance&&(mapAppearance->mapMode&14))mainTerrain();
}
// Shared overlay mode leaves plugin-sdk's DrawRadarOverlay event untouched.
// The original five-byte AL load precedes TEST AL,AL. Both paths join here.
__declspec(naked) void sharedTerrain(){
 __asm {
  pushfd
  pushad
  call terrainPass
  popad
  popfd
  mov al, byte ptr ds:[0xBA8270]
  ret
 }
}
void __cdecl mapGangsHook(bool always){
 terrainPass();
 if(!mapAppearance||!(mapAppearance->mapFlags&4))((void(__cdecl*)(bool))0x586650)(always);}
void drawMapIcon(void* sprite,const LiveRect* r,const u32* c,bool legend){
 using DrawSprite=void(__thiscall*)(void*,const LiveRect*,const u32*);
 auto native=(DrawSprite)0x728350;
 if(!mapAppearance||!r||!c){native(sprite,r,c);return;}
 auto& s=*mapAppearance;
 if(!legend&&s.hidesRadar((u32)sprite))return;
 RadarStyle icon=legend?s.legendIconDefault():radarTable.lookup((u32)sprite,{s.mapIconScale,s.mapIconOpacity,s.mapIconTint});
 const u8* tile=artwork.frame.texture?artwork.sheet.icon((u32)sprite):nullptr;
 if(!inLegendRow&&!tile&&icon.scale==100&&icon.opacity==100&&icon.tint==0xffffff){native(sprite,r,c);return;}
 LiveRect rect=scaleMapIcon(legend&&inLegendRow?legendTransform.rect(*r):*r,icon.scale);
 u32 color=radarOpacity(tintRGBA(*c,icon.tint),icon.opacity);
 if(tile){
  float top=rect.y1<rect.y2?rect.y1:rect.y2;
  View dst{rect.x1,top,rect.x2-rect.x1,(rect.y1>rect.y2?rect.y1:rect.y2)-top};
  u32 argb=(color&0xff00ff00)|((color&255)<<16)|((color>>16)&255);
  if(artwork.replace(sprite,rect,color,dst,SpriteSheet::src(tile),argb))return;
 }
 native(sprite,&rect,&color);
}
void __fastcall mapRadarIconHook(void* sprite,void*,const LiveRect* r,const u32* c){drawMapIcon(sprite,r,c,false);}
void __fastcall mapLegendIconHook(void* sprite,void*,const LiveRect* r,const u32* c){drawMapIcon(sprite,r,c,true);}
// These hooks affect only the native menu-map capture, never the gameplay radar.
void __cdecl mapTerrainVerticesHook(const LiveRect* r,const u32* a,const u32* b,const u32* c,const u32* d){
 auto native=(void(__cdecl*)(const LiveRect*,const u32*,const u32*,const u32*,const u32*))0x727420;
 if(!mapAppearance||mapAppearance->terrainTint==0xffffff||!a||!b||!c||!d){native(r,a,b,c,d);return;}
 u32 ca=tintRGBA(*a,mapAppearance->terrainTint),cb=tintRGBA(*b,mapAppearance->terrainTint),cc=tintRGBA(*c,mapAppearance->terrainTint),cd=tintRGBA(*d,mapAppearance->terrainTint);
 native(r,&ca,&cb,&cc,&cd);
}
void __fastcall mapTerrainSpriteHook(void* sprite,void*,const LiveRect* r,const u32* c){
 auto native=(void(__thiscall*)(void*,const LiveRect*,const u32*))0x728350;
 if(!mapAppearance||mapAppearance->terrainTint==0xffffff||!c){native(sprite,r,c);return;}
 u32 color=tintRGBA(*c,mapAppearance->terrainTint);native(sprite,r,&color);
}
void __cdecl mapWaterRectHook(const LiveRect* r,const u32* c){
 auto native=(void(__cdecl*)(const LiveRect*,const u32*))0x727B60;
 if(!mapAppearance||!(mapAppearance->terrainFlags&0x100)||!c){native(r,c);return;}
 u32 color=mapWaterRGBA(*c,*mapAppearance);native(r,&color);
}
void __cdecl mapUnrevealedRectHook(const LiveRect* r,const u32* c){
 auto native=(void(__cdecl*)(const LiveRect*,const u32*))0x727B60;
 if(!mapAppearance||!(mapAppearance->terrainFlags&0x600)||!c){native(r,c);return;}
 u32 color=mapUnrevealedRGBA(*c,*mapAppearance);native(r,&color);
}
void __fastcall mapLegendWindowHook(void* m,void*,const LiveRect* r,char* title,u32 fade,u32 color,u32 mode,u32 drawBox){
 using Native=void(__thiscall*)(void*,const LiveRect*,char*,u32,u32,u32,u32);
 auto native=(Native)0x573EE0;
 if(!mapAppearance||!legendWindowInstalled||!legendRowsInstalled||!r){native(m,r,title,fade,color,mode,drawBox);return;}
 artwork.flush();
 legendFlow.reset();legendShift=legendOffset(*r,specialText.bounds,mapAppearance->legendX,mapAppearance->legendY);
 scaleRows=legendSites==9&&legendTransform.fit(*r,specialText.bounds,mapAppearance->legendPanel,mapAppearance->legendX,mapAppearance->legendY,(mapAppearance->mapMode&1)!=0);
 LiveRect shifted=scaleRows?legendTransform.rect(*r):shiftLegend(*r,legendShift);
 if(mapAppearance->legendFlags&0x100)color=rgbToRGBA(mapAppearance->legendFill,color);
 if(mapAppearance->legendFlags&0x200)color=(color&0xffffff)|((mapAppearance->legendFlags&255)<<24);
 inLegendWindow=scaleRows;native(m,&shifted,title,fade,color,mode,drawBox);inLegendWindow=false;
}
void __cdecl mapLegendRowHook(int x,int y,int id){
 if(mapAppearance&&legendWindowInstalled&&legendRowsInstalled&&legendShift.valid){bool hidden=hiddenLegendRow(*mapAppearance,id);
  if(mapAppearance->compactLegend){if(!legendFlow.place(x,y,hidden))return;}
  else if(hidden)return;
  if(scaleRows)inLegendRow=true;
  else{x+=legendShift.x;y+=legendShift.y;}}
 ((void(__cdecl*)(int,int,int))0x5828A0)(x,y,id);inLegendRow=false;
}
void captureSpecial(void* m,u32 p,NativeContent native){if(field<u8>(m,0x15d)!=p||!mapEnabled||mapCaptureFailed[p==38]||disabled||!preview||!active(m)||!workspaceOK()||!(p==5?mapInputInstalled:keyInputInstalled)||!compatible(menuTable(),p)){native(m);return;}loadStyle(p);auto& style=styles[p];auto& box=widgetLayouts[p].box[14];if((p==5&&!style.map)||(p==38&&!box.placed())||!load(p,3)){native(m);return;}Com* d=getDevice();auto pr=probe(d);if(pr.error||pr.viewport.X||pr.viewport.Y||pr.viewport.Width!=*(u32*)0xC17044||pr.viewport.Height!=*(u32*)0xC17048){native(m);return;}View v{0,0,float(pr.viewport.Width),float(pr.viewport.Height)};View dest=p==5?mapView(v,style,widgetLayouts[p].effects.stretch()):fitViewport(v,box.rect(v));if(!(dest.w>0&&dest.h>0)){native(m);return;}((Flush)0x71A210)();DrawStatus textStatus{};FrameTexture tf{};if(loadText(p))tf=textCache.acquire(d,textSurface,&textStatus,cacheEnabled);auto result=captureMap(d,pr.viewport,dest,[&](){capturedOrder.n=0;
 if(p==38&&tf.texture)capturedOrder.build(textAtlasData,field<u8>(m,0xb7),field<u8>(m,0xd0)!=0);
 worldMap={};
 ScopedPointer ptr(m,mapWindow(v,p==5&&(style.mapMode&1)),dest,p==38?&capturedOrder:nullptr);specialText.active=tf.texture!=nullptr;specialText.bounds=v;specialText.count=0;textQueue=specialText.active;textBatch.reset();{ScopedMapAppearance appearance(m,p==5?&style:nullptr);if(p==5)artwork.begin(d);native(m);if(p==5)artwork.end();}specialText.active=false;textQueue=false;((Flush)0x71A210)();if(tf.texture&&!drawTextBatch(d,tf.texture,textBatch,&textStatus)&&!textStatus.restoreFailed)fallbackSpecialText();},&specialTexture,p==5&&style.mapBackground?style.mapBackground:(box.color?box.color:0xff16191du));tf.finish();if(textStatus.restoreFailed){disabled=true;reportHR("special text state restoration",textStatus.hr);}if(result.restoreFailed){disabled=true;reportHR("special target restoration",result.hr);return;}if(!result.invoked){native(m);return;}if(result.drawn&&specialTexture){specialCaptured=p;specialSource=v;specialDest=dest;}else{mapCaptureFailed[p==38]=true;reportHR("special capture",result.hr);}}
void __fastcall mapHook(void* m,void*){
 if(ownMap&&visible!=5){
  externalGPS=gpsPlugin();
  if(!originalMapCanvas()){
   ownMap=false;debug("MenuForge: external map canvas detected, retaining native projection and input\n");
  }
 }
 if(!ownMap){((NativeContent)0x575130)(m);return;}
 captureSpecial(m,5,(NativeContent)0x575130);
}
void __fastcall controlHook(void* m,void*){captureSpecial(m,38,(NativeContent)0x57F300);}
bool finishSpecial(void* m,u32 p){if(specialCaptured!=p||!specialTexture)return false;Com* d=getDevice();if(!d)return false;((Flush)0x71A210)();DrawStatus st{};bool full=p==5&&(styles[p].mapMode&1);
 View src=mapWindow(specialSource,full);
 View crop{src.x/specialSource.w,src.y/specialSource.h,src.w/specialSource.w,src.h/specialSource.h};
 Guide guide{};
 if(p==5&&(styles[p].mapMode&10)&&!legendShift.valid&&worldMap.w>0)guide=waypointGuide(src,specialDest);
 bool skipBase=full&&!widgetLayouts[5].effects.active();
 auto f=skipBase?FrameTexture{}:textureCache.acquire(d,surface,&st,cacheEnabled);bool mouse=field<u8>(m,0xb8)!=0;int mx=mouse?field<int>(m,0xbc):-1,my=mouse?field<int>(m,0xc0):-1;int selected=p==5&&hit(surface,specialSource,float(mx),float(my),1)==0?0:-1;bool ok=skipBase||(f.texture&&draw(d,f.texture,specialSource,surface,selected,mx,my,&st,styles[p].selection));f.finish();Surface panel{};panel.w=u32(specialSource.w);panel.h=u32(specialSource.h);PanelBand bands[30];u32 count=p==38?capturedOrder.slices(bands):0;
 if(ok)ok=draw(d,specialTexture,specialDest,panel,-1,mx,my,&st,0xffffcc66,255,nullptr,nullptr,0,0,bands,count,0,0,1,nullptr,{}, {},{},nullptr,p==5?&widgetLayouts[p].effects:nullptr,crop,false,guide);if(st.effectsUnavailable)reportMapShader(st.effectsHR);if(!ok){reportHR(st.stage?st.stage:"special composition",st.hr);if(!st.restoreFailed){DrawStatus fallback{};draw(d,specialTexture,specialSource,panel,-1,-1,-1,&fallback);if(fallback.restoreFailed)disabled=true;}else disabled=true;mapCaptureFailed[p==38]=true;hide();return false;}if(p==38)shownOrder=capturedOrder;specialShown={p,GetTickCount(),src,specialDest};visible=p;visibleRows=false;presentedMask=p==5?1:0;presentedDynamic=false;view=specialSource;stamp=GetTickCount();if(lastPresented!=p)detail("MenuForge: special viewport rendered ","page",p);lastPresented=p;return true;}
// Measure to the world position, independent of the marker's edge padding.
MapDot guideDot(View r,float x,float y){
 if(!(r.w>0&&r.h>0&&x>=-2990&&x<=2990&&y>=-2990&&y<=2990))return {};
 return {r.x+(.5f+x/5980)*r.w,r.y+(.5f-y/5980)*r.h,1,0,true};
}
#include "driving.hpp"
struct RoadPosition {float x,y,z;};
static RoadPosition origin{},destination{};
static RoadPath routePath{};
static u32 lastRouteHandle=0;
static const RoadPath* findRoad(){
 // Only on the game thread, with a live outdoor player and validated CODEWAY.
 // DoPathSearch uses global scratch. Never run it beside a known GPS provider.
 static RoadPosition start{},end{};
 static u32 lastSearch=0;
 u32 handle=*(u32*)(manager+0x2c),now=GetTickCount();
 float dx=origin.x-start.x,dy=origin.y-start.y;
 bool same=handle==lastRouteHandle&&destination.x==end.x&&destination.y==end.y;
 if(!roadRefresh(same,routePath,now-lastSearch,dx*dx+dy*dy,{origin.x,origin.y},origin.z-start.z))return routePath.count?&routePath:nullptr;
 start=origin;end=destination;lastRouteHandle=handle;lastSearch=now;routePath.count=0;
 const u8 sig[]={0x51,0x8b,0x44,0x24,0x3c,0x85,0xc0,0x53};
 const u8 pool[]={0x8b,0x94,0x8e,4,8,0,0};
 if(!readable(0x4515d0,64)||!equalbytes((void*)0x4515d0,sig,8)||
    !equalbytes((void*)0x4515fd,pool,7)||!readable(0x96f854,256)||
    !(origin.z>-2000&&origin.z<5000))return nullptr;
 static u32 ids[RoadPath::Max];
 short count=0;float distance=0;
 using Search=void(__thiscall*)(void*,int,RoadPosition,u32,RoadPosition,u32*,short*,int,float*,float,u32*,float,int,u32,int,int);
 ((Search)0x4515d0)((void*)0x96f050,0,origin,0xffffffffu,destination,ids,&count,RoadPath::Max,&distance,500.f,nullptr,999999.f,1,0xffffffffu,0,0);
 auto lookup=[](u32 area,u32 index)->const u8*{
  u32 base=((u32*)0x96f854)[area];
  if(!base||base>0xffffffffu-28*(index+1))return nullptr;
  u32 p=base+28*index;
  return readable(p,28)?(const u8*)p:nullptr;
 };
 if(!decodeRoad(routePath,ids,count,lookup))return nullptr;
 return &routePath;
}
MapDot currentOverviewDot(u32 p,const LiveStyle& style,View v,View area={},View uv={0,0,1,1}){
 if((p!=41&&area.w<=0)||!(style.overviewFlags&1)||!style.overviewSize||(!mapEnabled&&p!=5))return {};
 // The supplied Hoodlum dump proves the hidden output pointer ABI and entry bytes.
 const u8 sig[]={0x8b,0x44,0x24,0x08,0x33,0xd2,0x3b,0xc2};
 if(!readable(0x56e010,sizeof(sig))||!equalbytes((void*)0x56e010,sig,sizeof(sig))||
    !readable(0xb7cd98,4)||!readable(0xb72914,4)||!readable(0xa444a1,4))return {};
 if(!*(u32*)0xb7cd98||*(u32*)0xb72914||*(u8*)0xa444a1||*(u8*)0xa444a4)return {};
 float pos[3]{};
 ((void(__cdecl*)(float*,int))0x56e010)(pos,0);
 if(p==5&&area.w>0){origin={pos[0],pos[1],pos[2]};return guideDot(area,pos[0],pos[1]);}
 if(area.w>0)return mapPreviewDot(area,pos[0],pos[1],style.overviewSize,style.overviewColor,uv);
 return mapOverviewDot(surface,v,pos[0],pos[1],style.overviewSize,style.overviewColor,style.overviewBorder,(style.overviewFlags&8)!=0,style.overviewZoom,style.overviewPanX,style.overviewPanY);
}
MapDot currentWaypointDot(u32 p,const LiveStyle& style,View v,View area={},View uv={0,0,1,1}){
 if((p!=41&&area.w<=0)||!(style.overviewFlags&2)||!style.overviewSize||(!mapEnabled&&p!=5))return {};
 // Native map input stores the CRadar handle, then assigns sprite 41 (CODEWAY).
 const u8 sig[]={0x89,0x46,0x2c,0xe8,0x8e,0xc7,0x00,0x00};
 const u8 traceSig[]={0xa0,0x15,0x87,0xba,0x00,0x53,0x56};
 if(!readable(0x5775da,sizeof(sig))||!equalbytes((void*)0x5775da,sig,sizeof(sig))||
    !readable(0x583820,sizeof(traceSig))||!equalbytes((void*)0x583820,traceSig,sizeof(traceSig))||
    !readable(manager+0x2c,4)||!readable(0xb7cd98,4)||!readable(0xb72914,4)||!readable(0xa444a1,4))return {};
 if(!*(u32*)0xb7cd98||*(u32*)0xb72914||*(u8*)0xa444a1||*(u8*)0xa444a4)return {};
 u32 handle=*(u32*)(manager+0x2c),index=handle&0xffff;
 if(!handle||index>=175||!(handle>>16))return {};
 u32 address=0xba86f0+40*index;
 if(!readable(address,40))return {};
 u8 trace[40];copybytes(trace,(void*)address,40);
 float x=0,y=0;
 if(!decodeWaypoint(handle,trace,40,x,y))return {};
 if(p==5&&area.w>0){destination={x,y,0};return guideDot(area,x,y);}
 if(area.w>0)return mapPreviewDot(area,x,y,style.overviewSize,style.overviewWaypointColor,uv);
 return mapOverviewDot(surface,v,x,y,style.overviewSize,style.overviewWaypointColor,style.overviewBorder,(style.overviewFlags&8)!=0,style.overviewZoom,style.overviewPanX,style.overviewPanY);
}
const MapDotList* currentOverviewBlips(u32 p,const LiveStyle& style,View v,View area={},View uv={0,0,1,1}){
 if((p!=41&&area.w<=0)||!(style.overviewFlags&4)||!mapEnabled)return nullptr;
 // Guard the original DrawBlips trace loop and native visibility predicates.
 const u8 traceSig[]={0xbf,0x14,0x87,0xba,0x00,0xeb,0x03};
 const u8 displaySig[]={0xe9,0xfb,0x44,0xe8,0xff};
 const u8 filterSig[]={0x85,0xc0,0x75,0x73,0x6a,0xff};
 const u8 thunkSig[]={0x9c,0xf8,0xa1,0xb8,0x08,0x56,0x01,0x13,0x05,0x9d,0xf5,0x52,0x00,0x8b,0x00,0x9d,0xe9,0xf0,0xba,0x17,0x00};
 const u8 zoneSig[]={0xd9,0x44,0x24,0x04,0x56,0xd8,0x05,0x94,0x9a,0x85,0x00};
 if(!readable(0x588306,sizeof(traceSig))||!equalbytes((void*)0x588306,traceSig,sizeof(traceSig))||
    !readable(0x583b40,sizeof(displaySig))||!equalbytes((void*)0x583b40,displaySig,sizeof(displaySig))||
    !readable(0x408040,sizeof(thunkSig))||!equalbytes((void*)0x408040,thunkSig,sizeof(thunkSig))||
    !readable(0x583b45,sizeof(filterSig))||!equalbytes((void*)0x583b45,filterSig,sizeof(filterSig))||
    !readable(0xba86f0,175*40)||!readable(0xb7cd98,4)||!readable(0xb7cd74,1)||!readable(0xb72914,4)||!readable(0xa444a1,4)||
    !readable(0x15608b8,4)||!readable(0x52f59d,4))return nullptr;
 // DisplayThisBlip resolves a Hoodlum-obfuscated global and uses player-in-focus.
 // Fail closed on a modified pointer or non-single-player focus.
 if(*(u8*)0xb7cd74||!readable(*(u32*)0x15608b8+*(u32*)0x52f59d,4))return nullptr;
 u32 ped=*(u32*)0xb7cd98;
 if(!ped||!readable(ped,0x30)||*(u8*)(ped+0x2f)||*(u32*)0xb72914||*(u8*)0xa444a1||*(u8*)0xa444a4)return nullptr;
 bool zoneReady=readable(0x572130,sizeof(zoneSig))&&equalbytes((void*)0x572130,zoneSig,sizeof(zoneSig))&&readable(0xba372c,104);
 bool allZones=zoneReady&&*(u32*)0xba372c>=80;
 u8 visibleSprite[64]{};
 static MapDotList points{};points.clear();
 for(u32 i=0;i<175;i++){
  OverviewBlip b;if(!decodeOverviewBlip((const u8*)(0xba86f0+i*40),40,style.overviewMaskLow,style.overviewMaskHigh,b))continue;
  if(!visibleSprite[b.sprite])visibleSprite[b.sprite]=((char(__cdecl*)(int,signed char))0x583b40)(int(b.sprite),-99)?1:2;
  if(visibleSprite[b.sprite]!=1)continue;
  if(b.revealGate&&!allZones&&(!zoneReady||!((char(__cdecl*)(float,float))0x572130)(b.x,b.y)))continue;
  points.add(area.w>0?mapPreviewDot(area,b.x,b.y,style.overviewBlipSize,style.overviewBlipColor,uv):mapOverviewDot(surface,v,b.x,b.y,style.overviewBlipSize,style.overviewBlipColor,style.overviewBorder,(style.overviewFlags&8)!=0,style.overviewZoom,style.overviewPanX,style.overviewPanY));
 }
 return &points;
}
// Borrow the same native map texture used by PrintMap's overview branch.
// No PrintMap invocation, streaming requests, radar globals, or menu-state writes.
Com* nativePreviewTexture(Com* d){
 // The next call is itself an optional terrain hook; validate the unchanged LEA.
 const u8 spriteSig[]={0x8d,0x8f,0x48,0x01,0x00,0x00};
 const u8 extSig[]={0xa1,0xe0,0xe9,0xb4,0x00,0x8d,0x34,0x10};
 const u8 bindSig[]={0x8b,0x2e,0x55,0x51,0x50,0xff,0x92,0x04,0x01,0x00,0x00};
 if(!d||!readable(0x5759c3,sizeof(spriteSig))||!equalbytes((void*)0x5759c3,spriteSig,sizeof(spriteSig))||
    !readable(0x7fdcdb,sizeof(extSig))||!equalbytes((void*)0x7fdcdb,extSig,sizeof(extSig))||
    !readable(0x7fde09,sizeof(bindSig))||!equalbytes((void*)0x7fde09,bindSig,sizeof(bindSig))||!readable(0xb4e9e0,4)||!readable(manager+0x148,4))return nullptr;
 u32 off=*(u32*)0xb4e9e0,texture=*(u32*)(manager+0x148);
 if(off<52||off>4096||!texture||!readable(texture,4))return nullptr;
 u32 raster=*(u32*)texture;
 if(!raster||raster>0xffffffffu-off-8||!readable(raster,20)||*(u32*)raster!=raster||!readable(raster+off,8))return nullptr;
 u32 w=*(u32*)(raster+12),h=*(u32*)(raster+16);
 if(!w||!h||w>4096||h>4096||w!=h||*(u32*)(raster+off+4))return nullptr;
 auto* t=*(Com**)(raster+off);
 if(!t||!readable((u32)t,4)||!t->v||!readable((u32)t->v,22*4))return nullptr;
 if(call(t,10)!=3)return nullptr; // D3DRTYPE_TEXTURE, not a surface or cube.
 Com* owner=nullptr;HRESULT hr=call(t,3,&owner);bool same=!failed(hr)&&owner==d;release(owner);
 return same?t:nullptr;
}
// Static native overview is immutable while loaded. Cache keyed BGRA in
// MANAGED or SYSTEMMEM; no GPU readback on subsequent frames.
struct PreviewKeyCache {
 Com* owner=nullptr;Com* source=nullptr;Com* staging=nullptr;bool managed=false;u32 w=0,h=0;MapEffects last{};bool attempted=false;
 void clear(){release(staging);staging=nullptr;source=nullptr;owner=nullptr;attempted=false;}
 bool same(Com* d,Com* t,const MapEffects& e){return owner==d&&source==t&&((last.flags^e.flags)&6)==0&&last.key==e.key&&last.tolerance==e.tolerance&&last.waterAlpha==e.waterAlpha&&last.replacement==e.replacement;}
 bool fromPixels(Com* d,const Surface& s,const u32* pixels,const MapEffects& e,bool authored){
  u32 n=s.w*s.h;u32* work=(u32*)alloc(n*4);if(!work)return false;
  bool ok=true;
  if(authored||!e.hasWater())copybytes(work,pixels,n*4);
  else if(!e.tolerance){for(u32 i=0;i<n;i++)work[i]=keyMapPixel(pixels[i],e);}
  else {auto* mask=(u8*)alloc(n);auto* queue=(u32*)alloc(n*4);ok=mask&&queue&&mapQualityMask(pixels,work,mask,queue,s.w,s.h,e);freebuf(mask);freebuf(queue);}
  if(!ok){freebuf(work);return false;}
  Surface out=s;u32* scaled=nullptr;
  if(previewUpscale&&s.w<=512&&s.h<=512){scaled=(u32*)alloc(n*16);if(scaled){u32* filtered=authored?nullptr:(u32*)alloc(n*4);if(filtered)mapDeblock(work,filtered,s.w,s.h);mapScale2HQ(filtered?filtered:work,scaled,s.w,s.h);freebuf(filtered);out.w*=2;out.h*=2;}}
  u32* result=scaled?scaled:work;mapBleed(result,out.w,out.h);out.pixels=(const u8*)result;
  staging=makeTexture(d,out,1,nullptr);managed=staging!=nullptr;if(!staging)staging=makeTexture(d,out,2,nullptr);
  ok=staging&&fillTexture(staging,out,nullptr);freebuf(scaled);freebuf(work);
  if(!ok){release(staging);staging=nullptr;return false;}w=out.w;h=out.h;return true;
 }
 bool fromRows(Com* d,const Surface& s,const Lock& l,u32 format,const MapEffects& e){
  u32* decoded=(u32*)alloc(s.w*s.h*4);if(!decoded)return false;
  MapEffects opaque{};bool ok=keyMapRows(l.pixels,l.pitch,format,decoded,s.w*4,s.w,s.h,opaque)&&fromPixels(d,s,decoded,e,false);freebuf(decoded);return ok;
 }
 FrameTexture frame(Com* d,View uv){Surface s{};s.w=w;s.h=h;return staging?(managed?FrameTexture{staging,false}:FrameTexture{copyToGPU(d,staging,s,nullptr,uv),true}):FrameTexture{};}
 FrameTexture acquire(Com* d,Com* t,const MapEffects& e,View uv){
  if(!same(d,t,e)){clear();owner=d;source=t;last=e;}
  Surface s{};s.w=w;s.h=h;
  if(staging)return frame(d,uv);
  if(attempted)return {nullptr,false};attempted=true;
  // D3DSURFACE_DESC is 8 DWORDs. Render the source once to an ARGB8 target
  // to handle compressed, paletted, non-lockable and modded texture formats.
  u32 desc[8]{};HRESULT dh=call(t,17,0u,desc);if(failed(dh)||!desc[6]||!desc[7]||desc[6]>2048||desc[7]>2048){detail("MenuForge: preview texture description unavailable ","HRESULT",u32(dh));return {nullptr,false};}w=desc[6];h=desc[7];s.w=w;s.h=h;
  if(!e.hasWater()&&(w>512||h>512))return {};
  Lock direct{};if(!failed(call(t,19,0u,&direct,(void*)nullptr,0x10u))){bool ok=fromRows(d,s,direct,desc[0],e);call(t,20,0u);if(ok){report("MenuForge: native map HQ cache ready (direct lock)\n");return frame(d,uv);}}
  auto pr=probe(d);if(pr.error)return {nullptr,false};Com* capture=nullptr;bool drawn=false;View dst{0,0,float(w),float(h)};
  auto result=captureMap(d,pr.viewport,dst,[&](){DrawStatus st{};drawn=draw(d,t,dst,s,-1,-1,-1,&st);if(st.restoreFailed)disabled=true;},&capture,0xff000000,w,h);
  if(result.restoreFailed)disabled=true;
  if(!drawn||!capture||result.restoreFailed){release(capture);detail("MenuForge: preview key capture unavailable ","HRESULT",u32(result.hr));return {nullptr,false};}
  Com* rt=nullptr;Com* sys=nullptr;HRESULT hr=call(capture,18,0u,&rt);if(!failed(hr)&&rt)hr=call(d,36,w,h,21u,2u,&sys,(void*)nullptr);if(!failed(hr)&&sys)hr=call(d,32,rt,sys);
  if(!failed(hr)&&sys){Lock l{};hr=call(sys,13,&l,(void*)nullptr,0x10u);if(!failed(hr)){
   fromRows(d,s,l,21u,e);
   call(sys,14);
  }}release(sys);release(rt);release(capture);
  if(!staging){detail("MenuForge: native preview water-key cache unavailable ","HRESULT",u32(hr));return {nullptr,false};}
  report("MenuForge: native map HQ cache ready (render/readback)\n");return frame(d,uv);
 }
} previewKeyCache,previewArtCache;
u32 previewArtPage=44;
FrameTexture customPreviewArt(Com* d,u32 p,View uv){
 if(previewArtPage!=p||previewArtCache.owner!=d){previewArtCache.clear();previewArtPage=p;previewArtCache.owner=d;
  wchar_t fn[260];u32 n=0;u8* b=nullptr;if(path(fn,L"map-preview.hmp",p))b=readfile(fn,16+2048*2048*4,n);
  if(b){Surface art{};if(readMapArt(b,n,art)&&previewArtCache.fromPixels(d,art,(const u32*)art.pixels,MapEffects{},true))report("MenuForge: authored map preview ready (PNG alpha)\n");else report("MenuForge: invalid or unavailable authored map preview; native fallback\n");freebuf(b);}
 }
 return previewArtCache.frame(d,uv);
}
// Both terrain paths converge at the verified gang-overlay call.
void mainTerrain(){
 void* m=(void*)manager;
 float z=field<float>(m,0x64),x=field<float>(m,0x68),y=field<float>(m,0x6c);
 if(!(z>=1&&z<=65536&&x>-131072&&x<131072&&y>-131072&&y<131072))return;
 View v{0,0,float(*(u32*)0xc17044),float(*(u32*)0xc17048)};
 worldMap={(x-z)*v.w/640,(y-z)*v.h/448,2*z*v.w/640,2*z*v.h/448};
 if(!(mapAppearance->mapMode&4))return;
 Com* d=getDevice();if(!d)return;
 View visibleArea=mapWindow(v,(mapAppearance->mapMode&1)!=0);
 float l=(visibleArea.x-worldMap.x)/worldMap.w,t=(visibleArea.y-worldMap.y)/worldMap.h;
 float right=l+visibleArea.w/worldMap.w,bottom=t+visibleArea.h/worldMap.h;
 if(l>=1||t>=1||right<=0||bottom<=0)return;
 if(l<0)l=0;if(t<0)t=0;if(right>1)right=1;if(bottom>1)bottom=1;
 View uv{l,t,right-l,bottom-t};
 FrameTexture art=customPreviewArt(d,5,uv);
 if(!art.texture)return;
 QuadBatch<1> batch{};DrawStatus status{};
 struct {u32 width,height;} unit{1,1};
 batch.clippedQuad(unit,worldMap,{0,0,1,1},visibleArea,0xff000000|mapAppearance->terrainTint);
 if(batch.count&&!drawTextBatch(d,art.texture,batch,&status)&&status.restoreFailed)disabled=true;
 art.finish();
}
Guide waypointGuide(View src,View dst){
 LiveStyle s{};s.overviewFlags=3;s.overviewSize=1;
 auto project=[&](View r){return View{dst.x+(r.x-src.x)*dst.w/src.w,dst.y+(r.y-src.y)*dst.h/src.h,r.w*dst.w/src.w,r.h*dst.h/src.h};};
 View area=project(worldMap);
 View clip{};
 if(styles[5].mapMode&1)clip=dst;
 else clip=project({specialSource.w*62/640,specialSource.h*62/448,specialSource.w*516/640,specialSource.h*324/448});
 auto& style=styles[5];
 auto a=currentOverviewDot(5,s,{},area),b=currentWaypointDot(5,s,{},area);
 u32 color=style.routeColor?style.routeColor:style.selection;
 Guide g{};
 if(!a.valid||!b.valid)lastRouteHandle=0;
 else if((style.mapMode&2)&&!externalGPS){
  if(roadRouting){
   if(style.routeOpacity||(style.mapMode&8))g.road=findRoad();
   if(g.road){auto head=roadStart(*g.road,{origin.x,origin.y});g.routeHead=head.point;g.routeNext=head.next;}
   g.world=area;
  }
  else g=clipGuide(a,b,clip,color);
 }
 g.metresPerPixel=5980/area.w;
 g.edge=style.routeEdge;g.outline=style.routeExtended||roadRouting?style.routeOutline:0x101a24;g.opacity=style.routeOpacity;
 g.color=color;g.clip=clip;g.width=style.routeWidth?float(style.routeWidth):3;
 g.dashed=(style.mapMode&16)!=0;g.info=(style.mapMode&8)!=0;
 if(g.info){
  g.zoom10=u32(10*area.w/clip.w+.5f);
  g.target=a.valid&&b.valid;
  if(g.road)g.metres=u32(distanceFromHead(*g.road,{g.routeHead,g.routeNext})+.5f);
  else if(g.target)g.metres=u32(5980*guideLength((a.x-b.x)/area.w,(a.y-b.y)/area.h)+.5f);
 }
 return g;
}
void resetPreviewKey(){previewKeyCache.clear();previewArtCache.clear();previewArtPage=44;}
void drawPausePreview(Com* d,u32 p,View v,u32 alpha,const WidgetBox& box,const MapEffects& effects){
 if(!mapEnabled||!box.placed())return;
 View r=box.rect(v);float side=r.w<r.h?r.w:r.h;
 if(side<8)return;
 if(!effects.stretch()&&!effects.viewport())r={r.x+(r.w-side)*.5f,r.y+(r.h-side)*.5f,side,side};
 // An independent decorative widget cannot cover a native action rectangle.
 for(u32 i=0;i<surface.count;i++){auto q=surface.regions[i];float l=v.x+q.l*v.w/surface.w,t=v.y+q.t*v.h/surface.h,rr=v.x+q.r*v.w/surface.w,b=v.y+q.b*v.h/surface.h;if(r.x<rr&&l<r.x+r.w&&r.y<b&&t<r.y+r.h)return;}
 View uv=previewUV(r,v,effects);FrameTexture art=customPreviewArt(d,p,uv);auto* tex=art.texture?art.texture:nativePreviewTexture(d);if(!tex){report("MenuForge: native pause map preview texture unavailable; widget omitted\n");return;}
 LiveStyle style{};style.overviewFlags=box.reserved&7;style.overviewSize=3;
 Surface panel{};panel.page=41;panel.w=panel.h=1;
 DrawStatus status{};FrameTexture keyed{};if(!art.texture&&(effects.hasWater()||previewUpscale))keyed=previewKeyCache.acquire(d,tex,effects,uv);else previewKeyCache.clear();if(keyed.texture)tex=keyed.texture;
 // Native map image is opaque. Fade through black with the page, not vanilla.
 bool ok=draw(d,tex,r,panel,-1,-1,-1,&status,0xffffffff,alpha,nullptr,nullptr,0,0,nullptr,0,0,0,1,nullptr,{},alpha==255?currentOverviewDot(p,style,v,r,uv):MapDot{},alpha==255?currentWaypointDot(p,style,v,r,uv):MapDot{},alpha==255?currentOverviewBlips(p,style,v,r,uv):nullptr,&effects,uv,keyed.texture!=nullptr||art.texture!=nullptr);keyed.finish();art.finish();
 if(ok&&p==41&&!(box.reserved&8))presentedPreview=r;
 if(status.effectsUnavailable)reportMapShader(status.effectsHR);
 if(!ok){reportHR(status.stage?status.stage:"pause map preview",status.hr);if(status.restoreFailed)disabled=true;}
}
char __fastcall drawHook(void* m,void*){OSCursorFrame os(m);cursorFrame.custom=false;CursorGuard cursor(m);release(specialTexture);specialTexture=nullptr;specialCaptured=44;rows.page=44;rows.collecting=false;if((u32)m==manager&&!disabled)toggle();char result=((Draw)drawAddr)(m);if(disabled||(u32)m!=manager){release(specialTexture);specialTexture=nullptr;invalidate();return result;}u32 p=field<u8>(m,0x15d);if(p!=lastVisit){lastVisit=p;detail("MenuForge: visit ","page",p);}if(specialTexture){bool ok=finishSpecial(m,p);release(specialTexture);specialTexture=nullptr;if(ok){cursorFrame.custom=true;return result;}}specialShown.clear();bool dynamic=p==33||p==7;RowPlan plan{};u32 required=p<44?kNativeHitSlots[p]:0;bool planned=!dynamic;if(dynamic&&loaded==p&&loadedBackground==2){loadStyle(p);planned=prepareDynamic(p,plan);if(planned)required=plan.mask;}bool useRows=rowEligible(m,p)&&planned&&rows.complete(p,required)&&(p!=3||radio.complete())&&((p!=0&&p!=2)||panel.complete(p))&&loaded==p&&loadedBackground==2&&readable(fontState,fontBytes);if(useRows&&dynamic&&!composeDynamic(p,plan)){useRows=false;report("MenuForge: dynamic page composition failed; native retained\n");}if((!eligible(m,p)&&!useRows)||!preview){if(rowPage(p)&&rows.page==p&&lastRowFallback!=p){lastRowFallback=p;detail("MenuForge: live capture incomplete; native retained ","page",p);detail("MenuForge: capture ","label mask",rows.labels);detail("MenuForge: capture ","row count",u32(rows.row+1));detail("MenuForge: capture ","invalid",rows.bad?1:0);}hide();lastPresented=44;return result;}lastBackground=44;
 if(!workspaceOK())return result;loadStyle(p);if(lastPresented!=p){lastPresented=p;fadeStart=GetTickCount();}
 if(visible!=p)pointer.clear();if(!load(p,useRows?2:0)){report("MenuForge: page validation failed; vanilla retained (F9 retries)\n");invalidate();return result;}
 Com* d=getDevice();auto probeResult=probe(d);if(probeResult.error){reportHR(probeResult.error,probeResult.hr);hide();return result;}VP vp=probeResult.viewport;
 if(d!=lastDevice||probeResult.creation.flags!=lastFlags){lastDevice=d;lastFlags=probeResult.creation.flags;detail("MenuForge: ","D3D9 creation flags",lastFlags);if(lastFlags&0x10)debug("MenuForge: pure device accepted (state block required)\n");}
 ((Flush)0x71A210)();View v{float(vp.X),float(vp.Y),float(vp.Width),float(vp.Height)};int selected=field<int>(m,0x54);bool mouse=field<u8>(m,0xb8)!=0;int hover=mouse?hit(surface,v,float(field<int>(m,0xbc)),float(field<int>(m,0xc0)),useRows?required:0xfffu):-1;
 // Sample the last published widget bounds, just as the input hook does.
 if(mouse&&hover<0&&widgetActions.used&&compatible(menuTable(),p)){
  int alias=widgetActions.hitAt(p,v,float(field<int>(m,0xbc)),float(field<int>(m,0xc0)),useRows?required:mask(p));
  if(alias>=0)hover=pointerSlot(alias);
 }
 if(hover>=0){selected=hover;field<int>(m,0x54)=hover;}
 const auto& appearance=styles[p];
 bool over=hover>=0&&hover==selected;
 u32 accent=focusColor(appearance,over,over&&appearance.pressed&&*(u8*)0xB73418!=0);
 u32 now=GetTickCount();
 float progress=motion.update(p,selected,now,appearance.revealMS);
 float buttonScale=1;
 if(appearance.pulse){
  float phase=float((now-motion.start)%1200)/600;
  if(phase>1)phase=2-phase;
  buttonScale=over&&*(u8*)0xB73418?.90f:.96f+.04f*phase*phase*(3-2*phase);
 }
 DrawStatus status{};
 u32 elapsed=GetTickCount()-fadeStart;
 u32 alpha=useRows?255:fadeAlpha(elapsed,appearance.fade);
 FrameTexture back{},frame{};
 if(scene.ready&&alpha==255){
  back=scene.bgCache.acquire(d,scene.bg,nullptr,cacheEnabled);
  frame=scene.fgCache.acquire(d,scene.fg,nullptr,cacheEnabled);
  if(!back.texture||!frame.texture){back.finish();frame.finish();scene.clear();}
  else textureCache.clear();
 }
 if(!frame.texture)frame=textureCache.acquire(d,surface,&status,cacheEnabled);
 View uv=back.texture?scene.spec.crop(elapsed-(useRows?0:(appearance.fade&65535))):View{};
 bool ok=frame.texture&&draw(d,frame.texture,v,surface,selected,mouse?field<int>(m,0xbc):-1,mouse?field<int>(m,0xc0):-1,&status,accent,alpha,useRows?rows.bars:nullptr,useRows?rows.segments:nullptr,styles[p].fill,styles[p].empty,nullptr,0,appearance.marker,appearance.focusTint,progress,back.texture,uv,alpha==255&&!useRows?currentOverviewDot(p,appearance,v):MapDot{},alpha==255&&!useRows?currentWaypointDot(p,appearance,v):MapDot{},alpha==255&&!useRows?currentOverviewBlips(p,appearance,v):nullptr,nullptr,{0,0,1,1},false,{},buttonScale);frame.finish();back.finish();
 if(!ok){reportHR(status.stage?status.stage:"D3D9 upload/draw failed",status.hr);if(status.restoreFailed){disabled=true;debug("MenuForge: state restoration failed; custom rendering disabled until restart\n");}invalidate();return result;}
 presentedPreview={};
 artwork.animate(d,v,elapsed,alpha,selected,over&&*(u8*)0xB73418!=0);
 if(previewPage(p)&&!useRows)drawPausePreview(d,p,v,alpha,widgetLayouts[p].box[15],widgetLayouts[p].effects);
 if(useRows){replayRows(d,v);lastRowFallback=44;}else if(textPage!=p)clearText();if(p!=3){radioTargets.clear();radioClick.clear();}if(visible!=p||visibleRows!=useRows){if(useRows)detail("MenuForge: live rows rendered ","page",p);debug(!cacheEnabled?"MenuForge: transient upload mode\n":textureCache.managed?"MenuForge: managed page cache\n":"MenuForge: system-memory page cache\n");char msg[]="MenuForge: page 00: custom page rendered\n";msg[16]=char('0'+p/10);msg[17]=char('0'+p%10);debug(msg);lastMsg=nullptr;}visible=p;visibleRows=useRows;presentedMask=useRows?required:mask(p);presentedDynamic=useRows&&dynamic;if(presentedDynamic){auto* t=livePage(p);if(t)copybytes(presentedPage,t,226);else hide();}stamp=GetTickCount();view=v;pointer.selected=selected;cursorFrame.custom=true;return result;}
// UserInput first performs its stock Y-band hover scan, then direct mouse
// slider dispatch, and only afterwards calls ProcessUserInput. Scope ownership
// at the *outer* call; do not allow these early native paths under a custom page.
bool customInputScope=false,customInputValid=false;
bool ownsInput(void* m,u32 p){return (u32)m==manager&&!disabled&&preview&&active(m)&&p<44&&visible==p&&(!specialPage(p)||mapPresented(p));}
bool validOwnedInput(void* m,u32 p){return ownsInput(m,p)&&(eligible(m,p)||(visibleRows&&rowEligible(m,p)))&&(!presentedDynamic||sameSemanticPage(livePage(p),presentedPage))&&loaded==p&&pageData;}
// Replays the overwritten A2 store in either branch. EBX and EDI have already
// been pushed by native UserInput. Both continuation sites expect that stack.
__declspec(naked) void nativeHoverGate(){
 __asm {
  mov byte ptr ds:[0x8ce005],al
  cmp byte ptr [customInputScope],0
  jne owned
  push 0x57fde5
  ret
 owned:
  mov dword ptr [esi+0x1b00],0
  push 0x57ff83
  ret
 }
}
void __fastcall userInputHook(void* m,void*){
 auto native=(void(__thiscall*)(void*))0x57fd70;
 if((u32)m!=manager){native(m);return;}
 u32 p=field<u8>(m,0x15d);
 bool prevScope=customInputScope,prevValid=customInputValid;
 customInputScope=ownsInput(m,p);customInputValid=customInputScope&&(mapPresented(p)||validOwnedInput(m,p));
 if(customInputScope){
  // Native DrawStandardMenus can write 6..15 for invisible slider arrows.
  // Clear that latch before any original direct click/slider handling.
  field<u32>(m,0x1b00)=0;field<int>(m,0x1b04)=-1;
  if(customInputValid&&presentedMask){int i=pointer.selected;if(i<0||i>=12||!(presentedMask&(1u<<i)))i=firstSlot(presentedMask);field<int>(m,0x54)=i;}
 }
 native(m);
 customInputScope=prevScope;customInputValid=prevValid;
 if(field<u8>(m,0x15d)!=p||!field<u8>(m,0x5c))hide();
}
void __fastcall inputHook(void* m,void*,int down,int up,int enter,int exit,int wheel){auto native=(Process)inputAddr;if((u32)m!=manager){native(m,down,up,enter,exit,wheel);return;}u32 p=field<u8>(m,0x15d);if(mapPresented(p)){
 if(styles[5].mapMode&1){
  native(m,down,up,field<u8>(m,0xb8)?0:enter,exit,0);
  if(field<u8>(m,0x15d)!=p||!field<u8>(m,0x5c))hide();
  return;
 }
 bool mouse=field<u8>(m,0xb8)!=0;auto i=pointer.apply(p,surface,view,field<int>(m,0xbc),field<int>(m,0xc0),mouse,*(u8*)0xB73418!=0,*(u8*)0xB7342C!=0,focused(getDevice()),0,u8(down)!=0,u8(up)!=0,u8(enter)!=0,u8(exit)!=0,1);
 // A mouse Back click is dispatched as native exit. Map gestures remain in AdditionalOptionInput.
 native(m,i.down,i.up,mouse?0:i.enter,i.exit||(mouse&&i.enter),0);if(field<u8>(m,0x15d)!=p||!field<u8>(m,0x5c))hide();return;
 }if(specialShown.valid(p,GetTickCount())&&specialPage(p)){native(m,down,up,enter,exit,wheel);if(field<u8>(m,0x15d)!=p)hide();return;}if(customInputScope&&!customInputValid){return;}if(customInputScope&&customInputValid&&!presentedMask){native(m,0,0,0,exit,0);return;}if(customInputScope&&customInputValid&&presentedMask){Com* d=getDevice();
 // Logo hit testing is tied to the last successfully drawn Audio page.
 const u8 radioSig[]={0x56,0x8b,0xf1,0x8a,0x46,0x52,0x84,0xc0,0x74,0x45};
 if(p==3&&radioDirect&&visibleRows&&radioTargets.ready()&&readable(0x573A00,sizeof(radioSig))&&equalbytes((void*)0x573A00,radioSig,sizeof(radioSig))){
  bool mouse=field<u8>(m,0xb8)!=0,focus=focused(d),now=*(u8*)0xB73418!=0,old=*(u8*)0xB7342C!=0;int current=field<u8>(m,0x52);
  auto click=radioClick.update(radioTargets.hit(float(field<int>(m,0xbc)),float(field<int>(m,0xc0)),u32(current)),now,old,mouse&&focus,exit!=0);
  if(click.consume){pointer.page=p;pointer.pressed=-1;pointer.wasDown=now;field<int>(m,0x54)=5;pointer.selected=5;
   int delta=radioDelta(current,click.station);if(delta)((char(__thiscall*)(void*,signed char))0x573A00)(m,(signed char)delta);
   native(m,0,0,0,0,0);if(field<u8>(m,0x15d)!=p||!field<u8>(m,0x5c))hide();return;
  }
 }else radioClick.clear();
 auto i=pointer.apply(p,surface,view,field<int>(m,0xbc),field<int>(m,0xc0),field<u8>(m,0xb8)!=0,*(u8*)0xB73418!=0,*(u8*)0xB7342C!=0,focused(d),field<int>(m,0x54),u8(down)!=0,u8(up)!=0,u8(enter)!=0,u8(exit)!=0,presentedMask,p==41?presentedPreview:View{},widgetActions.used&&compatible(menuTable(),p)?&widgetActions:nullptr);
 // The fifth argument is signed char, including when the upper stack bytes are dirty.
 int horizontal=int((signed char)wheel);
 if(widgetActions.spatial&&horizontal&&!field<u8>(m,0xb8)&&focused(d)&&
    !u8(down)&&!u8(up)&&!u8(enter)&&!u8(exit)&&compatible(menuTable(),p)){
  int next=widgetActions.neighbor(p,presentedMask,i.selected,horizontal<0?-1:1,0);
  if(next>=0){i.selected=next;wheel=0;}
 }
 field<int>(m,0x54)=i.selected;int step=visibleRows&&focused(d)?wheel:0;if(field<u8>(m,0xb8)&&hit(surface,view,float(field<int>(m,0xbc)),float(field<int>(m,0xc0)),presentedMask)<0)step=0;if(visibleRows&&field<u8>(m,0xb8)&&(*(u8*)0xB73418||*(u8*)0xB7342C)){step=0;if(i.enter&&i.selected>=0&&sliderAction(rowAction(p,u32(i.selected)))){step=sliderClick(surface,view,i.selected,field<int>(m,0xbc));i.enter=false;}}native(m,i.down,i.up,i.enter,i.exit,i.exit?0:step);if(field<u8>(m,0x15d)!=p||!field<u8>(m,0x5c))hide();else pointer.selected=field<int>(m,0x54);}else{hide();native(m,down,up,enter,exit,wheel);}}
struct Patch{u32 site;u8 before[5];u32 dest;DWORD prot;};
// Hoodlum DrawRadarMap. Always forward the game's gang overlay first.
static bool drivingGPS=true,forceDriving=true;
static void reportRadar(u32 state){
 // Streaming boundaries can alternate between visible and clipped every frame.
 static u32 seen=0;
 static const char* const messages[]={
  "HUD hook reached","provider or transform conflict","theme hides line","invalid player or waypoint",
  "no road path","path outside radar","draw submitted","D3D draw failed","no device",
  "shared overlay or external GPS","disabled by INI","waiting for waypoint","workspace unavailable",
  "map or menu active","runtime disabled","HUD hook unavailable"
 };
 if(state>=sizeof(messages)/sizeof(*messages)||seen&(1u<<state))return;
 seen|=1u<<state;detail("MenuForge: radar GPS ",messages[state],state);
}
static u32 radarWidth=0;
void __cdecl drivingOverlay(bool always){
 ((void(__cdecl*)(bool))0x586650)(always);
 reportRadar(0);
 if(!drivingGPS||!preview||disabled||!roadRouting){reportRadar(14);return;}
 if(externalGPS){reportRadar(9);return;}
 if(menuActive()||*(u8*)0xba67a1){reportRadar(13);return;}
 u32 waypoint=*(u32*)(manager+0x2c);
 if(!waypoint||waypoint==0xffffffffu){lastRouteHandle=0;reportRadar(11);return;}
 static bool checked=false;
 if(!checked){
  checked=true;
  const u8 world[]={0x83,0xec,8,0x8b,0x44,0x24,0x10};
  const u8 screen[]={0xa0,0xa1,0x67,0xba,0,0x8b,0x4c,0x24,4};
  if(gpsPlugin()||
     !equalbytes((void*)0x583530,world,sizeof(world))||!equalbytes((void*)0x583480,screen,sizeof(screen))){
   drivingGPS=false;reportRadar(1);return;
  }
 }
 // Match the pause map. The live player and waypoint checks below also work on foot.
 if(!workspaceOK()){reportRadar(12);return;}
 loadStyle(5);auto& style=styles[5];
 if(!radarRouteEnabled(style,forceDriving)){reportRadar(2);return;}
 LiveStyle s{};s.overviewFlags=3;s.overviewSize=1;
 View area={0,0,1,1};
 if(!currentWaypointDot(5,s,{},area).valid||!currentOverviewDot(5,s,{},area).valid){
  lastRouteHandle=0;reportRadar(3);return;
 }
 auto path=findRoad();if(!path){reportRadar(4);return;}
 using Convert=void(__cdecl*)(RoadPoint*,const RoadPoint*);
 auto screen=[](RoadPoint p){RoadPoint out{};((Convert)0x583480)(&out,&p);return out;};
 auto world=[](RoadPoint p){RoadPoint out{};((Convert)0x583530)(&out,&p);return out;};
 RadarAxes axes={screen({0,0}),screen({1,0}),screen({0,1})};
 static RadarRoad lines{};static GuideMesh mesh{};
 u32 width=radarWidth?radarWidth:style.mapMode>>8;
 if(!width)width=style.routeWidth;
 // The stock transform is affine. Sample its axes once per frame.
 RoadPoint zero=world({0,0}),east=world({1024,0}),north=world({0,1024});
 auto radar=[&](RoadPoint p){
  return RoadPoint{zero.x+((east.x-zero.x)*p.x+(north.x-zero.x)*p.y)/1024,
                   zero.y+((east.y-zero.y)*p.x+(north.y-zero.y)*p.y)/1024};
 };
 RoadPoint player={origin.x,origin.y};
 lines.build(*path,radar,axes,float(width?width:3),(style.mapMode&16)!=0,style.routeColor?style.routeColor:style.selection,mesh,&player,style.routeEdge,style.routeExtended?style.routeOutline:0x09141c,style.routeOpacity);
 if(!mesh.count){reportRadar(5);return;}
 Com* d=getDevice();if(!d){reportRadar(8);return;}
 bool restoreFailed=false;
 reportRadar(drawRadarRoad(d,mesh,restoreFailed,style.routeOpacity<100)?6:7);
 if(restoreFailed){drivingGPS=false;debug("MenuForge: driving GPS disabled after state restore failure\n");}
}

bool install(){if((u32)GetModuleHandleW(nullptr)!=0x400000||!readable(table,sizeof(kNativeTable))||!readable(manager,0x1b10)||!readable(device,4))return false;// Live menu data may be extended by other ASIs; validate per page, not globally.
 const u8 ds[]={0x83,0xec,0x30,0x56,0x8b,0xf1},is[]={0x56,0x8b,0xf1,0x80,0xbe,0x5d,0x01,0,0,0x2b};if(!readable(drawAddr,sizeof(ds))||!readable(inputAddr,sizeof(is))||!equalbytes((void*)drawAddr,ds,sizeof(ds))||!equalbytes((void*)inputAddr,is,sizeof(is)))return false;
 // Core replacement is atomic: no custom drawing if the early ownership
 // gate cannot be installed alongside the final dispatch and compositor.
 const u8 userSig[]={0x83,0xec,0x18,0x56,0x8b,0xf1};
 const u8 hoverResume[]={0x8a,0x86,0xb8,0,0,0};
 if(!readable(0x57fd70,sizeof(userSig))||!equalbytes((void*)0x57fd70,userSig,sizeof(userSig))||!readable(0x57ff83,sizeof(hoverResume))||!equalbytes((void*)0x57ff83,hoverResume,sizeof(hoverResume)))return false;
 Patch a[]={{0x57C324,{0xe9,0x27,0xf4,0xff,0xff},(u32)&drawHook,0},{0x58061B,{0xe8,0x60,0xae,0xff,0xff},(u32)&inputHook,0},{0x57B457,{0xe8,0x14,0x49,0,0},(u32)&userInputHook,0},{0x57FDE0,{0xa2,0x05,0xe0,0x8c,0},(u32)&nativeHoverGate,0}};for(auto& p:a)if(!readable(p.site,5)||!equalbytes((void*)p.site,p.before,5))return false;
 // Both sites can share a protection region in other builds; restoring in reverse order is safe.
 u32 changed=0;for(auto& p:a){if(!VirtualProtect((void*)p.site,5,0x40,&p.prot)){while(changed){--changed;DWORD tmp;VirtualProtect((void*)a[changed].site,5,a[changed].prot,&tmp);}return false;}changed++;}
 for(auto& p:a){u8 code[5]={u8(p.site==0x57FDE0?0xe9:p.before[0])};u32 rel=p.dest-p.site-5;copybytes(code+1,&rel,4);copybytes((void*)p.site,code,5);FlushInstructionCache(GetCurrentProcess(),(void*)p.site,5);}while(changed){--changed;DWORD tmp;VirtualProtect((void*)a[changed].site,5,a[changed].prot,&tmp);}
 // Menu closing tail jump, checked against Hoodlum 57B477.
 Patch closing{0x57B477,{0xe9,0xf4,0xb6,0xff,0xff},(u32)&menuCloseHook,0};if(hideOSCursor&&readable(closing.site,5)&&equalbytes((void*)closing.site,closing.before,5)&&VirtualProtect((void*)closing.site,5,0x40,&closing.prot)){u8 code[5]={0xe9};u32 rel=closing.dest-closing.site-5;copybytes(code+1,&rel,4);copybytes((void*)closing.site,code,5);FlushInstructionCache(GetCurrentProcess(),(void*)closing.site,5);DWORD tmp;VirtualProtect((void*)closing.site,5,closing.prot,&tmp);closeHookInstalled=true;}
 // Optional layer hook: do not overwrite third-party detours.
 ownMap=ownMap&&mapEnabled&&originalMapCanvas();
 if(!ownMap)debug("MenuForge: page 05 delegated to native or external renderer\n");
 externalGPS=gpsPlugin();
 const u8 overlay[]={0xe8,0x67,0x0c,1,0};
 sharedOverlay=sharedOverlay||externalGPS||!readable(0x5759e4,5)||!equalbytes((void*)0x5759e4,overlay,5);
 Patch layers[]={{0x5869bf,{0xe8,0x8c,0xfc,0xff,0xff},(u32)&drivingOverlay,0},{0x57BA58,{0xe8,0x43,0xda,0xff,0xff},(u32)&standardHook,0},{0x57BA28,{0xe8,0x03,0x97,0xff,0xff},(u32)&mapHook,0},{0x57BA66,{0xe8,0x95,0x38,0,0},(u32)&controlHook,0}};
 for(auto& q:layers){
  if(q.site==0x5869bf){
   if(!drivingGPS||!roadRouting){reportRadar(10);continue;}
   if(sharedOverlay||externalGPS){reportRadar(9);continue;}
   if(!readable(q.site,5)||!equalbytes((void*)q.site,q.before,5)){reportRadar(15);continue;}
  }else if(!(backgroundEnabled||liveEnabled||mapEnabled||rowEnabled))continue;
  if(q.site==0x57BA28&&!ownMap)continue;if(readable(q.site,5)&&equalbytes((void*)q.site,q.before,5)&&VirtualProtect((void*)q.site,5,0x40,&q.prot)){u8 code[5]={0xe8};u32 rel=q.dest-q.site-5;copybytes(code+1,&rel,4);copybytes((void*)q.site,code,5);FlushInstructionCache(GetCurrentProcess(),(void*)q.site,5);DWORD tmp;VirtualProtect((void*)q.site,5,q.prot,&tmp);detail("MenuForge: native-content hook ","installed at",q.site);}else detail("MenuForge: native-content hook ","not installed at",q.site);}
 Patch inputs[]={{0x58008D,{0xe8,0x3e,0x73,0xff,0xff},(u32)&mapInputHook,0},{0x58006C,{0xe8,0xdf,0xee,0xff,0xff},(u32)&keyInputHook,0}};for(auto& q:inputs){if(q.site==0x58008D&&!ownMap)continue;if(readable(q.site,5)&&equalbytes((void*)q.site,q.before,5)&&VirtualProtect((void*)q.site,5,0x40,&q.prot)){u8 code[5]={0xe8};u32 rel=q.dest-q.site-5;copybytes(code+1,&rel,4);copybytes((void*)q.site,code,5);FlushInstructionCache(GetCurrentProcess(),(void*)q.site,5);DWORD tmp;VirtualProtect((void*)q.site,5,q.prot,&tmp);if(q.site==0x58008D)mapInputInstalled=true;else keyInputInstalled=true;}}
 if(liveEnabled){Patch visual[]={
#include "live_calls.inc"
 };u32 installed=0,radioInstalled=0,panelInstalled=0;for(auto& q:visual){if(readable(q.site,5)&&equalbytes((void*)q.site,q.before,5)&&VirtualProtect((void*)q.site,5,0x40,&q.prot)){u8 code[5]={0xe8};u32 rel=q.dest-q.site-5;copybytes(code+1,&rel,4);copybytes((void*)q.site,code,5);FlushInstructionCache(GetCurrentProcess(),(void*)q.site,5);DWORD tmp;VirtualProtect((void*)q.site,5,q.prot,&tmp);if(q.site==0x5747E3||q.site==0x5748F3)radioInstalled++;else if(q.site<0x576320||q.site==0x579541||q.site==0x57954A||(q.site>=0x576320&&q.site<0x576855))panelInstalled++;else installed++;}}rowHooks=installed==33;radioHooks=radioInstalled==2;panelHooks=panelInstalled==10;detail("MenuForge: scoped native style callsites ","installed",installed);detail("MenuForge: radio capture sites ","installed",radioInstalled);detail("MenuForge: stats/brief capture sites ","installed",panelInstalled);}
 Patch cursors[]={{0x57C0BC,{0xe8,0x8f,0xc2,0x1a,0},(u32)&cursorShadowHook,0},{0x57C128,{0xe8,0x23,0xc2,0x1a,0},(u32)&cursorHook,0},{0x57C1B2,{0xe8,0x99,0xc1,0x1a,0},(u32)&cursorShadowHook,0},{0x57C21E,{0xe8,0x2d,0xc1,0x1a,0},(u32)&cursorHook,0}};
 bool cursorOK=true;for(auto& q:cursors)if(!readable(q.site,5)||!equalbytes((void*)q.site,q.before,5))cursorOK=false;
 if(cursorOK){u32 n=0;for(auto& q:cursors){if(!VirtualProtect((void*)q.site,5,0x40,&q.prot)){cursorOK=false;break;}n++;}if(cursorOK){for(auto& q:cursors){u8 code[5]={0xe8};u32 rel=q.dest-q.site-5;copybytes(code+1,&rel,4);copybytes((void*)q.site,code,5);FlushInstructionCache(GetCurrentProcess(),(void*)q.site,5);}cursorHooks=true;}while(n){auto& q=cursors[--n];DWORD tmp;VirtualProtect((void*)q.site,5,q.prot,&tmp);}}
 debug(cursorHooks?"MenuForge: cursor hooks installed (native foreground; shadow optional)\n":"MenuForge: cursor hooks unavailable; native cursor retained\n");
 if(ownMap&&mapInputInstalled){Patch mapSites[]={
 {0x575B44,{0xe8,0x07,0x25,0x01,0x00},(u32)&mapBlipsHook,0},
 {0x5759E4,{0xe8,0x67,0x0c,0x01,0x00},(u32)&mapGangsHook,0},
 {0x574001,{0xe8,0xfa,0x66,0x1a,0x00},(u32)&legendTitleHook,0},
 {0x582DEE,{0xe8,0x0d,0x79,0x19,0x00},(u32)&specialLegendTextHook,0},
 {0x582F72,{0xe8,0xe9,0x4b,0x1a,0x00},(u32)&legendRectHook,0},
 {0x582FCB,{0xe8,0x90,0x4b,0x1a,0x00},(u32)&legendRectHook,0},
 {0x583067,{0xe8,0x44,0x55,0x1a,0x00},(u32)&legendPolygonHook,0},
 {0x5830CC,{0xe8,0xdf,0x54,0x1a,0x00},(u32)&legendPolygonHook,0},
 {0x583168,{0xe8,0x43,0x54,0x1a,0x00},(u32)&legendPolygonHook,0},
 {0x5831CB,{0xe8,0xe0,0x53,0x1a,0x00},(u32)&legendPolygonHook,0},
 {0x582E58,{0xe8,0xf3,0x54,0x1a,0x00},(u32)&mapLegendIconHook,0},
 {0x5860F7,{0xe8,0x54,0x22,0x1a,0x00},(u32)&mapRadarIconHook,0},
 {0x5760A1,{0xe8,0x3a,0xde,0xff,0xff},(u32)&mapLegendWindowHook,0},
 {0x5761EB,{0xe8,0xb0,0xc6,0x00,0x00},(u32)&mapLegendRowHook,0},
 {0x58662A,{0xe8,0xf1,0x0d,0x1a,0x00},(u32)&mapTerrainVerticesHook,0},
 {0x5759C9,{0xe8,0x82,0x29,0x1b,0x00},(u32)&mapTerrainSpriteHook,0},
 {0x57549D,{0xe8,0xbe,0x26,0x1b,0x00},(u32)&mapWaterRectHook,0},
 {0x575917,{0xe8,0x44,0x22,0x1b,0x00},(u32)&mapWaterRectHook,0},
 {0x575B0E,{0xe8,0x4d,0x20,0x1b,0x00},(u32)&mapUnrevealedRectHook,0}};
 if(sharedOverlay){
  // Use the terrain join only if its continuation still matches Hoodlum.
  const u8 next[]={0x84,0xc0,0x75,0x0b};
  mapSites[1]={0x5759CE,{0xa0,0x70,0x82,0xba,0},(u32)&sharedTerrain,0};
  if(!readable(0x5759d3,4)||!equalbytes((void*)0x5759d3,next,4))mapSites[1].dest=0;
  debug("MenuForge: shared radar overlay, external gang visibility and routing retained\n");
 }
 u32 count=0;for(auto& q:mapSites)if(q.dest&&readable(q.site,5)&&equalbytes((void*)q.site,q.before,5)&&VirtualProtect((void*)q.site,5,0x40,&q.prot)){u8 code[5]={0xe8};u32 rel=q.dest-q.site-5;copybytes(code+1,&rel,4);copybytes((void*)q.site,code,5);FlushInstructionCache(GetCurrentProcess(),(void*)q.site,5);DWORD tmp;VirtualProtect((void*)q.site,5,q.prot,&tmp);count++;if(q.site==0x574001||(q.site>=0x582DEE&&q.site<=0x5831CB))legendSites++;if(q.site==0x5760A1)legendWindowInstalled=true;if(q.site==0x5761EB)legendRowsInstalled=true;}detail("MenuForge: map appearance callsites ","installed",count);}
 if(textEnabled){Patch textSites[]={
 {0x57F877,{0xe8,0xe4,0x82,0x1a,0},(u32)&keyPanelRect,0},
 {0x57EAD7,{0xe8,0x84,0x90,0x1a,0},(u32)&keyHighlightRect,0},
 {0x575F89,{0xe8,0x72,0x47,0x1a,0x00},(u32)&specialMapTextHook,0},
 {0x57EBAF,{0xe8,0x4c,0xbb,0x19,0x00},(u32)&specialKeyValueHook,0},
 {0x57EC9A,{0xe8,0x61,0xba,0x19,0x00},(u32)&specialKeyValueHook,0},
 {0x57ED53,{0xe8,0xa8,0xb9,0x19,0x00},(u32)&specialKeyValueHook,0},
 {0x57F737,{0xe8,0xc4,0xaf,0x19,0x00},(u32)&specialKeyHeadingHook,0},
 {0x57F78C,{0xe8,0x6f,0xaf,0x19,0x00},(u32)&specialKeyHeadingHook,0},
 {0x57F7CB,{0xe8,0x30,0xaf,0x19,0x00},(u32)&specialKeyHeadingHook,0},
 {0x57FAD1,{0xe8,0x2a,0xac,0x19,0x00},(u32)&specialKeyTextHook,0},
 {0x57FD5F,{0xe8,0x9c,0xa9,0x19,0x00},(u32)&specialKeyHelpHook,0}};u32 count=0;for(auto& q:textSites)if((ownMap||q.site!=0x575F89)&&readable(q.site,5)&&equalbytes((void*)q.site,q.before,5)&&VirtualProtect((void*)q.site,5,0x40,&q.prot)){u8 code[5]={0xe8};u32 rel=q.dest-q.site-5;copybytes(code+1,&rel,4);copybytes((void*)q.site,code,5);FlushInstructionCache(GetCurrentProcess(),(void*)q.site,5);DWORD tmp;VirtualProtect((void*)q.site,5,q.prot,&tmp);count++;}detail("MenuForge: special text callsites ","installed",count);}
 return true;}
}
extern "C" BOOL WIN DllMain(HINSTANCE h,DWORD reason,void*){if(reason==1){wchar_t module[260];DWORD n=GetModuleFileNameW(h,module,260);if(!n||n>=260)return 1;while(n&&module[n-1]!=L'\\')n--;if(!n)return 1;const wchar_t sub[]=L"menuforge\\";if(n+sizeof(sub)/2>=260)return 1;copybytes(root,module,n*2);copybytes(root+n,sub,sizeof(sub));rootLen=n+sizeof(sub)/2-1;wchar_t ini[260];if(!path(ini,L"menuforge.ini")||!path(logPath,L"MenuForge.log"))return 1;toggleVK=GetPrivateProfileIntW(L"MenuForge",L"ToggleVK",0,ini);if(toggleVK>255)toggleVK=0;cacheEnabled=GetPrivateProfileIntW(L"MenuForge",L"TextureCache",1,ini)!=0;extendedMenus=GetPrivateProfileIntW(L"MenuForge",L"FullStaticMenus",1,ini)!=0;backgroundEnabled=GetPrivateProfileIntW(L"MenuForge",L"NativeContentBackgrounds",0,ini)!=0;liveEnabled=GetPrivateProfileIntW(L"MenuForge",L"LiveNativeStyles",1,ini)!=0;rowEnabled=GetPrivateProfileIntW(L"MenuForge",L"LiveRows",1,ini)!=0;textEnabled=GetPrivateProfileIntW(L"MenuForge",L"LiveTextAtlas",1,ini)!=0;radioDirect=GetPrivateProfileIntW(L"MenuForge",L"DirectRadioSelection",1,ini)!=0;hideOSCursor=GetPrivateProfileIntW(L"MenuForge",L"HideWindowsCursor",1,ini)!=0;keepCursorShadow=GetPrivateProfileIntW(L"MenuForge",L"NativeCursorShadow",0,ini)!=0;previewUpscale=GetPrivateProfileIntW(L"MenuForge",L"PreviewUpscale",1,ini)!=0;u32 driveMode=GetPrivateProfileIntW(L"MenuForge",L"DrivingGPS",2,ini);drivingGPS=driveMode!=0;forceDriving=driveMode==2;radarWidth=GetPrivateProfileIntW(L"MenuForge",L"DrivingGPSWidth",0,ini);if(radarWidth>10)radarWidth=0;roadRouting=GetPrivateProfileIntW(L"MenuForge",L"RoadRouting",1,ini)!=0;ownMap=!GetPrivateProfileIntW(L"MenuForge",L"NativeMap",0,ini);sharedOverlay=GetPrivateProfileIntW(L"MenuForge",L"SharedRadarOverlay",0,ini)!=0;mapEnabled=GetPrivateProfileIntW(L"MenuForge",L"ExperimentalMapWidget",1,ini)!=0;if(GetPrivateProfileIntW(L"MenuForge",L"Enabled",0,ini))debug(install()?"MenuForge: Hoodlum exclusive input + pause preview hooks installed\n":"MenuForge: hook signature or executable mapping mismatch; vanilla retained\n");}return 1;}
