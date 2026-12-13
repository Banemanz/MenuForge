#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <cstdio>
#include "bridge.hpp"
#include "../renderer/workspace.hpp"
#include "../renderer/d3d9_surface.hpp"
static_assert(sizeof(void*)==4,"Build x86 only");
namespace {
using byte=unsigned char;
constexpr uintptr_t manager=0xBA6748,table=0x8CE008,device=0xC97C28;
using Draw=char(__thiscall*)(void*);
using Process=void(__thiscall*)(void*,int,int,int,int,int);
using Flush=void(__cdecl*)();
constexpr uintptr_t drawAddr=0x57B750,inputAddr=0x57B480;
unsigned toggleVK=0;
wchar_t modulePath[MAX_PATH]{},logPath[MAX_PATH]{};
struct Runtime {
 safs::Workspace workspace;hud::Pointer pointer;unsigned visible=44;ULONGLONG stamp=0;safs::View view{};bool disabled=false;bool initialized=false;bool preview=true;bool toggleHeld=false;unsigned failurePage=44;const char* failure=nullptr;
 void hide(){visible=44;pointer.clear();}
};
Runtime& runtime(){static Runtime r;return r;}
void debug(const char* s){OutputDebugStringA(s);if(!logPath[0])return;HANDLE f=CreateFileW(logPath,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(f!=INVALID_HANDLE_VALUE){DWORD n;WriteFile(f,s,DWORD(std::strlen(s)),&n,nullptr);CloseHandle(f);}}
void report(Runtime& r,unsigned p,const char* why){if(r.failurePage==p&&r.failure==why)return;r.failurePage=p;r.failure=why;char msg[200];std::snprintf(msg,sizeof(msg),"Hudimizer: page %u: %s\n",p,why);debug(msg);}
template<class T>T& field(void* m,unsigned off){return *reinterpret_cast<T*>(static_cast<byte*>(m)+off);}
bool readable(uintptr_t a,size_t n){MEMORY_BASIC_INFORMATION q{};if(!VirtualQuery(reinterpret_cast<void*>(a),&q,sizeof(q))||q.State!=MEM_COMMIT||(q.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return false;return a>=reinterpret_cast<uintptr_t>(q.BaseAddress)&&n<=q.RegionSize-(a-reinterpret_cast<uintptr_t>(q.BaseAddress));}
bool eligible(void* m,unsigned p){return reinterpret_cast<uintptr_t>(m)==manager&&hud::supported(p)&&field<byte>(m,0x5c)&&field<byte>(m,0x15c)&&!field<byte>(m,0x32)&&!field<byte>(m,0x1aea)&&!field<byte>(m,0x1aeb)&&hud::compatible(reinterpret_cast<const byte*>(table),p);}
bool focused(IDirect3DDevice9* d){D3DDEVICE_CREATION_PARAMETERS p{};return d&&SUCCEEDED(d->GetCreationParameters(&p))&&p.hFocusWindow&&GetForegroundWindow()==p.hFocusWindow;}
char __fastcall drawHook(void* m,void*){
 const char result=reinterpret_cast<Draw>(drawAddr)(m); // preserve native lifecycle & side effects, including unsupported pages
 auto& r=runtime();
 try {
  if(r.disabled||reinterpret_cast<uintptr_t>(m)!=manager){r.hide();return result;}
  unsigned p=field<byte>(m,0x15d);
  if(!eligible(m,p)){r.hide();return result;}
  if(!r.initialized){r.initialized=true;if(!r.workspace.attach(modulePath)){r.disabled=true;r.hide();return result;}
   std::vector<byte> raw;if(!safs::read_bounded(r.workspace.root()/"menu_table.bin",sizeof(hud::kNativeTable),raw)||raw.size()!=sizeof(hud::kNativeTable)||std::memcmp(raw.data(),hud::kNativeTable,raw.size())){r.disabled=true;r.hide();debug("Hudimizer: workspace native table mismatch; vanilla retained\n");return result;}}
  if(r.visible!=p)r.pointer.clear();
  if(!r.workspace.load(p)||!hud::ready(*r.workspace.current(),p)){report(r,p,"page validation failed; vanilla retained");r.hide();return result;}
  auto* d=*reinterpret_cast<IDirect3DDevice9**>(device);D3DVIEWPORT9 vp{};
  D3DDEVICE_CREATION_PARAMETERS creation{};
  if(!d||FAILED(d->GetCreationParameters(&creation))||(creation.BehaviorFlags&D3DCREATE_PUREDEVICE)||FAILED(d->GetViewport(&vp))||!vp.Width||!vp.Height){report(r,p,"device/viewport unavailable or pure device; vanilla retained");r.hide();return result;}
  if(toggleVK&&focused(d)){bool held=(GetAsyncKeyState(int(toggleVK))&0x8000)!=0;if(held&&!r.toggleHeld){r.preview=!r.preview;debug(r.preview?"Hudimizer: custom display enabled\n":"Hudimizer: vanilla comparison enabled\n");}r.toggleHeld=held;}else r.toggleHeld=false;
  if(!r.preview){r.hide();return result;}
  // Native drawing has completed; flush any remaining glyphs before compositing.
  reinterpret_cast<Flush>(0x71A210)();
  const auto* s=r.workspace.current();safs::View v{float(vp.X),float(vp.Y),float(vp.Width),float(vp.Height)};
  // Deliberately transient default-pool texture: no resource survives into Reset/ResetEx.
  safs::D3D9Surface gpu;
  const int selected=field<int>(m,0x54);bool mouse=field<byte>(m,0xb8)!=0;
  if(!gpu.upload(d,*s)||!gpu.draw(d,v,s,selected,mouse?field<int>(m,0xbc):-1,mouse?field<int>(m,0xc0):-1)){report(r,p,"D3D9 upload/draw failed; vanilla fallback");r.hide();return result;}
  if(r.visible!=p)report(r,p,"custom page rendered");
  r.visible=p;r.stamp=GetTickCount64();r.view=v;r.pointer.selected=selected;
 } catch(...) {r.disabled=true;r.hide();debug("Hudimizer: renderer exception; vanilla fallback\n");}
 return result;
}
void __fastcall inputHook(void* m,void*,int down,int up,int enter,int exit,int wheel){
 auto native=reinterpret_cast<Process>(inputAddr);auto& r=runtime();
 if(reinterpret_cast<uintptr_t>(m)!=manager){native(m,down,up,enter,exit,wheel);return;}
 unsigned p=field<byte>(m,0x15d);
 if(!r.disabled&&r.visible==p&&GetTickCount64()-r.stamp<500&&eligible(m,p)&&r.workspace.current()){
  auto* d=*reinterpret_cast<IDirect3DDevice9**>(device);
  const auto i=r.pointer.apply(p,*r.workspace.current(),r.view,field<int>(m,0xbc),field<int>(m,0xc0),field<byte>(m,0xb8)!=0,*reinterpret_cast<byte*>(0xB73418)!=0,*reinterpret_cast<byte*>(0xB7342C)!=0,focused(d),field<int>(m,0x54),byte(down)!=0,byte(up)!=0,byte(enter)!=0,byte(exit)!=0);
  field<int>(m,0x54)=i.selected;
  native(m,i.down,i.up,i.enter,i.exit,0);
  if(field<byte>(m,0x15d)!=p||!field<byte>(m,0x5c))r.hide();else r.pointer.selected=field<int>(m,0x54);
 }else{r.hide();native(m,down,up,enter,exit,wheel);}
}
struct Patch{uintptr_t site;byte before[5];uintptr_t dest;DWORD prot=0;};
bool install(){
 if(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))!=0x400000)return false;
 if(!readable(table,sizeof(hud::kNativeTable))||!readable(manager,0x1b10)||!readable(device,4))return false;
 for(unsigned p=0;p<44;++p)if(!hud::compatible(reinterpret_cast<const byte*>(table),p))return false;
 // Verify original entrypoints in addition to the two branch instructions.
 const byte drawSig[]={0x83,0xec,0x30,0x56,0x8b,0xf1};const byte inputSig[]={0x56,0x8b,0xf1,0x80,0xbe,0x5d,0x01,0,0,0x2b};
 if(!readable(drawAddr,sizeof(drawSig))||!readable(inputAddr,sizeof(inputSig))||std::memcmp(reinterpret_cast<void*>(drawAddr),drawSig,sizeof(drawSig))||std::memcmp(reinterpret_cast<void*>(inputAddr),inputSig,sizeof(inputSig)))return false;
 Patch a[]={{0x57C324,{0xe9,0x27,0xf4,0xff,0xff},reinterpret_cast<uintptr_t>(&drawHook)},{0x58061B,{0xe8,0x60,0xae,0xff,0xff},reinterpret_cast<uintptr_t>(&inputHook)}};
 for(auto& p:a)if(!readable(p.site,5)||std::memcmp(reinterpret_cast<void*>(p.site),p.before,5))return false;
 unsigned changed=0;
 for(auto& p:a){if(!VirtualProtect(reinterpret_cast<void*>(p.site),5,PAGE_EXECUTE_READWRITE,&p.prot)){for(unsigned j=0;j<changed;++j){DWORD tmp;VirtualProtect(reinterpret_cast<void*>(a[j].site),5,a[j].prot,&tmp);}return false;}++changed;}
 for(auto& p:a){byte code[5]={p.before[0]};uint32_t rel=uint32_t(p.dest-p.site-5);std::memcpy(code+1,&rel,4);std::memcpy(reinterpret_cast<void*>(p.site),code,5);FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(p.site),5);}
 for(auto& p:a){DWORD tmp;VirtualProtect(reinterpret_cast<void*>(p.site),5,p.prot,&tmp);}return true;
}
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD reason,LPVOID){
 if(reason==DLL_PROCESS_ATTACH){DWORD n=GetModuleFileNameW(h,modulePath,MAX_PATH);if(!n||n>=MAX_PATH)return TRUE;
  wchar_t ini[MAX_PATH]{};std::memcpy(ini,modulePath,(n+1)*sizeof(wchar_t));wchar_t* slash=wcsrchr(ini,L'\\');if(!slash)return TRUE;
  const wchar_t suffix[]=L"\\hudimizer\\hudimizer.ini";if(size_t(slash-ini)+_countof(suffix)>MAX_PATH)return TRUE;std::memcpy(slash,suffix,sizeof(suffix));
  const wchar_t logSuffix[]=L"\\hudimizer\\Hudimizer.log";if(size_t(slash-ini)+_countof(logSuffix)<=MAX_PATH){std::memcpy(logPath,ini,(slash-ini)*sizeof(wchar_t));std::memcpy(logPath+(slash-ini),logSuffix,sizeof(logSuffix));}
  toggleVK=GetPrivateProfileIntW(L"Hudimizer",L"ToggleVK",0,ini);if(toggleVK>255)toggleVK=0;
  if(GetPrivateProfileIntW(L"Hudimizer",L"Enabled",0,ini))debug(install()?"Hudimizer: Hoodlum smoke hooks installed\n":"Hudimizer: signature/table mismatch; vanilla retained\n");
 }
 return TRUE;
}
