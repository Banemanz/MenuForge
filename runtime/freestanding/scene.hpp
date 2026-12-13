#pragma once
// Coordinates are normalized to source texture space, never to clickable regions.
struct SceneSpec{
 u32 mode=0,period=0,amount=0;
 bool parse(const u8* data,u32 n,u32 page){
  if(!data||n!=20||rd(data)!=0x314f4d48||rd(data+4)!=page||page>=44||page==7||page==33||page==5||page==38)return false;
  mode=rd(data+8);period=rd(data+12);amount=rd(data+16);
  return mode>=1&&mode<=4&&period>=2000&&period<=120000&&amount>=1&&amount<=25;
 }
 View crop(u32 elapsed)const{
  if(!period)return {0,0,1,1};
  float t=float(elapsed%period)*2.f/period;
  if(t>1)t=2-t;
  t=t*t*(3-2*t);
  float margin=amount*.01f*(mode==1?t:1.f);
  return {margin*((mode==2||mode==4)?t:.5f),margin*(mode==3?t:mode==4?1.f-t:.5f),1.f-margin,1.f-margin};
 }
};
