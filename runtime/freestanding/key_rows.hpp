#pragma once
// Hoodlum labels use StretchY(69+ordinal*step) at 57FA83/9F.
// DrawControllerBound receives 69 at 57FAF5 and truncates y to integer.
inline int keyRowIndex(u32 mode,bool joy,float y,View v){if(mode>1||!(v.h>0))return -1;float step=(mode?13.f:joy?11.f:15.f)*v.h/448.f;float first=v.y+69.f*v.h/448.f;float n=(y-first)/step;if(n<-.25f)return -1;int i=int(n+.5f);float err=y-(first+i*step);if(err<0)err=-err;if(err>step*.24f+1.f||i<0||i>=int(mode?25:joy?28:22))return -1;return i+(mode?28:0);}
inline float keyRowStep(u32 mode,bool joy,View v){return (mode?13.f:joy?11.f:15.f)*v.h/448.f;}
inline View keyTextBox(u32 mode,bool joy,View v,float x,float y,bool value){float step=keyRowStep(mode,joy,v);int row=keyRowIndex(mode,joy,y,v);if(row<0)return {};float top=v.y+(69.f+(row-(mode?28:0))*(mode?13.f:joy?11.f:15.f))*v.h/448.f;float w=value?v.w*72.f/640.f:v.x+v.w*263.f/640.f-x;float right=v.x+v.w*620.f/640.f;if(x+w>right)w=right-x;return {x,top,w,step*.92f};}

// Store destination -> native ordinal. Compact out joystick-only rows on keyboard.
struct KeyOrder {
 u32 n=0,step=0,source[28]{};
 float edgeY[29]{};bool custom=false;
 template<class Atlas> void build(const Atlas& a,u32 mode,bool joy){
  n=0;
  if(mode>1||a.page!=38||a.extraCount!=110)return;
  step=mode?13:joy?11:15;
  u32 count=mode?25:joy?28:22;
  u32 bySlot[28]{};
  for(u32 i=0;i<count;i++){
   u32 slot=a.extras[4+2*(i+(mode?28:0))].rect[0];
   if(slot>28)return;
   bySlot[slot?slot-1:i]=i+1;
  }
  bool moved=false;
  for(auto v:bySlot)if(v){source[n]=v-1;if(source[n]!=n)moved=true;n++;}
  if(n!=count){n=0;return;}
  // Normalize row weights inside the original 69..last control strip.
  // This preserves the heading and footer even with the shorter keyboard list.
  edgeY[0]=0;custom=false;
  for(u32 j=0;j<n;j++){
   u32 h=a.extras[4+2*(source[j]+(mode?28:0))].rect[2];
   if(!h)h=100;
   if(h<50||h>250){n=0;return;}
   if(h!=100)custom=true;
   edgeY[j+1]=edgeY[j]+h;
  }
  if(!moved&&!custom){n=0;return;}
  float total=edgeY[n];
  for(u32 j=0;j<=n;j++)edgeY[j]=edgeY[j]*(n*step)/total;
 }
 int nativeY(int y,View v)const{
  if(!n||v.h<=0)return y;
  float line=(y-v.y)*448.f/v.h-69.f;
  if(line<0||line>=n*step)return y;
  u32 i=0;
  while(i+1<n&&line>=edgeY[i+1])i++;
  if(!custom&&source[i]==i)return y;
  return int(v.y+(69.f+(source[i]+.5f)*step)*v.h/448.f);
 }
 template<class Band> u32 slices(Band* out)const{
  if(!n)return 0;
  u32 k=0;
  auto edge=[&](u32 i){return (69.f+i*step)/448.f;};
  out[k++]={0,edge(0),0,edge(0)};
  for(u32 i=0;i<n;){
   u32 j=i+1;
   while(!custom&&j<n&&source[j]==source[j-1]+1)j++;
   out[k++]={(69.f+edgeY[i])/448.f,(69.f+edgeY[j])/448.f,edge(source[i]),edge(source[i]+j-i)};
   i=j;
  }
  out[k++]={edge(n),1,edge(n),1};
  return k;
 }
};
inline View shiftKeyBox(View b,View v,const u32* geom,bool binding){
 int col=binding?int(((b.x-v.x)*640.f/v.w-260.f)/75.f+.5f):1;
 if(col<0||col>=4||!geom[col])return b;
 float delta=(int(geom[col])-128)*v.w/640.f;
 b.x+=delta;
 if(!binding)b.w-=delta;
 return b;
}
