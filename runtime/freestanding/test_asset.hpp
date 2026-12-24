#pragma once
#include "packed_assets.hpp"
#include <cassert>
#include <vector>

// Run legacy differential decoders on the same bytes as runtime::readfile.
inline void decodeFixture(std::vector<u8>& data){
 if(data.size()<4||rd(data.data())!=0x3143464du)return;
 u32 n=packedSize(data.data(),data.size(),67109376u);
 assert(n);
 std::vector<u8> raw(n);
 assert(unpackAsset(data.data(),data.size(),raw.data(),n));
 data.swap(raw);
}
