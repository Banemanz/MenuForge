#include "test_asset.hpp"
#include "core.hpp"
#include "../bridge.hpp"
#include "../../renderer/workspace.hpp"
#include <cassert>
#include <iostream>
#include <random>
static void compare(const std::vector<u8>& txd,const std::vector<u8>& meta,unsigned p,bool input=false){
 Surface a{};safs::Surface b;bool x=decode(txd.data(),txd.size(),meta.data(),meta.size(),p,a),y=safs::decode_txd_page(txd,meta,p,b);assert(x==y);if(!x)return;
 assert(a.w==b.width&&a.h==b.height&&a.count==b.regions.size());assert(equalbytes(a.pixels,b.bgra.data(),a.w*a.h*4));
 for(unsigned i=0;i<a.count;i++){auto q=a.regions[i];auto r=b.regions[i];assert(q.slot==r.slot&&q.l==r.l&&q.t==r.t&&q.r==r.r&&q.b==r.b);}
 assert(ready(a,p)==hud::ready(b,p));
 if(!input||!ready(a,p))return;
 Pointer ptr{44,-1,-1,false};hud::Pointer ref;std::mt19937 rng(p);View v{0,0,float(a.w),float(a.h)};safs::View rv{0,0,v.w,v.h};
 bool old=false;int sel=0;for(int i=0;i<10000;i++){int mx=int(rng()%(a.w+20))-10,my=int(rng()%(a.h+20))-10;bool now=rng()%2,focus=rng()%10!=0,mouse=rng()%2,down=rng()%7==0,up=rng()%7==0,enter=rng()%7==0,exit=rng()%7==0;if(i%113==0){ptr.clear();ref.clear();}auto u=ptr.apply(p,a,v,mx,my,mouse,now,old,focus,sel,down,up,enter,exit);auto z=ref.apply(p,b,rv,mx,my,mouse,now,old,focus,sel,down,up,enter,exit);assert(u.selected==z.selected&&u.down==z.down&&u.up==z.up&&u.enter==z.enter&&u.exit==z.exit);old=now;sel=u.selected;}
}
int main(int argc,char** argv){
 std::vector<u8> live(kNativeTable,kNativeTable+sizeof(kNativeTable));live[33*226+10+5*18]=5;assert(!compatible(live.data(),33)&&compatible(live.data(),41)&&compatible(live.data(),34));
 Surface bg{};bg.page=33;assert(backgroundReady(bg,33));bg.count=1;assert(!backgroundReady(bg,33));
assert(argc==2);std::filesystem::path root=argv[1];std::mt19937 rng(7);unsigned variants=0;for(unsigned p=0;p<44;p++){assert(compatible(kNativeTable,p));std::string id{char('0'+p/10),char('0'+p%10)};std::vector<u8> t,m;assert(safs::read_bounded(root/id/"menu.txd",67109000,t));assert(safs::read_bounded(root/id/"layout.sfm",264,m));decodeFixture(t);compare(t,m,p,true);Surface a{};assert(decode(t.data(),t.size(),m.data(),m.size(),p,a));if(supported(p)){assert(ready(a,p));for(u32 j=0;j<a.count;j++){auto& r=a.regions[j];assert(hit(a,{0,0,float(a.w),float(a.h)},(r.l+r.r)*.5f,(r.t+r.b)*.5f,mask(p))==int(r.slot));}}
 if(backgroundPage(p)){std::vector<u8> bt,bm;if(safs::read_bounded(root/id/"background.txd",67109000,bt)){decodeFixture(bt);assert(safs::read_bounded(root/id/"background.sfm",264,bm));Surface z{};assert(decode(bt.data(),bt.size(),bm.data(),bm.size(),p,z)&&backgroundReady(z,p));compare(bt,bm,p);}}
 for(unsigned i=0;i<30;i++){auto pos=rng()%std::min<size_t>(t.size(),150);t[pos]^=0x80;compare(t,m,p);t[pos]^=0x80;variants++;}for(unsigned i=0;i<30;i++){auto pos=rng()%m.size();m[pos]^=0x80;compare(t,m,p);m[pos]^=0x80;variants++;}for(unsigned n:{0u,1u,12u,24u,100u}){auto tr=t;tr.resize(n);compare(tr,m,p);variants++;}}
 std::cout<<"44 pages exact pixel/region parity; "<<variants<<" malformed variants; expanded static page input parity; all passed\n";
}
