#pragma once
// Screen space, one triangle batch. No texture, font call or dynamic allocation.
inline float guideLength(float x,float y){
 float n=x*x+y*y;
 if(n<.0001f)return 0;
 float a=x<0?-x:x,b=y<0?-y:y,r=a>b?a:b;
 for(int i=0;i<4;i++)r=.5f*(r+n/r);
 return r;
}
struct GuideMesh {
 static constexpr u32 Capacity=6*(128*2+14*15+4);
 MapMarkerVertex vertices[Capacity];u32 count=0;
 void strip(float x,float y,float x2,float y2,float u,float v,u32 c){
  if(count+6>Capacity)return;
  MapMarkerVertex a{x-u,y-v,0,1,c},b{x+u,y+v,0,1,c},d{x2-u,y2-v,0,1,c},e{x2+u,y2+v,0,1,c};
  vertices[count++]=a;vertices[count++]=b;vertices[count++]=d;
  vertices[count++]=d;vertices[count++]=b;vertices[count++]=e;
 }
 void box(float x,float y,float w,float h,u32 color){
  strip(x,y+h*.5f,x+w,y+h*.5f,0,h*.5f,color);
 }
 void build(const Guide& g){
  count=0;
  if(g.a.valid&&g.b.valid){
   float dx=g.b.x-g.a.x,dy=g.b.y-g.a.y,len=guideLength(dx,dy);
   if(len>=1){
    float half=g.width*.5f;
    u32 n=g.dashed?1+u32(len/(g.width*3+9)):1;
    if(n>128)n=128;
    for(u32 i=0;i<n;i++){
     float t=float(i)/n,end=(i+((i+1==n)?1.f:.62f))/n;
     for(int pass=0;pass<2;pass++){
      float k=(half+(pass?0:1))/len;
      strip(g.a.x+dx*t,g.a.y+dy*t,g.a.x+dx*end,g.a.y+dy*end,-dy*k,dx*k,pass?g.color:0xff101a24);
     }
    }
   }
  }
  if(!g.info||g.clip.w<145||g.clip.h<65)return;
  float s=g.clip.h/240;
  if(s>g.clip.w/140)s=g.clip.w/140;
  if(s<1)s=1;
  float x=g.clip.x+5*s,y=g.clip.y+5*s;
  box(x,y,(g.target?58:32)*s,11*s,0xff111e27);
  box(x,y,1*s,11*s,g.color);
  x+=4*s;y+=3*s;
  // Five rows of three pixels. Last three glyphs are decimal, x and m.
  static const u32 glyphs[]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,000002,005250,000755,065556};
  auto glyph=[&](u32 id,u32 c){
   for(int j=0;j<15;j++)if(glyphs[id]&(1u<<(14-j)))box(x+(j%3)*s,y+(j/3)*s,s,s,c);
   x+=4*s;
  };
  auto number=[&](u32 n,u32 c){
   if(n>9999)n=9999;
   u32 d=1000;while(d>1&&d>n)d/=10;
   for(;d;d/=10)glyph((n/d)%10,c);
  };
  number(g.zoom10/10,0xffeef6ff);glyph(10,0xffeef6ff);glyph(g.zoom10%10,0xffeef6ff);glyph(11,0xffeef6ff);
  if(g.target){x=g.clip.x+30*s;glyph(13,g.color);x+=s;number(g.metres,g.color);glyph(12,g.color);}
 }
};
