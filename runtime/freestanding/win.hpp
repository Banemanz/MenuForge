#pragma once
// Narrow Win32 ABI declarations. No SDK or CRT needed; x86 only.
using DWORD=unsigned long;using BOOL=int;using HANDLE=void*;using HINSTANCE=void*;using HWND=void*;using SIZE_T=unsigned int;using HRESULT=long;
static_assert(sizeof(void*)==4&&sizeof(DWORD)==4&&sizeof(wchar_t)==2,"Win32 x86");
#define WIN __stdcall
#define API extern "C" __declspec(dllimport)
struct MBI {void* BaseAddress;void* AllocationBase;DWORD AllocationProtect;SIZE_T RegionSize;DWORD State,Protect,Type;};
API DWORD WIN GetModuleFileNameW(HINSTANCE,wchar_t*,DWORD);
API HINSTANCE WIN GetModuleHandleW(const wchar_t*);
API DWORD WIN GetPrivateProfileIntW(const wchar_t*,const wchar_t*,int,const wchar_t*);
API HANDLE WIN CreateFileW(const wchar_t*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
API BOOL WIN ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
API BOOL WIN WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
API BOOL WIN CloseHandle(HANDLE);
API BOOL WIN GetFileSizeEx(HANDLE,long long*);
API void* WIN VirtualAlloc(void*,SIZE_T,DWORD,DWORD);
API BOOL WIN VirtualFree(void*,SIZE_T,DWORD);
API SIZE_T WIN VirtualQuery(const void*,MBI*,SIZE_T);
API BOOL WIN VirtualProtect(void*,SIZE_T,DWORD,DWORD*);
API BOOL WIN FlushInstructionCache(HANDLE,const void*,SIZE_T);
API HANDLE WIN GetCurrentProcess();
API DWORD WIN GetTickCount();
API void WIN OutputDebugStringA(const char*);
API HWND WIN GetForegroundWindow();
API short WIN GetAsyncKeyState(int);
inline bool failed(HRESULT h){return h<0;}
inline void* alloc(u32 n){return VirtualAlloc(nullptr,n,0x3000,4);}
inline void freebuf(void* p){if(p)VirtualFree(p,0,0x8000);}
inline bool readable(u32 a,u32 n){MBI q{};if(!VirtualQuery((void*)a,&q,sizeof(q))||q.State!=0x1000||(q.Protect&0x101))return false;u32 base=(u32)q.BaseAddress;return a>=base&&a-base<=q.RegionSize&&n<=q.RegionSize-(a-base);}
