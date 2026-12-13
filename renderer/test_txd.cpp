#include "txd_surface.hpp"
#include <cassert>
#include <iostream>
using namespace safs;
int main(int argc,char** argv){
    assert(argc==3);unsigned page=std::stoul(argv[2]);std::string dir=argv[1];Surface s;assert(load_txd_page(dir,page,s));
    View v=s.fit(0,0,1920,1080);assert(s.hit(v,-1,-1,0xffff)==-1);
    for(auto r:s.regions){float x=v.x+(r.l+r.r)*.5f*v.w/s.width,y=v.y+(r.t+r.b)*.5f*v.h/s.height;assert(s.hit(v,x,y,uint16_t(1u<<r.slot))==int(r.slot));}
    std::vector<uint8_t> t,m;assert(read_bounded(dir+"/menu.txd",67109000,t));assert(read_bounded(dir+"/layout.sfm",264,m));auto old=s.bgra;
    for(size_t n:{size_t(0),size_t(11),size_t(12),t.size()-1}){auto bad=t;bad.resize(n);assert(!decode_txd_page(bad,m,page,s)&&s.bgra==old);}
    auto bad=t;bad[4]=0;bad[5]=0;bad[6]=0;bad[7]=0;assert(!decode_txd_page(bad,m,page,s));
    bad=t;bad[60]^=1;assert(!decode_txd_page(bad,m,page,s));
    bad=m;bad[8]^=1;assert(!decode_txd_page(t,bad,page,s));bad=m;bad[6]^=1;assert(!decode_txd_page(t,bad,page,s));
    if(!s.regions.empty()){bad=m;bad[24]=12;assert(!decode_txd_page(t,bad,page,s));}
    std::cout.write(reinterpret_cast<const char*>(s.bgra.data()),s.bgra.size());
}
