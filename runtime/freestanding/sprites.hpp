#pragma once
// MFQ1 is page-local. Records identify pixels and transforms only.
struct SpriteSheet {
 const u8* records=nullptr;
 u32 count=0,cw=0,ch=0;
 u8 index[64]{};
 bool parse(const u8* b,u32 n,u32 p,Surface& s){
  *this={};
  if(!b||n<28||rd(b)!=0x3151464d||p>=44||rd(b+4)!=p)return false;
  u32 w=rd(b+8),h=rd(b+12),num=rd(b+24);
  cw=rd(b+16);ch=rd(b+20);
  if(!w||!h||w>4096||h>4096||!num||num>(p==5?63u:16u)||n!=28+48*num+4*w*h)return false;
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
  records=b+28;count=num;s.page=p;s.w=w;s.h=h;s.pixels=records+48*num;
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
