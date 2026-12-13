#include "surface.hpp"
#include <cassert>
#include <iostream>
using namespace safs;
int main(int argc,char**argv){assert(argc==3);unsigned pid=std::stoul(argv[2]);Surface s;assert(s.load(argv[1],pid));assert(s.bgra.size()==s.width*s.height*4);View v=s.fit(0,0,1920,1080);assert(v.w<=1920.01f&&v.h<=1080.01f);assert(s.hit(v,-1,-1,0xffff)==-1);assert(s.hit(v,v.x+v.w/2,v.y+v.h/2,0)==-1);for(auto r:s.regions){float x=v.x+(r.l+r.r)*.5f*v.w/s.width,y=v.y+(r.t+r.b)*.5f*v.h/s.height;assert(s.hit(v,x,y,uint16_t(1u<<r.slot))==int(r.slot));}
std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t>b((std::istreambuf_iterator<char>(f)),{});auto old=s.bgra;b.pop_back();assert(!s.decode(b,pid)&&s.bgra==old);b.push_back(0);b[16]=13;assert(!s.decode(b,pid));std::cout.write(reinterpret_cast<const char*>(s.bgra.data()),s.bgra.size());}
