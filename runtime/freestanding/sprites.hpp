#pragma once
// MFQ1/MFQ2 is page-local. Records identify pixels and transforms only.
// Percentage sources, sampled once per frame only for MFQ3/4/5. No addresses
// or executable expressions are read from workspace data.
struct BindingFrame {
 u32 value[13]{};
 static u32 percent(float amount,u32 maximum){
  if(!maximum||!(amount>0&&amount<100000))return 0;
  return amount>=maximum?100:u32(amount*100/maximum+.5f);
 }
};
// Each of at most 64 input symbols expands to at most seven digits.
struct LiveCaption {
 u8 chars[448],emphasis[448];u32 size=0;
 void number(u32 n,u32 digits=1){
  u32 d=1;while(d<=n/10||digits>1){d*=10;if(digits>1)digits--;}
  for(;d;d/=10)chars[size++]=u8('0'+(n/d)%10);
 }
 void format(const u8* row,const BindingFrame& data,u32 source,u32 minutes,u32 page,int slot,u32 elapsed){
  size=0;u8 flags=0;
  for(u32 i=1;i<=*row;i++){
   u32 first=size;
   switch(row[i]){
   case 1:number(source?data.value[source]>100?100:data.value[source]:100);break;
   case 2:case 3:number(data.value[row[i]+9]);break;
   case 4:
    if(minutes<1440){number(minutes/60,2);chars[size++]=':';number(minutes%60,2);}
    else {chars[size++]='-';chars[size++]='-';chars[size++]=':';chars[size++]='-';chars[size++]='-';}
    break;
   case 5:number(page,2);break;
   case 6:if(slot>=0&&slot<12)number(u32(slot));else chars[size++]='-';break;
   case 7:number(elapsed/1000);break;
   case 8:chars[size++]=data.value[3]?'1':'0';break;
   case 9:flags|=1;break;
   case 11:flags|=2;break;
   case 12:flags=0;break;
   case 13:flags|=4;break;
   case 14:flags|=8;break;
   default:chars[size++]=row[i];
   }
   while(first<size)emphasis[first++]=flags;
  }
 }
};
struct CaptionLayout {
 u32 lines=1,length[4]{},longest=1;
 float w,h,top;
 void fit(const LiveCaption& label,View box){
  for(u32 i=0;i<label.size;i++){
   if(label.chars[i]==10){if(lines<4)lines++;continue;}
   u32 n=++length[lines-1];if(n>longest)longest=n;
  }
  h=box.h*.91f/lines;w=h*(2.f/3);
  if(w*longest>box.w*.94f){w=box.w*.94f/longest;h=w*1.5f;}
  top=box.y+(box.h-h*lines)*.5f;
 }
 float left(View box,u32 line,u32 align)const{
  float gap=box.w-w*length[line];
  return box.x+(align==1?box.w*.03f:align==2?gap-box.w*.03f:gap*.5f);
 }
};
struct SpritePose {View dst{};u32 alpha=0;float fraction=1;u32 fill=0;
 void crop(View& box)const{
  if(fraction==1)return;
  if(fill==5||fill==7){
   if(fill==5)box.y+=box.h*(1-fraction);
   box.h*=fraction;
  }else{
   if(fill==6)box.x+=box.w*(1-fraction);
   box.w*=fraction;
  }
 }};
struct SpriteSheet {
 const u8* links=nullptr;
 u32 gates=0;bool vitals=false;
 const u8* records=nullptr;
 u32 count=0,cw=0,ch=0;
 const u8* keys[16]{};const u8* captions[16]{};const u8* captionStyle=nullptr;const u8* extras=nullptr;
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
  if(!b||n<28||(rd(b)!=0x3151464d&&rd(b)!=0x3251464d&&rd(b)!=0x3351464d&&rd(b)!=0x3451464d&&rd(b)!=0x3551464d&&rd(b)!=0x3651464d&&rd(b)!=0x3751464d)||p>=44||rd(b+4)!=p)return false;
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
  if(b[3]>='3'){
   if(p==5||pos+4*num>end)return false;
   links=b+pos;
   for(u32 i=0;i<num;i++,pos+=4){
    if(b[3]=='3'&&(b[pos+1]>12||(b[pos+2]&127)>7))return false;
    if((b[pos+1]&15)>=11)vitals=true;
    if(b[pos]>i||(b[pos+1]&15)>12||(b[pos+1]>>4)>12||(b[pos+2]&127)>9||b[pos+3]>100)return false;
   }
  }
  if(b[3]=='2'||links){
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
  if(b[3]=='7'){
   if(pos+num*4>end)return false;
   extras=b+pos;
   for(u32 i=0;i<num;i++,pos+=4)if(b[pos+3]>13||(b[pos+3]&&!(links[4*i+1]>>4)))return false;
  }
  bool labels=b[3]>='5'&&(!extras||pos<end);
  if(labels){
   if(w<384||h<=576)return false;
   for(u32 i=0;i<num;i++){
    if(pos>=end||b[pos]>64||pos+1+b[pos]>end||rd(b+28+48*i+8)<=576)return false;
    if(b[pos])captions[i]=b+pos;
    u32 len=b[pos++],lines=1;
    for(u32 j=0;j<len;j++){
     u8 c=b[pos++];
     if(extras&&(c==9||(c>=11&&c<=14)))continue;
     if(c==10&&b[3]>='6'){if(++lines>4)return false;continue;}
     if(!c||(c>8&&c<32)||c==127)return false;
     if(c==2||c==3)vitals=true;
    }
   }
  }
  if(labels&&b[3]>='6'){
   if(pos+4*num!=end)return false;
   captionStyle=b+pos;
   for(u32 i=0;i<num;i++,pos+=4)if(b[pos+3]>2)return false;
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
 bool resolve(u32 i,View v,int slot,bool pressed,u32 elapsed,const BindingFrame& data,SpritePose* poses){
  auto& out=poses[i];out.alpha=0;out.fraction=1;
  u32 bit=1u<<i,clock=0;
  auto q=records+48*i;
  auto link=links?links+4*i:nullptr;
  u32 parent=link?link[0]:0,mode=link?link[2]&127:0;
  u32 value=link&&(link[1]&15)?data.value[link[1]&15]:100;
  if(value>100)value=100;
  if((parent&&!poses[parent-1].alpha)||(mode==1&&value<link[3])||(mode==2&&value>=link[3])||
     !active(i,slot,pressed,elapsed,clock)){
   gates&=~bit;playing&=~bit;return false;
  }
  if(link){
   if(!(gates&bit)){started[i]=elapsed;gates|=bit;}
   clock=elapsed-started[i];
   if((link[2]&128)&&clock>=rd(q+36))clock=rd(q+36);
  }
  out.dst=pose(q,v,clock,out.alpha,link&&(link[2]&128)&&clock==rd(q+36));
  if(parent){
   auto& p=poses[parent-1];auto base=records+48*(parent-1);
   float w=rd(base+12)*v.w/cw,h=rd(base+16)*v.h/ch;
   if(!(w>0&&h>0)){out.alpha=0;return false;}
   float sx=p.dst.w/w,sy=p.dst.h/h;
   out.dst={p.dst.x+(out.dst.x-v.x-rd(base+20)*v.w/cw)*sx,
            p.dst.y+(out.dst.y-v.y-rd(base+24)*v.h/ch)*sy,out.dst.w*sx,out.dst.h*sy};
   out.alpha=(out.alpha*p.alpha+127)/255;
  }
  if(mode==3)out.alpha=(out.alpha*value+50)/100;
  if(mode>=4&&mode<=7){out.fill=mode;out.fraction=value*.01f;if(!value)out.alpha=0;}
  return out.alpha!=0;
 }
 View pose(const u8* q,View v,u32 elapsed,u32& alpha,bool finalFrame=false)const{
  u32 ms=rd(q+36);
  if(auto f=keys[(q-records)/48]){
   float at=finalFrame?100.f:100.f*(elapsed%ms)/ms;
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
