#pragma once
#include "surface.hpp"
#include <cstring>
#include <filesystem>
namespace safs {
struct ChunkCursor {
    const uint8_t* p; size_t n;
    bool take(uint32_t type,ChunkCursor& result){
        if(n<12||Surface::u32(p)!=type||Surface::u32(p+8)!=0x1803ffffu)return false;
        size_t len=Surface::u32(p+4);if(len>n-12)return false;
        result={p+12,len};p+=12+len;n-=12+len;return true;
    }
};
inline unsigned u16(const uint8_t* p){return unsigned(p[0])|(unsigned(p[1])<<8);}
inline bool read_bounded(const std::filesystem::path& path,size_t limit,std::vector<uint8_t>& b){
    std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)return false;
    auto n=f.tellg();if(n<0||uint64_t(n)>limit)return false;
    b.resize(static_cast<size_t>(n));f.seekg(0);return bool(f.read(reinterpret_cast<char*>(b.data()),n));
}
inline bool decode_txd_page(const std::vector<uint8_t>& txd,const std::vector<uint8_t>& meta,unsigned page,Surface& out){
    if(page>=44||meta.size()<24||meta.size()>264||std::memcmp(meta.data(),"SFM1",4))return false;
    ChunkCursor file{txd.data(),txd.size()},root{},info{},native{},body{},ext{};
    if(!file.take(0x16,root)||file.n||!root.take(1,info)||info.n!=4||u16(info.p)!=1||u16(info.p+2)!=2)return false;
    if(!root.take(0x15,native)||!native.take(1,body)||!native.take(3,ext)||ext.n||native.n||!root.take(3,ext)||ext.n||root.n||body.n<92)return false;
    const auto* p=body.p;
    const char name[]={'p','a','g','e','_',char('0'+page/10),char('0'+page%10),0};
    if(Surface::u32(p)!=9||std::memcmp(p+8,name,sizeof(name))||Surface::u32(p+72)!=0x500||Surface::u32(p+76)!=21||p[84]!=32||p[85]!=1||p[86]!=4||p[87]>1)return false;
    unsigned w=u16(p+80),h=u16(p+82);const auto len=Surface::u32(p+88);
    if(!w||!h||w>4096||h>4096||len!=uint64_t(w)*h*4||body.n!=92+uint64_t(len))return false;
    if(Surface::u32(meta.data()+8)!=w||Surface::u32(meta.data()+12)!=h||Surface::u32(meta.data()+20)!=len)return false;
    auto count=Surface::u32(meta.data()+16);if(count>12||meta.size()!=24+20*count)return false;
    Surface candidate;if(!candidate.decode_parts(meta.data(),meta.size(),p+92,len,page,0x314d4653u))return false;
    #include "native_slot_masks.inc"
    for(const auto& r:candidate.regions)if(!(kNativeHitSlots[page]&(1u<<r.slot)))return false;
    out=std::move(candidate);return true;
}
inline bool load_txd_page(const std::filesystem::path& dir,unsigned page,Surface& out){
    std::vector<uint8_t> txd,meta;
    return read_bounded(dir/"menu.txd",67109000,txd)&&read_bounded(dir/"layout.sfm",264,meta)&&decode_txd_page(txd,meta,page,out);
}
}
