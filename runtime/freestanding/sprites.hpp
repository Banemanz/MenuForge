#pragma once
// MFQ1/MFQ2 is page-local. Records identify pixels and transforms only.
struct SpriteSheet {
 const u8* records=nullptr;
 u32 count=0,cw=0,ch=0;
 const u8* keys[16]{};
 u8 trigger[16]{};
 u32 started[16]{},playing=0;
 bool active(u32 i,int slot,bool pressed,u32 now,u32& clock){
  u32 t=trigger[i],bit=1u<<i;
  if(!t){clock=now;return true;}
  if(slot!=int(t&15)-1||((t&16)&&!pressed)){playing&=~bit;return false;}
  if(!(playing&bit)){started[i]=now;playing|=bit;}
  clock=now-started[i];return true;
 }
 u8 index[64]{};
 bool parse(const u8* b,u32 n,u32 p,Surface& s){
  *this={};
  if(!b||n<28||(rd(b)!=0x3151464d&&rd(b)!=0x3251464d)||p>=44||rd(b+4)!=p)return false;
  u32 w=rd(b+8),h=rd(b+12),num=rd(b+24);
  cw=rd(b+16);ch=rd(b+20);
  if(!w||!h||w>4096||h>4096||!num||num>(p==5?63u:16u)||n<28+48*num+4*w*h)return false;
  if(p==5?(cw||ch):(!cw||!ch||cw>4096||ch>4096||p==7||p==33||p==38))return false;
  u32 prev=0;
  for(u32 i=0;i<num;i++){
   auto q=b+28+i*48;
   u32 id=rd(q),x=rd(q+4),y=rd(q+8),a=rd(q+12),d=rd(q+16);
   if(id<=prev||!x||!y||x>=w||y>=h||!a||!d||a>=w-x||d>=h-y)return false;
   prev=id;
   if(p==5){
    if(id>=64||a!=d||a>256||rd(q+20)||rd(q+24)||rd(q+28)!=100||rd(q+32)!=100||rd(q+36)||rd(q+40)||rd(q+44))return false;
    index[id]=u8(i+1);
   }else if(id<256||id>=384||a>cw||d>ch||rd(q+20)>cw-a||rd(q+24)>ch-d||
            rd(q+28)>200||rd(q+32)>200||rd(q+36)<250||rd(q+36)>120000||
            rd(q+40)<10||rd(q+40)>300||rd(q+44)>100)return false;
  }
  u32 pos=28+48*num,end=n-4*w*h;
  if(b[3]=='2'){
   if(p==5)return false;
   for(u32 i=0;i<num;i++){
    if(pos+2>end)return false;
    u32 t=trigger[i]=b[pos++];
    if(t>29||(t&15)>13||t==16)return false;
    u32 k=b[pos++];
    if(!k)continue;
    if(k<2||k>32||pos+k*6>end)return false;
    keys[i]=b+pos;
    for(u32 j=0;j<k;j++,pos+=6){
     auto f=b+pos;u32 scale=f[4]+256u*f[5];
     if((j?f[0]<=*(f-6):f[0]!=0)||f[1]>200||f[2]>200||f[3]>100||scale<10||scale>300)return false;
    }
    if(b[pos-6]!=100)return false;
   }
  }
  if(pos!=end)return false;
  records=b+28;count=num;s.page=p;s.w=w;s.h=h;s.pixels=b+pos;
  return true;
 }
 static View src(const u8* q){return {float(rd(q+4)),float(rd(q+8)),float(rd(q+12)),float(rd(q+16))};}
 const u8* icon(u32 address)const{
  u32 off=address-0xbaa250u;
  if(!count||off>=256||off%4||!index[off/4])return nullptr;
  return records+48*(index[off/4]-1);
 }
 View pose(const u8* q,View v,u32 elapsed,u32& alpha)const{
  u32 ms=rd(q+36);
  if(auto f=keys[(q-records)/48]){
   float at=100.f*(elapsed%ms)/ms;
   while(f[6]<at)f+=6;
   float u=(at-f[0])/(f[6]-f[0]);
   auto mix=[&](int j){return float(f[j])+(int(f[j+6])-f[j])*u;};
   float k=(mix(4)+256*mix(5))*.01f;
   alpha=u32(mix(3)*2.55f+.5f);
   float w=rd(q+12)*v.w/cw,h=rd(q+16)*v.h/ch;
   return {v.x+rd(q+20)*v.w/cw+v.w*(mix(1)-100)*.01f+w*(1-k)*.5f,
           v.y+rd(q+24)*v.h/ch+v.h*(mix(2)-100)*.01f+h*(1-k)*.5f,w*k,h*k};
  }
  float t=float(elapsed%ms)*2.f/ms;
  if(t>1)t=2-t;
  t=t*t*(3-2*t);
  float k=1+(float(rd(q+40))*.01f-1)*t;
  alpha=u32(255.f*(1+(float(rd(q+44))*.01f-1)*t)+.5f);
  float w=rd(q+12)*v.w/cw,h=rd(q+16)*v.h/ch;
  return {v.x+rd(q+20)*v.w/cw+v.w*(int(rd(q+28))-100)*.01f*t+w*(1-k)*.5f,
          v.y+rd(q+24)*v.h/ch+v.h*(int(rd(q+32))-100)*.01f*t+h*(1-k)*.5f,w*k,h*k};
 }
};
