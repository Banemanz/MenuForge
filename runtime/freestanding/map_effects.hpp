#pragma once
// HWR4 visual-only settings. Zero-initialized legacy settings are opaque/fit.
struct MapEffects {
 u32 flags=0,key=0x728cb0,tolerance=0,waterAlpha=100,left=0,right=0,top=0,bottom=0,replacement=0;
 bool stretch()const{return (flags&1)!=0;}
 bool hasWater()const{return (flags&6)!=0;}
 bool hasEdges()const{return left||right||top||bottom;}
 bool active()const{return hasWater()||hasEdges();}
 bool valid()const{return flags<=7&&replacement<=0xffffff&&key<=0xffffff&&tolerance<=64&&waterAlpha<=100&&left<=50&&right<=50&&top<=50&&bottom<=50;}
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
 void build(View v,const MapEffects& e,u32 brightness){
  count=0;float xs[18],ys[18];u32 steps=(e.left||e.right)&&(e.top||e.bottom)?8:1;
  u32 nx=axis(xs,e.left,e.right,steps),ny=axis(ys,e.top,e.bottom,steps);
  auto vertex=[&](u32 x,u32 y){float u=xs[x],t=ys[y];u32 a=u32(clamp(ramp(u,e.left,e.right)*ramp(t,e.top,e.bottom))*255+.5f);return MapFadeVertex{v.x+v.w*u-.5f,v.y+v.h*t-.5f,0,1,(a<<24)|brightness*0x010101u,u,t};};
  for(u32 y=1;y<ny;y++)for(u32 x=1;x<nx;x++){
   auto a=vertex(x-1,y-1),b=vertex(x,y-1),c=vertex(x-1,y),d=vertex(x,y);
   vertices[count++]=a;vertices[count++]=b;vertices[count++]=c;vertices[count++]=c;vertices[count++]=b;vertices[count++]=d;
  }
 }
};
