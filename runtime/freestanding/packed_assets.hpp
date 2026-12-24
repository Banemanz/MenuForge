#pragma once
#include "core.hpp"
// MFC1 disk envelope. No allocation, external library, or game state access.
inline u32 packedHash(const u8* p,u32 n){u32 h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
inline u32 packedSize(const u8* b,u32 n,u32 limit){if(!b||n<17||rd(b)!=0x3143464du)return 0;u32 size=rd(b+4);return size>n&&size<=limit&&size<=67109376u&&rd(b+8)==n-16?size:0;}
inline bool unpackAsset(const u8* b,u32 n,u8* dst,u32 size){
 if(!dst||packedSize(b,n,size)!=size||!size)return false;u32 i=16,o=0;
 auto length=[&](u32& len){if(len!=15)return true;for(;;){if(i>=n)return false;u32 v=b[i++];if(v>size||len>size-v)return false;len+=v;if(v!=255)return true;}};
 while(i<n){u32 token=b[i++],lit=token>>4;if(!length(lit)||lit>n-i||lit>size-o)return false;copybytes(dst+o,b+i,lit);i+=lit;o+=lit;
  if(i==n)return !(token&15)&&o==size&&packedHash(dst,size)==rd(b+12);
  if(n-i<2)return false;u32 offset=rd16(b+i);i+=2;if(!offset||offset>o)return false;u32 m=token&15;if(!length(m)||size-o<4||m>size-o-4)return false;m+=4;
  // Overlap is intentional. Non-overlapping copies can use the same loop.
  for(u32 j=0;j<m;j++)dst[o+j]=dst[o+j-offset];o+=m;
 }return false;
}
