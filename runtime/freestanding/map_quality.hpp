#pragma once
#include "map_effects.hpp"
// Work only on immutable decoded texels. Hysteresis joins thin water channels
// and larger compression-shifted patches to strong water seeds. A candidate
// must remain near the calibrated water chroma; no unrestricted flood fill.
inline bool mapWaterWeak(u32 p,const MapEffects& e){
 int kr=int(e.key>>16&255),kg=int(e.key>>8&255),kb=int(e.key&255);
 int r=int(p>>16&255)-kr,g=int(p>>8&255)-kg,b=int(p&255)-kb;
 int limit=int(e.tolerance)+32;if(limit>72)limit=72;
 int chroma=int(e.tolerance)+8;if(chroma>24)chroma=24;
 if(keyDistance(p,e.key)<=limit&&keyMax(keyAbs(r-g),keyMax(keyAbs(g-b),keyAbs(r-b)))<=chroma)return true;
 // Compression and antialiasing attenuate chroma towards neutral. Compare
 // the opponent-color direction independently of saturation, with a bounded
 // luma shift. Works for arbitrary chromatic keys, not just stock blue.
 int u=kr-kg,v=kb-kg,x=u+r-g,y=v+b-g,den=u*u+v*v,dot=x*u+y*v;
 if(den<400||dot*100<den*32||dot*100>den*175)return false;
 int cross=keyAbs(x*v-y*u),span=keyAbs(u)+keyAbs(v);
 return cross<=span*keyMax(9,int(e.tolerance))&&keyAbs(r+g+b)<=3*limit&&keyDistance(p,e.key)<=limit+16;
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
// A small, bounded foreground/water mixture fit. Use nearby opaque candidates
// from the immutable source. Require genuine water support and reject flat
// dark lines / arbitrary colors. Estimate coverage, not simply erase blue.
inline u32 mapShore(const u32* src,const u8* mask,u32 w,u32 h,u32 i,const MapEffects& e){
 u32 p=src[i];int x=i%w,y=i/w,near=0;
 int pr=int(p>>16&255),pg=int(p>>8&255),pb=int(p&255);
 if(keyMax(pr,keyMax(pg,pb))<50)return keyMapPixel(p,e);
 int wr=int(e.key>>16&255),wg=int(e.key>>8&255),wb=int(e.key&255);
 // Use actual nearby water color, reducing bias from texture quantization.
 int sr=0,sg=0,sb=0;
 for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
  int xx=x+dx,yy=y+dy;if(xx<0||yy<0||xx>=int(w)||yy>=int(h))continue;u32 j=yy*w+xx;
  if(mask[j]!=2)continue;
  if(keyDistance(src[j],e.key)<=int(e.tolerance)+8){sr+=src[j]>>16&255;sg+=src[j]>>8&255;sb+=src[j]&255;++near;}
 }
 if(!near)return keyMapPixel(p,e);
 wr=(wr*2+sr)/(near+2);wg=(wg*2+sg)/(near+2);wb=(wb*2+sb)/(near+2);
 int dr=pr-wr,dg=pg-wg,db=pb-wb;
 int best=100000,coverage=255;u32 fg=p;
 for(int dy=-3;dy<=3;dy++)for(int dx=-3;dx<=3;dx++){
  int xx=x+dx,yy=y+dy,dist=keyAbs(dx)+keyAbs(dy);if(!dist||dist>4||xx<0||yy<0||xx>=int(w)||yy>=int(h))continue;
  u32 j=yy*w+xx;if(mask[j]||keyDistance(src[j],e.key)<int(e.tolerance)+12)continue;
  u32 q=src[j];int r=int(q>>16&255)-wr,g=int(q>>8&255)-wg,b=int(q&255)-wb,den=r*r+g*g+b*b;
  if(den<1600)continue;int dot=dr*r+dg*g+db*b;if(dot<=0||dot>=den)continue;
  int a=(dot*255+den/2)/den;if(a<8||a>232)continue;
  int er=keyAbs(dr-r*a/255),eg=keyAbs(dg-g*a/255),eb=keyAbs(db-b*a/255),error=keyMax(er,keyMax(eg,eb));
  if(error>10)continue;
  // Prefer a close foreground estimate; weakly favor less aggressive alpha
  // when two different land colors explain the same compressed texel.
  int score=error*12+dist*7+(255-a)/16;
  if(score<best){best=score;coverage=a;fg=q;}
 }
 if(coverage==255)return keyMapPixel(p,e);
 // RGB recovery is constrained by the chosen foreground. Avoid amplifying
 // compression noise at near-zero alpha; retain original land detail at high alpha.
 u32 water=(u32(wr)<<16)|(u32(wg)<<8)|u32(wb);
 return mapMixAlpha(fg|0xff000000u,keyMapPixelMix(water,e,0),coverage,255-coverage);
}
inline bool mapQualityMask(const u32* src,u32* dst,u8* mask,u32* queue,u32 w,u32 h,const MapEffects& e){
 if(!src||!dst||!mask||!queue||!w||!h||w>2048||h>2048)return false;
 const u32 n=w*h;u32 tail=0,head=0;
 if(!(e.flags&4)&&(!(e.flags&2)||e.waterAlpha==100)){for(u32 i=0;i<n;i++){dst[i]=src[i]|0xff000000u;mask[i]=0;}return true;}
 auto sample=[&](int x,int y){return src[y*w+x];};
 for(u32 i=0;i<n;i++){
  u32 p=src[i];int distance=keyDistance(p,e.key);bool seed=distance<=int(e.tolerance);
  if(!seed&&e.tolerance&&waterCandidate(p,e)){
   MapEffects test=e;test.flags=2;test.waterAlpha=0;seed=(cleanMapPixel(p,i%w,i/w,w,h,test,sample)>>24)==0;
  }
  mask[i]=seed?2:e.tolerance&&mapWaterWeak(p,e)?1:0;
  if(seed)queue[tail++]=i;
 }
 auto flood=[&](){while(head<tail){u32 i=queue[head++],x=i%w,y=i/w;
  auto visit=[&](u32 j){if(mask[j]==1){mask[j]=2;queue[tail++]=j;}};
  if(x)visit(i-1);if(x+1<w)visit(i+1);if(y)visit(i-w);if(y+1<h)visit(i+w);
  // Connect diagonal river pixels only when an orthogonal neighbor is water.
  if(x&&y&&(mask[i-1]==2||mask[i-w]==2))visit(i-w-1);
  if(x+1<w&&y&&(mask[i+1]==2||mask[i-w]==2))visit(i-w+1);
  if(x&&y+1<h&&(mask[i-1]==2||mask[i+w]==2))visit(i+w-1);
  if(x+1<w&&y+1<h&&(mask[i+1]==2||mask[i+w]==2))visit(i+w+1);
 }};
 flood();
 // One non-propagating gap repair: compression may split a thin channel
 // with a single noncandidate texel. Require two established water neighbors
 // within 2 pixels. Mark pending seeds separately before expanding them.
 for(u32 i=0;i<n;i++)if(mask[i]==1){int x=i%w,y=i/w,support=0;
  for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){int xx=x+dx,yy=y+dy;if(xx>=0&&yy>=0&&xx<int(w)&&yy<int(h)&&mask[yy*w+xx]==2)++support;}
  if(support>=2)mask[i]=3;
  else {
   // A disjoint narrow channel may have no exact-key texel after compression.
   // Require a coherent local run of near-key opponent colors, not one blue dot.
   u32 p=src[i];int coherent=0;
   for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
    int xx=x+dx,yy=y+dy;if((!dx&&!dy)||xx<0||yy<0||xx>=int(w)||yy>=int(h))continue;
    u32 j=yy*w+xx;if(mask[j]&&keyDistance(src[j],p)<=16)++coherent;
   }
   if((coherent>=5||(support>=1&&coherent>=2))&&keyDistance(p,e.key)<=int(e.tolerance)+28)mask[i]=3;
  }
 }
 for(u32 i=0;i<n;i++)if(mask[i]==3){mask[i]=2;queue[tail++]=i;}
 flood();
 for(u32 i=0;i<n;i++){
  if(mask[i]==2){dst[i]=keyMapPixelMix(src[i],e,0);continue;}
  dst[i]=e.tolerance?mapShore(src,mask,w,h,i,e):keyMapPixel(src[i],e);
 }
 return true;
}
// Bounded, low-amplitude chroma smoothing. Preserve linework and alpha edges;
// reduce DXT/WebP color speckle without averaging dissimilar map regions.
inline void mapDeblock(const u32* src,u32* dst,u32 w,u32 h){
 for(u32 y=0;y<h;y++)for(u32 x=0;x<w;x++){
  u32 p=src[y*w+x],a=p>>24;int r=int(p>>16&255)*8,g=int(p>>8&255)*8,b=int(p&255)*8,n=8;
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   int xx=int(x)+dx,yy=int(y)+dy;if((!dx&&!dy)||xx<0||yy<0||xx>=int(w)||yy>=int(h))continue;u32 q=src[yy*w+xx];
   if(keyAbs(int(a)-int(q>>24))>4||keyDistance(p,q)>12)continue;
   int weight=(!dx||!dy)?2:1;r+=int(q>>16&255)*weight;g+=int(q>>8&255)*weight;b+=int(q&255)*weight;n+=weight;
  }
  dst[y*w+x]=(a<<24)|(u32((r+n/2)/n)<<16)|(u32((g+n/2)/n)<<8)|u32((b+n/2)/n);
 }
}
inline int mapClamp(int a,int lo,int hi){return a<lo?lo:a>hi?hi:a;}
inline u32 mapSample(const u32* src,int w,int h,int x,int y){return src[mapClamp(y,0,h-1)*w+mapClamp(x,0,w-1)];}
// Cubic reconstruction at quarter-pixel centers. Work in associated alpha,
// clamp overshoot to the 2x2 source footprint; use the lower-contrast diagonal
// triangulation to preserve slanted road and coastline edges instead of EPX
// hard corner substitutions. All integer math, no transcendental functions.
inline int mapAssociated(u32 p,int ch){return ch==3?int(p>>24)*255:int(p>>(ch*8)&255)*int(p>>24);}
inline int mapEdgeDistance(u32 a,u32 b){int d=keyAbs(int(a>>24)-int(b>>24));if((a>>24)<8||(b>>24)<8)return d;return keyMax(d,keyDistance(a,b));}
inline u32 mapCubicSample(const u32* src,int w,int h,int ix,int iy,int fx,int fy){
 const int coeff[2][4]={{-9,111,29,-3},{-3,29,111,-9}};
 const int* cx=coeff[fx==3],*cy=coeff[fy==3];u32 q[4][4];
 for(int j=0;j<4;j++)for(int k=0;k<4;k++)q[j][k]=mapSample(src,w,h,ix+k-1,iy+j-1);
 u32 a=q[1][1],b=q[1][2],c=q[2][1],d=q[2][2];
 int diag0=mapEdgeDistance(a,d),diag1=mapEdgeDistance(b,c),confidence=mapClamp(keyAbs(diag0-diag1)-12,0,64);
 int wa=0,wb=0,wc=0,wd=0;
 if(diag0<diag1){if(fx>=fy){wa=4-fx;wb=fx-fy;wd=fy;}else{wa=4-fy;wc=fy-fx;wd=fx;}}
 else {if(fx+fy<=4){wa=4-fx-fy;wb=fx;wc=fy;}else{wb=4-fy;wc=4-fx;wd=fx+fy-4;}}
 int values[4];for(int ch=0;ch<4;ch++){
  int av=mapAssociated(a,ch),bv=mapAssociated(b,ch),cv=mapAssociated(c,ch),dv=mapAssociated(d,ch);
  int lo=av,hi=av;int corners[]={bv,cv,dv};for(int t:corners){if(t<lo)lo=t;if(t>hi)hi=t;}
  int sum=0;for(int j=0;j<4;j++){int row=0;for(int k=0;k<4;k++)row+=cx[k]*mapAssociated(q[j][k],ch);sum+=cy[j]*row;}
  int cubic=mapClamp((sum+8192)/16384,lo,hi),tri=(av*wa+bv*wb+cv*wc+dv*wd+2)/4;
  values[ch]=(cubic*(128-confidence)+tri*confidence+64)/128;
 }
 u32 alpha=u32(mapClamp((values[3]+127)/255,0,255)),rgb=0;
 for(int ch=0;ch<3;ch++){int v=alpha?mapClamp((values[ch]+int(alpha)/2)/int(alpha),0,255):int(a>>(ch*8)&255);rgb|=u32(v)<<(ch*8);}
 return (alpha<<24)|rgb;
}
inline void mapScale2HQ(const u32* src,u32* dst,u32 w,u32 h){
 for(u32 y=0;y<h*2;y++)for(u32 x=0;x<w*2;x++){
  int ix=int(x/2)-(x%2==0),iy=int(y/2)-(y%2==0),fx=x%2?1:3,fy=y%2?1:3;
  dst[y*w*2+x]=mapCubicSample(src,int(w),int(h),ix,iy,fx,fy);
 }
}
// Optional external map: HMP1, square BGRA8, authoritative authored alpha.
// No paths, compression or game executable data accepted by this parser.
inline bool readMapArt(const u8* b,u32 n,Surface& out){
 if(!b||n<16||rd(b)!=0x31504d48u)return false;
 u32 w=rd(b+4),h=rd(b+8);if(!w||w!=h||w>2048||rd(b+12)||n!=16+w*h*4)return false;
 out={};out.w=w;out.h=h;out.pixels=b+16;return true;
}
