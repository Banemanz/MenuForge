#pragma once
// Native special screens use a uniform viewport transform. Mouse coordinates
// are inverse-mapped only during the audited native routines, never globally.
// Only a fresh press in the map can start a native drag. Cancel on exit
// even when the physical button is still held on the next frame.
struct MapDrag {
 bool owned=false;
 bool suppress(bool inside,bool down,bool old){
  if(!down){bool blocked=old&&!owned;owned=false;return blocked;}
  owned=inside&&(!old||owned);
  return !owned;
 }
};
inline bool specialPage(u32 p){return p==5||p==38;}
inline View fitViewport(View src,View dest){if(!(src.w>0&&src.h>0&&dest.w>0&&dest.h>0))return {};if(dest.w*src.h>dest.h*src.w){float w=dest.h*src.w/src.h;dest.x+=(dest.w-w)*.5f;dest.w=w;}else{float h=dest.w*src.h/src.w;dest.y+=(dest.h-h)*.5f;dest.h=h;}return dest;}
inline bool inversePointer(View src,View dst,int x,int y,int& ox,int& oy){if(!(src.w>0&&src.h>0&&dst.w>0&&dst.h>0&&x>=dst.x&&y>=dst.y&&x<dst.x+dst.w&&y<dst.y+dst.h))return false;ox=int(src.x+(x-dst.x)*src.w/dst.w);oy=int(src.y+(y-dst.y)*src.h/dst.h);return true;}
inline bool specialReady(const Surface& s,u32 p){if(!specialPage(p)||s.page!=p)return false;return p==38?s.count==0:s.count==1&&s.regions[0].slot==0;}
struct SpecialPresentation{u32 page=44,tick=0;View src{},dst{};bool valid(u32 p,u32 now)const{return page==p&&now-tick<500&&dst.w>0&&dst.h>0;}void clear(){page=44;}};
