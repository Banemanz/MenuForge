#include "packed_assets.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
#include <fstream>
#include <iterator>
#include <string>
#include <filesystem>
#include <cstdlib>
static std::vector<u8> file(const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(){
 // 64 A bytes: literal A, offset 1, match 63, empty final sequence.
 u8 b[22]={'M','F','C','1',64,0,0,0,6,0,0,0,0,0,0,0,0x1f,'A',1,0,44,0};
 u8 expected[64],out[64];for(auto& x:expected)x='A';u32 h=packedHash(expected,64);copybytes(b+12,&h,4);
 assert(packedSize(b,22,64)==64&&unpackAsset(b,22,out,64)&&equalbytes(out,expected,64));
 assert(!packedSize(b,22,63));for(u32 i=0;i<22;i++)assert(!unpackAsset(b,i,out,64));
 b[18]=0;assert(!unpackAsset(b,22,out,64));b[18]=1;b[12]^=1;assert(!unpackAsset(b,22,out,64));b[12]^=1;b[20]=45;assert(!unpackAsset(b,22,out,64));
 // Exhaust all single-byte mutations, including the header, match token,
 // offset, extension and trailing literal. Guard both sides of the output.
 b[20]=44;
 for(u32 i=0;i<sizeof(b);++i){
  u8 saved=b[i];
  for(u32 value=0;value<256;++value){
   b[i]=u8(value);
   u8 guarded[66]{};guarded[0]=0x55;guarded[65]=0xaa;
   bool ok=unpackAsset(b,sizeof(b),guarded+1,64);
   assert(guarded[0]==0x55&&guarded[65]==0xaa);
   if(ok)assert(equalbytes(guarded+1,expected,64));
   if(value==saved)assert(ok);
  }
  b[i]=saved;
 }
 unsigned count=0;unsigned long long bytes=0;
 if(const char* dir=std::getenv("MENUFORGE_PACK_FIXTURES"))for(const auto& entry:std::filesystem::directory_iterator(dir)){
  if(entry.path().extension()!=".mfc")continue;auto p=entry.path();auto raw=p;raw.replace_extension(".raw");auto src=file(p),want=file(raw);std::vector<u8> dst(want.size());
  assert(packedSize(src.data(),u32(src.size()),u32(want.size()))==want.size());assert(unpackAsset(src.data(),u32(src.size()),dst.data(),u32(dst.size()))&&dst==want);bytes+=want.size();++count;
 }
 std::printf("PASS: MFC1 bounds/overlap/checksum; %u Go-encoded assets, %llu exact decoded bytes\n",count,bytes);
}
