#pragma once
#include <cstdint>
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>
namespace safs {
struct Region { uint32_t slot; int32_t l,t,r,b; };
struct View { float x,y,w,h; };
struct Surface {
    uint32_t page=0,width=0,height=0;
    std::vector<Region> regions;
    std::vector<uint8_t> bgra;
    static uint32_t u32(const uint8_t* p) {return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
    // Decode metadata and pixel bytes separately (TXD path avoids a redundant full-frame copy).
    bool decode_parts(const uint8_t* m,size_t ms,const uint8_t* pixels,size_t ps,uint32_t expected,uint32_t magic) {
        if(ms<24||u32(m)!=magic||expected>=44||u32(m+4)!=(1u|(expected<<16)))return false;
        Surface s;s.page=expected;s.width=u32(m+8);s.height=u32(m+12);const auto n=u32(m+16),len=u32(m+20);
        if(!s.width||!s.height||s.width>4096||s.height>4096||n>12||len!=uint64_t(s.width)*s.height*4||ms!=24+20*n||ps!=len||!pixels)return false;
        unsigned seen=0;
        for(unsigned i=0;i<n;++i){const auto* p=m+24+i*20;Region q{u32(p),int32_t(u32(p+4)),int32_t(u32(p+8)),int32_t(u32(p+12)),int32_t(u32(p+16))};
            if(q.slot>=12||(seen&(1u<<q.slot))||q.l<0||q.t<0||q.r<=q.l||q.b<=q.t||q.r>int(s.width)||q.b>int(s.height))return false;
            seen|=1u<<q.slot;s.regions.push_back(q);
        }
        s.bgra.assign(pixels,pixels+ps);*this=std::move(s);return true;
    }
    bool decode(const std::vector<uint8_t>& b,uint32_t expected){
        if(b.size()<24)return false;
        const auto n=u32(b.data()+16);if(n>12||b.size()<24+20*n)return false;
        const auto header=24+20*n;
        return decode_parts(b.data(),header,b.data()+header,b.size()-header,expected,0x52464153u);
    }
    bool load(const std::string& path,unsigned expected){std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return false;auto n=f.tellg();if(n<24||n>67109128)return false;std::vector<uint8_t> b(static_cast<size_t>(n));f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),n))return false;return decode(b,expected);}
    View fit(float x,float y,float w,float h)const {if(!width||!height||!(w>0)||!(h>0))return {x,y,0,0};float k=std::min(w/width,h/height);return {x+(w-width*k)*.5f,y+(h-height*k)*.5f,width*k,height*k};}
    int hit(View v,float x,float y,uint16_t enabled) const {if(!(v.w>0)||!(v.h>0)||!(x>=v.x&&y>=v.y&&x<v.x+v.w&&y<v.y+v.h))return -1;float sx=(x-v.x)*width/v.w,sy=(y-v.y)*height/v.h;for(auto it=regions.rbegin();it!=regions.rend();++it)if((enabled&(1u<<it->slot))&&sx>=it->l&&sx<it->r&&sy>=it->t&&sy<it->b)return int(it->slot);return -1;}
};
}
