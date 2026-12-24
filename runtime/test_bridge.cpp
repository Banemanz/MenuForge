#include "bridge.hpp"
#include "../renderer/workspace.hpp"
#include <cassert>
#include <iostream>
int main(int argc,char**argv){
 assert(argc==2);std::vector<unsigned char> table(hud::kNativeTable,hud::kNativeTable+9944);
 for(unsigned p=0;p<44;++p)assert(hud::compatible(table.data(),p));
 table[34*226+10+12]^=1;assert(hud::compatible(table.data(),34));
 table[34*226+10]^=1;assert(!hud::compatible(table.data(),34));
 safs::Workspace w;assert(w.attach(std::filesystem::absolute(argv[1])/"MenuForge.asi"));
 for(unsigned p:{1u,33u,34u,37u,41u}){
  assert(w.load(p)&&hud::ready(*w.current(),p));auto s=*w.current();auto v=safs::View{0,0,float(s.width),float(s.height)};auto q=s.regions[1];int x=(q.l+q.r)/2,y=(q.t+q.b)/2;hud::Pointer ptr;
  auto a=ptr.apply(p,s,v,x,y,true,true,false,true,0,false,false,false,false);assert(!a.enter&&a.selected==int(q.slot));
  a=ptr.apply(p,s,v,x,y,true,false,true,true,0,false,false,false,false);assert(a.enter&&a.selected==int(q.slot));
  a=ptr.apply(p,s,v,-1,-1,true,true,false,true,0,false,false,false,false);assert(!a.enter);
  a=ptr.apply(p,s,v,x,y,true,false,true,true,0,false,false,true,false);assert(!a.enter); // press outside, no dispatch
  ptr.clear();a=ptr.apply(p,s,v,x,y,true,false,true,true,0,false,false,true,false);assert(!a.enter); // stale release
  ptr.clear();a=ptr.apply(p,s,v,x,y,true,true,false,true,0,false,false,false,false);a=ptr.apply(p,s,v,x,y,true,false,true,false,0,false,false,true,false);assert(!a.enter&&!a.exit);
  ptr.clear();a=ptr.apply(p,s,v,x,y,false,false,false,true,0,false,true,true,false);assert(a.up&&a.enter&&a.selected==0); // native keyboard/controller retained
  auto missing=s;missing.regions.pop_back();assert(!hud::ready(missing,p));
 }
 assert(!hud::supported(5)&&!hud::supported(9)&&hud::supported(35));std::cout<<"Bridge tests passed: five pages, identity, click/release, stale release, focus, keyboard, fallback\n";
}
