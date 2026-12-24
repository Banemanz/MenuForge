#pragma once
#include "map_effects.hpp"
// Work only on immutable decoded texels. Hysteresis joins thin water channels
// and larger compression-shifted patches to strong water seeds. A candidate
// must remain near the calibrated water chroma; no unrestricted flood fill.
inline bool mapWaterWeak(u32 p,const MapEffects& e){
 int r=int(p>>16&255)-int(e.key>>16&255),g=int(p>>8&255)-int(e.key>>8&255),b=int(p&255)-int(e.key&255);
 int limit=int(e.tolerance)+32;if(limit>72)limit=72;
 int chroma=int(e.tolerance)+8;if(chroma>24)chroma=24;
 return keyDistance(p,e.key)<=limit&&keyMax(keyAbs(r-g),keyMax(keyAbs(g-b),keyAbs(r-b)))<=chroma;
}
inline u32 mapMixAlpha(u32 a,u32 b,u32 wa,u32 wb){
 // Straight-alpha output; interpolate associated RGB to avoid blue/black halos.
 u32 aa=(a>>24)*wa,ab=(b>>24)*wb,sum=aa+ab;
 u32 rgb=0;for(u32 s=0;s<=16;s+=8){u32 c=sum?(((a>>s&255)*aa+(b>>s&255)*ab+sum/2)/sum):((a>>s&255)*wa+(b>>s&255)*wb)/(wa+wb);rgb|=c<<s;}
 return (((sum+(wa+wb)/2)/(wa+wb))<<24)|rgb;
}
inline bool mapClose(u32 a,u32 b){return keyAbs(int(a>>24)-int(b>>24))<=16&&((a>>24)==0&&(b>>24)==0||keyDistance(a,b)<=18);}
inline void mapBleed(u32* data,u32 w,u32 h){
 // Fill invisible RGB from adjacent visible texels, without changing alpha.
 // Only visible pixels contribute, so in-place order cannot propagate colors.
 for(u32 y=0;y<h;y++)for(u32 x=0;x<w;x++){u32 i=y*w+x;if(data[i]>>24)continue;
  u32 r=0,g=0,b=0,n=0;for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int xx=int(x)+dx,yy=int(y)+dy;if(xx<0||yy<0||xx>=int(w)||yy>=int(h))continue;u32 p=data[yy*w+xx];if(!(p>>24))continue;r+=p>>16&255;g+=p>>8&255;b+=p&255;++n;}
  if(n)data[i]=(r/n<<16)|(g/n<<8)|b/n;
 }
}
inline void mapScale2(const u32* src,u32* dst,u32 w,u32 h){
 // Alpha-aware, tolerance-based EPX/Scale2x. Keep flat fills and thin lines;
 // smooth only supported diagonal corners. No sharpening ringing or AI detail.
 for(u32 y=0;y<h;y++)for(u32 x=0;x<w;x++){
  u32 i=y*w+x,e=src[i],b=src[(y?y-1:y)*w+x],d=src[y*w+(x?x-1:x)],f=src[y*w+(x+1<w?x+1:x)],hh=src[(y+1<h?y+1:y)*w+x];
  u32 a=e,c=e,g=e,j=e;
  if(!mapClose(b,hh)&&!mapClose(d,f)){
   if(mapClose(d,b))a=mapMixAlpha(e,d,1,3);
   if(mapClose(b,f))c=mapMixAlpha(e,f,1,3);
   if(mapClose(d,hh))g=mapMixAlpha(e,d,1,3);
   if(mapClose(hh,f))j=mapMixAlpha(e,f,1,3);
  }
  u32 k=y*4*w+x*2;dst[k]=a;dst[k+1]=c;dst[k+2*w]=g;dst[k+2*w+1]=j;
 }
}
inline bool mapQualityMask(const u32* src,u32* dst,u8* mask,u32* queue,u32 w,u32 h,const MapEffects& e){
 if(!src||!dst||!mask||!queue||!w||!h||w>2048||h>2048)return false;
 const u32 n=w*h;u32 tail=0,head=0;
 auto sample=[&](int x,int y){return src[y*w+x];};
 for(u32 i=0;i<n;i++){
  u32 p=src[i];int distance=keyDistance(p,e.key);bool seed=distance<=int(e.tolerance);
  if(!seed&&e.tolerance&&waterCandidate(p,e)){
   MapEffects test=e;test.flags=2;test.waterAlpha=0;seed=(cleanMapPixel(p,i%w,i/w,w,h,test,sample)>>24)==0;
  }
  mask[i]=seed?2:e.tolerance&&mapWaterWeak(p,e)?1:0;
  if(seed)queue[tail++]=i;
 }
 while(head<tail){u32 i=queue[head++],x=i%w,y=i/w;
  auto visit=[&](u32 j){if(mask[j]==1){mask[j]=2;queue[tail++]=j;}};
  if(x)visit(i-1);if(x+1<w)visit(i+1);if(y)visit(i-w);if(y+1<h)visit(i+w);
 }
 for(u32 i=0;i<n;i++){
  u32 p=src[i];if(mask[i]==2){dst[i]=keyMapPixelMix(p,e,0);continue;}
  dst[i]=keyMapPixel(p,e);
  // Recover the foreground of mixed shoreline pixels against a nearby
  // non-water texel, only for transparent-water mode and near a water seed.
  // No erosion of dark roads, no globally relaxed match on land.
  if(!e.tolerance||!(e.flags&2)||e.waterAlpha!=0||e.flags&4)continue;
  int x=i%w,y=i/w;bool near=false;
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){int xx=x+dx,yy=y+dy;if(xx>=0&&yy>=0&&xx<int(w)&&yy<int(h)&&mask[yy*w+xx]==2)near=true;}
  if(!near)continue;
  int pr=int(p>>16&255)-int(e.key>>16&255),pg=int(p>>8&255)-int(e.key>>8&255),pb=int(p&255)-int(e.key&255);
  int best=7,alpha=255;u32 fg=p;
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   int xx=x+dx,yy=y+dy;if((!dx&&!dy)||xx<0||yy<0||xx>=int(w)||yy>=int(h))continue;u32 j=yy*w+xx;if(mask[j])continue;u32 q=src[j];
   int r=int(q>>16&255)-int(e.key>>16&255),g=int(q>>8&255)-int(e.key>>8&255),b=int(q&255)-int(e.key&255),den=r*r+g*g+b*b;
   if(den<2304)continue;int dot=pr*r+pg*g+pb*b;if(dot<=0||dot>=den)continue;int a=(dot*255+den/2)/den;if(a<24||a>224)continue;
   int error=keyMax(keyAbs(pr-(r*a)/255),keyMax(keyAbs(pg-(g*a)/255),keyAbs(pb-(b*a)/255)));
   if(error<best){best=error;alpha=a;fg=q;}
  }
  if(alpha!=255)dst[i]=(u32(alpha)<<24)|(fg&0xffffff);
 }
 return true;
}
// Optional external map: HMP1, square BGRA8, authoritative authored alpha.
// No paths, compression or game executable data accepted by this parser.
inline bool readMapArt(const u8* b,u32 n,Surface& out){
 if(!b||n<16||rd(b)!=0x31504d48u)return false;
 u32 w=rd(b+4),h=rd(b+8);if(!w||w!=h||w>2048||rd(b+12)||n!=16+w*h*4)return false;
 out={};out.w=w;out.h=h;out.pixels=b+16;return true;
}
