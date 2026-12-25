#pragma once
// Screen space, one triangle batch. No texture, font call or dynamic allocation.
inline float guideLength(float x,float y){
 float n=x*x+y*y;
 if(n<.0001f)return 0;
 float a=x<0?-x:x,b=y<0?-y:y,r=a>b?a:b;
 for(int i=0;i<4;i++)r=.5f*(r+n/r);
 return r;
}
// Only consume a complete, bounded sequence of vehicle nodes. No native
// pointers survive the search. Coordinates use signed eighths of a metre.
template<class Lookup>
bool decodeRoad(RoadPath& path,const u32* ids,int n,Lookup lookup){
 path.count=0;path.metres=0;
 if(!ids||n<2||n>=int(RoadPath::Max))return false;
 for(int i=0;i<n;i++){
  u32 id=ids[i],area=id&65535,index=id>>16;
  if(area>=64||index==65535)return false;
  const u8* p=lookup(area,index);
  if(!p||rd(p+18)!=id)return false;
  RoadPoint q={short(rd16(p+8))*.125f,short(rd16(p+10))*.125f};
  if(q.x<-3000||q.x>3000||q.y<-3000||q.y>3000)return false;
  if(i){
   auto prev=path.points[i-1];
   path.metres+=guideLength(q.x-prev.x,q.y-prev.y);
  }
  path.points[i]=q;
 }
 if(path.metres<1)return false;
 path.count=u32(n);return true;
}
inline u32 routeInk(u32 rgb,u32 opacity){return (rgb&0xffffff)|(((opacity*255+50)/100)<<24);}
struct GuideMesh {
 static constexpr u32 Capacity=6*(RoadPath::Max*4+320);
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
 // Readouts reuse the solid-colour route pipeline and its scratch memory.
 void readout(View r,View clip,u32 value,bool clock,u32 color){
  static const u32 glyphs[]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,002020,051245};
  u32 ids[5],n=0;
  if(clock){
   if(value>=1440)return;
   ids[n++]=value/600;ids[n++]=value/60%10;ids[n++]=10;ids[n++]=value%60/10;ids[n++]=value%10;
  }else{
   if(value>100)return;
   if(value==100)ids[n++]=1;
   if(value>=10)ids[n++]=value/10%10;
   ids[n++]=value%10;ids[n++]=11;
  }
  float s=r.h/7;if(s>r.w/(4*n+1))s=r.w/(4*n+1);
  if(s<.5f)return;
  float x=r.x+(r.w-(4*n-1)*s)*.5f,y=r.y+(r.h-5*s)*.5f;
  for(u32 i=0;i<n;i++)for(u32 j=0;j<15;j++)if(glyphs[ids[i]]&(1u<<(14-j))){
   float l=x+(4*i+j%3)*s,t=y+(j/3)*s;
   if(l>=clip.x&&t>=clip.y&&l+s<=clip.x+clip.w&&t+s<=clip.y+clip.h)box(l,t,s,s,color);
  }
 }
 void build(const Guide& g){
  count=0;
  if(g.opacity&&g.road&&g.road->count>=2&&g.road->count<=RoadPath::Max){
   auto project=[&](RoadPoint p){return MapDot{g.world.x+(.5f+p.x/5980)*g.world.w,g.world.y+(.5f-p.y/5980)*g.world.h,1,0,true};};
   // Draw the full casing first, so bends do not acquire black seams.
   for(int pass=g.edge?0:1;pass<2;pass++){
    float h=g.width*.5f+(pass?0:g.edge);
    u32 color=routeInk(pass?g.color:g.outline,g.opacity);
    View bounds={g.clip.x+h,g.clip.y+h,g.clip.w-2*h,g.clip.h-2*h};
    if(bounds.w<=0||bounds.h<=0)break;
    bool trimmed=g.routeNext&&g.routeNext<g.road->count;
    MapDot a=project(trimmed?g.routeHead:g.road->points[0]);
    for(u32 i=trimmed?g.routeNext:1;i<g.road->count;i++){
     MapDot b=project(g.road->points[i]);
     auto seg=clipGuide(a,b,bounds,color);a=b;
     if(!seg.a.valid)continue;
     float x=seg.a.x,y=seg.a.y,dx=seg.b.x-x,dy=seg.b.y-y,len=guideLength(dx,dy);
     if(len<.01f)continue;
     float t=g.dashed&&len>5?.72f:1;
     strip(x,y,x+dx*t,y+dy*t,-dy*h/len,dx*h/len,color);
     if(!g.dashed)box(x-h,y-h,2*h,2*h,color);
    }
   }
  }else if(g.opacity&&g.a.valid&&g.b.valid){
   float dx=g.b.x-g.a.x,dy=g.b.y-g.a.y,len=guideLength(dx,dy);
   if(len>=1){
    float half=g.width*.5f;
    u32 n=g.dashed?1+u32(len/(g.width*3+9)):1;
    if(n>128)n=128;
    for(u32 i=0;i<n;i++){
     float t=float(i)/n,end=(i+((i+1==n)?1.f:.62f))/n;
     for(int pass=g.edge?0:1;pass<2;pass++){
      float k=(half+(pass?0:g.edge))/len;
      strip(g.a.x+dx*t,g.a.y+dy*t,g.a.x+dx*end,g.a.y+dy*end,-dy*k,dx*k,routeInk(pass?g.color:g.outline,g.opacity));
     }
    }
   }
  }
  if(!g.info||g.clip.w<145||g.clip.h<65)return;
  float s=g.clip.h/240;
  if(s>g.clip.w/140)s=g.clip.w/140;
  if(s<1)s=1;
  float x=g.clip.x+5*s,y=g.clip.y+5*s;
  box(x,y,(g.target?62:32)*s,11*s,0xff111e27);
  box(x,y,1*s,11*s,g.color);
  x+=4*s;y+=3*s;
  // Five rows of three pixels. Additional glyphs cover decimal, x, m, D, R and k.
  static const u32 glyphs[]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,000002,005250,000755,065556,075765,055655};
  auto glyph=[&](u32 id,u32 c){
   for(int j=0;j<15;j++)if(glyphs[id]&(1u<<(14-j)))box(x+(j%3)*s,y+(j/3)*s,s,s,c);
   x+=4*s;
  };
  auto number=[&](u32 n,u32 c){
   if(n>99999)n=99999;
   u32 d=10000;while(d>1&&d>n)d/=10;
   for(;d;d/=10)glyph((n/d)%10,c);
  };
  number(g.zoom10/10,0xffeef6ff);glyph(10,0xffeef6ff);glyph(g.zoom10%10,0xffeef6ff);glyph(11,0xffeef6ff);
  if(g.target){x=g.clip.x+30*s;glyph(g.road?14:13,g.color);x+=s;if(g.road&&g.metres>=1000){
    u32 tenth=(g.metres+50)/100;
    number(tenth/10,g.color);glyph(10,g.color);glyph(tenth%10,g.color);glyph(15,g.color);
   }else number(g.metres,g.color);
   glyph(12,g.color);}
  if(g.metresPerPixel>0){
   u32 metres=1;
   while(metres<10000&&metres/g.metresPerPixel<23*s)metres*=10;
   if(metres/g.metresPerPixel>78*s)metres/=2;
   float w=metres/g.metresPerPixel;
   if(w>=12*s&&w<=g.clip.w-12*s){
    x=g.clip.x+5*s;y=g.clip.y+g.clip.h-17*s;
    box(x,y,w+5*s,13*s,0xff111e27);
    box(x+2*s,y+9*s,w,s,0xffeef6ff);
    box(x+2*s,y+7*s,s,3*s,g.color);box(x+s+w,y+7*s,s,3*s,g.color);
    x+=2*s;y+=s;number(metres,0xffeef6ff);glyph(12,g.color);
   }
  }
 }
};
