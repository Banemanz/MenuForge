#pragma once
// HWR4 visual-only settings. Zero-initialized legacy settings are opaque/fit.
struct MapEffects {
 u32 flags=0,key=0x728cb0,tolerance=0,waterAlpha=100,left=0,right=0,top=0,bottom=0,replacement=0,zoom=180,panX=50,panY=50;
 bool stretch()const{return (flags&1)!=0;}
 bool viewport()const{return (flags&8)!=0;}
 bool hasWater()const{return (flags&6)!=0;}
 bool hasEdges()const{return left||right||top||bottom;}
 bool active()const{return hasWater()||hasEdges();}
 bool valid()const{return flags<=15&&!(stretch()&&viewport())&&zoom>=50&&zoom<=400&&panX<=100&&panY<=100&&replacement<=0xffffff&&key<=0xffffff&&tolerance<=64&&waterAlpha<=100&&left<=50&&right<=50&&top<=50&&bottom<=50;}
 void constants(float (&c)[20],u32 brightness)const{
  c[0]=float(key>>16&255)/255;c[1]=float(key>>8&255)/255;c[2]=float(key&255)/255;c[3]=brightness/255.f;
  // Two RGB levels of feathering around the key threshold.
  c[4]=127.5f;c[5]=-float(tolerance)*.5f;c[6]=(flags&2)?1-waterAlpha*.01f:0;c[7]=1-c[6];
  c[16]=float(replacement>>16&255)/255;c[17]=float(replacement>>8&255)/255;c[18]=float(replacement&255)/255;c[19]=(flags&4)?1.f:0.f;
  const u32 fades[]={left,right,top,bottom};
  for(u32 i=0;i<4;i++){float inv=fades[i]?100.f/fades[i]:0.f;c[8+i]=(i&1)?-inv:inv;c[12+i]=fades[i]?((i&1)?inv:0.f):1.f;}
 }
};
// Original PS 2.0 program, encoded using D3D9 instruction/parameter tokens.
// One texture fetch, max-channel RGB distance, soft key, four edge ramps.
namespace MapPS {
constexpr u32 op(u32 code,u32 count){return code|(count<<24);}
constexpr u32 reg(u32 type,u32 n){return 0x80000000u|((type&7)<<28)|((type&24)<<8)|n;}
constexpr u32 dst(u32 type,u32 n,u32 mask=15,bool sat=false){return reg(type,n)|(mask<<16)|(sat?0x00100000u:0);}
constexpr u32 src(u32 type,u32 n,u32 sw=0xe4){return reg(type,n)|(sw<<16);}
constexpr u32 R=0,C=2,T=3,O=8,S=10,X=0,Y=0x55,Z=0xaa,W=0xff;
constexpr u32 code[]={
 0xffff0200,
 op(31,2),0x80000000,dst(T,0,3), // dcl t0.xy
 op(31,2),0x90000000,dst(S,0), // dcl_2d s0
 op(66,3),dst(R,0),src(T,0),src(S,0), // texld
 op(3,3),dst(R,1,7),src(R,0),src(C,0), // sub
 op(35,2),dst(R,1,7),src(R,1), // abs
 op(11,3),dst(R,1,1),src(R,1,X),src(R,1,Y),
 op(11,3),dst(R,1,1),src(R,1,X),src(R,1,Z),
 op(4,4),dst(R,1,1,true),src(R,1,X),src(C,1,X),src(C,1,Y),
 op(18,4),dst(R,3,7),src(R,1,X),src(R,0),src(C,4), // non-water keeps source RGB
 op(18,4),dst(R,0,7),src(C,4,W),src(R,3),src(R,0),
 op(4,4),dst(R,0,8),src(R,1,X),src(C,1,Z),src(C,1,W),
 // PS 2.0 permits one distinct c# register per instruction.
 op(1,2),dst(R,4),src(C,3),
 op(4,4),dst(R,2,3,true),src(T,0,X),src(C,2),src(R,4),
 op(4,4),dst(R,2,12,true),src(T,0,Y),src(C,2),src(R,4),
 op(5,3),dst(R,2,1),src(R,2,X),src(R,2,Y),
 op(5,3),dst(R,2,4),src(R,2,Z),src(R,2,W),
 op(5,3),dst(R,2,1),src(R,2,X),src(R,2,Z),
 op(5,3),dst(R,0,8),src(R,0,W),src(R,2,X),
 op(5,3),dst(R,0,7),src(R,0),src(C,0,W),
 op(1,2),dst(O,0),src(R,0),0x0000ffff
};
}

// Fixed-function edge fade. Subdivide only the ramp intervals; with 8 steps
// per corner axis the bilinear product interpolation error is <=1/256 before
// vertex color quantization. Single-axis fades need just one segment per ramp.
struct MapFadeVertex{float x,y,z,rhw;u32 color;float u,v;};
struct MapFadeMesh{
 static constexpr u32 Capacity=17*17*6;
 MapFadeVertex vertices[Capacity];u32 count=0;
 static float clamp(float f){return f<0?0:f>1?1:f;}
 static float ramp(float u,u32 a,u32 b){return (a?clamp(u*100.f/a):1.f)*(b?clamp((1-u)*100.f/b):1.f);}
 static u32 axis(float (&out)[18],u32 a,u32 b,u32 steps){
  u32 n=1;out[0]=0;float l=a*.01f,r=1-b*.01f;
  if(a)for(u32 i=1;i<=steps;i++)out[n++]=l*i/steps;
  if(r>out[n-1]+.000001f)out[n++]=r;
  if(b)for(u32 i=1;i<=steps;i++)out[n++]=r+(1-r)*i/steps;
  out[n-1]=1;return n;
 }
 void build(View v,const MapEffects& e,u32 brightness,View uv={0,0,1,1}){
  count=0;float xs[18],ys[18];u32 steps=(e.left||e.right)&&(e.top||e.bottom)?8:1;
  u32 nx=axis(xs,e.left,e.right,steps),ny=axis(ys,e.top,e.bottom,steps);
  auto vertex=[&](u32 x,u32 y){float u=xs[x],t=ys[y];u32 a=u32(clamp(ramp(u,e.left,e.right)*ramp(t,e.top,e.bottom))*255+.5f);return MapFadeVertex{v.x+v.w*u-.5f,v.y+v.h*t-.5f,0,1,(a<<24)|brightness*0x010101u,uv.x+u*uv.w,uv.y+t*uv.h};};
  for(u32 y=1;y<ny;y++)for(u32 x=1;x<nx;x++){
   auto a=vertex(x-1,y-1),b=vertex(x,y-1),c=vertex(x-1,y),d=vertex(x,y);
   vertices[count++]=a;vertices[count++]=b;vertices[count++]=c;vertices[count++]=c;vertices[count++]=b;vertices[count++]=d;
  }
 }
};

// Keep one world scale in canvas-height units. A wider box reveals more east/west;
// clamp scale only when necessary to prevent sampling beyond the full map.
inline View previewUV(View box,View canvas,const MapEffects& e){
 if(!e.viewport()||!(box.w>0&&box.h>0&&canvas.h>0))return {0,0,1,1};
 float side=canvas.h*e.zoom*.01f;if(side<box.w)side=box.w;if(side<box.h)side=box.h;
 float w=box.w/side,h=box.h/side;return {(1-w)*e.panX*.01f,(1-h)*e.panY*.01f,w,h};
}
// Match source RGB before brightness modulation. Input is BGRA8, alpha ignored
// deliberately: the original map capture's alpha is not meaningful.
inline int keyAbs(int v){return v<0?-v:v;}
inline int keyMax(int a,int b){return a>b?a:b;}
inline int keyDistance(u32 p,u32 k){return keyMax(keyAbs(int(p>>16&255)-int(k>>16&255)),keyMax(keyAbs(int(p>>8&255)-int(k>>8&255)),keyAbs(int(p&255)-int(k&255))));}
inline bool waterCandidate(u32 p,const MapEffects& e){
 int r=int(p>>16&255)-int(e.key>>16&255),g=int(p>>8&255)-int(e.key>>8&255),b=int(p&255)-int(e.key&255);
 // Allow correlated brightness shifts from RGB565/DXT quantization, but not
 // arbitrary colors. Chroma residual is bounded independently of brightness.
 int chroma=keyMax(keyAbs(r-g),keyMax(keyAbs(g-b),keyAbs(r-b)));
 int limit=int(e.tolerance)+24;if(limit>64)limit=64;
 int chromaLimit=int(e.tolerance)+4;if(chromaLimit>16)chromaLimit=16;
 return keyDistance(p,e.key)<=limit&&chroma<=chromaLimit;
}
inline u32 keyMapPixelMix(u32 p,const MapEffects& e,int mix){
 if(mix<0)mix=0;if(mix>2)mix=2;
 u32 rgb=p&0xffffff;if(e.flags&4){rgb=0;for(u32 shift=0;shift<=16;shift+=8){u32 a=(p>>shift)&255,c=(e.replacement>>shift)&255;rgb|=((a*mix+c*(2-mix)+1)/2)<<shift;}}
 u32 alpha=(e.flags&2)?(255*(e.waterAlpha*(2-mix)+100*mix)+100)/200:255;
 return (alpha<<24)|rgb;
}
inline u32 keyMapPixel(u32 p,const MapEffects& e){return keyMapPixelMix(p,e,keyDistance(p,e.key)-int(e.tolerance));}

// Remove only locally supported, chroma-compatible outliers. Strict tolerance
// zero retains the old exact key. No flood fill across roads or coastline.
// The sampler reads the immutable source, never a previously modified pixel.
template<class Sample> inline u32 cleanMapPixel(u32 p,int x,int y,int w,int h,const MapEffects& e,Sample sample){
 int mix=keyDistance(p,e.key)-int(e.tolerance);
 if(e.tolerance&&mix>0&&waterCandidate(p,e)){
  int strong=0,similar=0,total=0;
  for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   if((!dx&&!dy)||x+dx<0||y+dy<0||x+dx>=w||y+dy>=h)continue;
   u32 n=sample(x+dx,y+dy);++total;
   if(keyDistance(n,e.key)<=int(e.tolerance))++strong;
   if(waterCandidate(n,e)&&keyDistance(n,p)<=24)++similar;
  }
  // A water island surrounded by strict seeds, or a homogeneous patch of
  // slightly shifted water. Require >=3 neighbors even at texture borders.
  if(strong>=3&&strong*2>=total)mix=0;
  else if(total>=3&&similar>=3&&similar*4>=total*3)mix=0;
 }
 return keyMapPixelMix(p,e,mix);
}

// Direct native level-0 lock path (managed textures). Compressed map formats
// use RGB565 block endpoints; native alpha is intentionally replaced by key.
inline u32 map565(u32 x){u32 r=(x>>11)&31,g=(x>>5)&63,b=x&31;return ((r<<3|r>>2)<<16)|((g<<2|g>>4)<<8)|(b<<3|b>>2);}
inline u32 mixMapRGB(u32 a,u32 b,u32 wa,u32 wb,u32 div){u32 p=0;for(u32 s=0;s<=16;s+=8)p|=((((a>>s)&255)*wa+((b>>s)&255)*wb)/div)<<s;return p;}
inline bool keyMapRows(const void* source,int pitch,u32 format,void* dest,int outPitch,u32 w,u32 h,const MapEffects& e){
 if(!source||!dest||!w||!h||w>2048||h>2048||outPitch<int(w*4))return false;
 bool dxt1=format==0x31545844u,dxt=dxt1||format==0x33545844u||format==0x35545844u;
 u32 stride=dxt1?8:16,bytes=format==21||format==22?4:format==23||format==24||format==25?2:0;
 if((!dxt&&!bytes)||pitch<int(dxt?((w+3)/4)*stride:w*bytes))return false;
 auto sample=[&](int x,int y)->u32{
   const u8* row=(const u8*)source+(dxt?y/4:y)*pitch;
   u32 c=0;if(dxt){const u8* p=row+(x/4)*stride+(dxt1?0:8);u32 a=p[0]|u32(p[1])<<8,b=p[2]|u32(p[3])<<8;u32 c0=map565(a),c1=map565(b),i=(p[4+y%4]>>(2*(x%4)))&3;
    c=i==0?c0:i==1?c1:(!dxt1||a>b)?mixMapRGB(c0,c1,4-i,i-1,3):i==2?mixMapRGB(c0,c1,1,1,2):0;
   }else if(bytes==4)c=rd(row+x*4);else {u32 q=row[x*2]|u32(row[x*2+1])<<8;if(format==23)c=map565(q);else {u32 r=(q>>10)&31,g=(q>>5)&31,b=q&31;c=((r<<3|r>>2)<<16)|((g<<3|g>>2)<<8)|(b<<3|b>>2);}}
   return c;
 };
 for(u32 y=0;y<h;y++){
  u8* dst=(u8*)dest+y*outPitch;
  for(u32 x=0;x<w;x++){
   u32 v=cleanMapPixel(sample(x,y),x,y,w,h,e,sample);copybytes(dst+x*4,&v,4);
  }
 }return true;
}
