#pragma once
// HTA1: validated text and image atlas. ASCII captured strings only; unknown
// game glyph encodings and formatting tokens are left to CFont, never guessed.
constexpr u32 atlasWidth=2048, glyphCount=95, glyphCell=64, atlasRows=3, atlasRecordCount=27, imageCellW=512,imageCellH=128,imagesPerRow=4;
struct TextStyle{u32 font,size,color,align,labelImage,valueImage,flags;int tracking;};
struct ExtraTextRecord{TextStyle style{};u32 rect[4]{},leading=120;View bounds(View v)const{return {v.x+v.w*rect[0]*.0001f,v.y+v.h*rect[1]*.0001f,v.w*rect[2]*.0001f,v.h*rect[3]*.0001f};}};
struct TextAtlas{u32 stride=192;u32 extraCount=0;ExtraTextRecord extras[110]{};u32 page=44,width=0,height=0,fonts=0,images=0;TextStyle styles[atlasRecordCount]{};u32 helper[4]{}; View helperRect(View v)const{return {v.x+v.w*helper[0]*.0001f,v.y+v.h*helper[1]*.0001f,v.w*helper[2]*.0001f,v.h*helper[3]*.0001f};}u16 advance[15][143]{};};
inline bool readTextAtlas(const u8* b,u32 n,u32 p,TextAtlas& out){
 if(!b||n<48+atlasRecordCount*32||p>=44||(rd(b)!=0x31415448&&rd(b)!=0x32415448)||rd(b+4)!=p||rd(b+8)!=atlasWidth||rd(b+24)!=atlasRecordCount)return false;
 const bool expanded=rd(b)==0x32415448;u32 glyphs=expanded?143:glyphCount,stride=expanded?320:192;
 u32 f=rd(b+16),im=rd(b+20),h=rd(b+12),bc=rd(b+28);if(bc&&!((p==2||p==38)&&bc==4)&&!((p==0||p==5)&&bc==2)&&!(p==38&&bc==110)&&!(p==3&&bc==12))return false;if(f>15||im>27||h>4096||n!=48+atlasRecordCount*32+bc*52+f*glyphs*4)return false;u32 expected=f*stride+((im+imagesPerRow-1)/imagesPerRow)*imageCellH;if(expected<64)expected=64;if(h!=expected)return false;
 // Caller must check the result before use. Parse directly to avoid a 9 KiB x86 stack frame.
 TextAtlas& t=out;t.stride=stride;t.page=44;t.width=atlasWidth;t.height=h;t.fonts=f;t.images=im;
 for(u32 i=0;i<atlasRecordCount;i++){const u8* a=b+48+i*32;TextStyle s{rd(a),rd(a+4),rd(a+8),rd(a+12),rd(a+16),rd(a+20),rd(a+24),int(rd(a+28))};if(s.font>f||s.size>20000||(s.size&&s.size<500)||s.align>2||s.labelImage>im||s.valueImage||s.flags>1||(s.flags&&i!=14)||s.tracking<-250||s.tracking>1000||((s.font||s.labelImage||s.valueImage)&&(!s.size||(s.color>>24)!=255)))return false;if((i<12||i>=15)&&!rowAction(p,i<12?i:i-15)&&(s.font||s.size||s.color||s.labelImage||s.valueImage||s.tracking))return false;t.styles[i]=s;}
 for(u32 i=0;i<4;i++){t.helper[i]=rd(b+32+i*4);if(t.helper[i]>10000)return false;}if(!t.helper[2]||!t.helper[3]||t.helper[0]+t.helper[2]>10000||t.helper[1]+t.helper[3]>10000)return false;
 const u8* a=b+48+atlasRecordCount*32;t.extraCount=bc;
 for(u32 i=0;i<bc;i++,a+=52){auto& q=t.extras[i];q.style={rd(a),rd(a+4),rd(a+8),rd(a+12),rd(a+16),rd(a+20),rd(a+24),int(rd(a+28))};auto& z=q.style;if(z.font>f||z.size<500||z.size>12000||(z.color>>24)!=255||z.align>2||z.labelImage>im||z.valueImage||z.flags>1||(p==2&&z.flags)||z.tracking)return false;for(u32 j=0;j<4;j++){q.rect[j]=rd(a+32+j*4);if(q.rect[j]>10000)return false;}if(p==2){if(q.rect[2]<500||q.rect[3]<500||q.rect[0]+q.rect[2]>10000||q.rect[1]+q.rect[3]>10000)return false;}else if(p==38&&i>=4){
 auto* g=q.rect;
 if(i%2){for(int j=0;j<4;j++)if(g[j]&&(g[j]<112||g[j]>144))return false;}
 else {
 u32 row=(i-4)/2,start=row<28?0:28,slot=g[0]?g[0]:row-start+1;
 if(slot>(start?25u:28u)||(g[1]&&(g[1]<98||g[1]>228))||(g[2]&&(g[2]<50||g[2]>250))||g[3])return false;
 for(u32 j=start;j<row;j++){u32 prev=t.extras[4+2*j].rect[0];if((prev?prev:j-start+1)==slot)return false;}
 }
 }else if(q.rect[0]||q.rect[1]||q.rect[2]||q.rect[3])return false;q.leading=rd(a+48);if(q.leading<80||q.leading>200)return false;if(p==3&&(z.font||z.size!=1000||z.color!=0xffffffff||z.align||z.flags||q.leading!=120))return false;if(p==2)for(u32 j=0;j<i;j++){auto* r=t.extras[j].rect;auto* x=q.rect;if(x[0]<r[0]+r[2]&&r[0]<x[0]+x[2]&&x[1]<r[1]+r[3]&&r[1]<x[1]+x[3])return false;}}
 for(u32 j=0;j<f;j++)for(u32 i=0;i<glyphs;i++){u32 m=rd(a);a+=4;if(!m||m>3840)return false;t.advance[j][i]=u16(m);}
 t.page=p;return true;
}
inline bool atlasSurface(const TextAtlas& a,const u8* bytes,u32 n,Surface& out){if(a.page>=44||!a.width||!a.height)return false;u32 meta[6]={0x314d4653,1|(a.page<<16),a.width,a.height,0,a.width*a.height*4};return decode(bytes,n,(const u8*)meta,sizeof(meta),a.page,out);}
struct TextVertex{float x,y,z,rhw;u32 color;float u,v;};
template<u32 MaxQuads> struct QuadBatch{
 static constexpr u32 Capacity=MaxQuads;
 TextVertex vertices[MaxQuads*6];u32 count=0;
 void reset(){count=0;}
 template<class Atlas> bool quad(const Atlas& a,View dst,View src,u32 color){if(count>=MaxQuads||!(dst.w>0&&dst.h>0&&src.w>0&&src.h>0))return false;float l=dst.x-.5f,t=dst.y-.5f,r=l+dst.w,b=t+dst.h;float u=src.x/a.width,v=src.y/a.height,ur=(src.x+src.w)/a.width,vb=(src.y+src.h)/a.height;TextVertex q[]={{l,t,0,1,color,u,v},{r,t,0,1,color,ur,v},{l,b,0,1,color,u,vb},{l,b,0,1,color,u,vb},{r,t,0,1,color,ur,v},{r,b,0,1,color,ur,vb}};copybytes(vertices+count*6,q,sizeof(q));count++;return true;}
 // Bound each glyph to its widget, preserving source UVs instead of squeezing it.
 template<class Atlas> bool clippedQuad(const Atlas& a,View dst,View src,View clip,u32 color){
  if(!(dst.w>0&&dst.h>0&&clip.w>0&&clip.h>0))return false;
  float l=dst.x>clip.x?dst.x:clip.x,t=dst.y>clip.y?dst.y:clip.y,r=dst.x+dst.w<clip.x+clip.w?dst.x+dst.w:clip.x+clip.w,b=dst.y+dst.h<clip.y+clip.h?dst.y+dst.h:clip.y+clip.h;
  if(!(r>l&&b>t))return true;View uv{src.x+(l-dst.x)*src.w/dst.w,src.y+(t-dst.y)*src.h/dst.h,(r-l)*src.w/dst.w,(b-t)*src.h/dst.h};return quad(a,{l,t,r-l,b-t},uv,color);
 }
 bool image(const TextAtlas& a,u32 id,View dst,u32 align){if(!id||id>a.images||!(dst.w>0&&dst.h>0))return false;u32 i=id-1;float w=dst.w,h=dst.h;if(w*imageCellH>h*imageCellW)w=h*imageCellW/imageCellH;else h=w*imageCellH/imageCellW;float x=dst.x+(align==2?dst.w-w:align==1?(dst.w-w)*.5f:0),y=dst.y+(dst.h-h)*.5f;return quad(a,{x,y,w,h},{float((i%imagesPerRow)*imageCellW),float(a.fonts*a.stride+(i/imagesPerRow)*imageCellH),float(imageCellW),float(imageCellH)},0xffffffff);}
 bool radioIcon(const TextAtlas& a,u32 station,View dst,u32 rgba){if(a.page!=3||a.extraCount!=12||station<1||station>12)return false;u32 id=a.extras[station-1].style.labelImage;if(!id||id>a.images)return false;u32 i=id-1;float side=dst.w<dst.h?dst.w:dst.h;u32 color=(rgba&0xff00ff00)|((rgba&255)<<16)|((rgba>>16)&255);return quad(a,{dst.x+(dst.w-side)*.5f,dst.y+(dst.h-side)*.5f,side,side},{float((i%4)*512+192),float(a.fonts*a.stride+(i/4)*128),128,128},color);}
 // Theme color takes precedence over recognized native color control codes. Unknown tokens fall back.
 static bool normalize(const char* s,char (&out)[400],u32& n,bool expanded=false){n=0;if(!s||s[0]=='*')return false;for(u32 i=0;i<399&&s[i];i++){u8 c=u8(s[i]);if(c=='~'){if(!s[i+1]||!s[i+2]||s[i+2]!='~')return false;char k=s[i+1];if(k>='A'&&k<='Z')k+=32;if(k=='n'){out[n++]='\n';i+=2;continue;}if(k=='r'||k=='g'||k=='b'||k=='w'||k=='y'||k=='p'||k=='l'||k=='s'||k=='h'){i+=2;continue;}return false;}if(c=='\n'){out[n++]='\n';continue;}if(c=='\r')continue;if(c<32||c==127||c>(expanded?174:126))return false;out[n++]=char(c);}return n>0;}
 bool text(const TextAtlas& a,const TextStyle& s,const char* str,View box,float screenW,bool wrap=false,u32 leading=120,bool top=false){
  if(leading<80||leading>200||!s.font||s.font>a.fonts||!(box.w>0&&box.h>0&&screenW>0))return false;char chars[400];u32 n=0;if(!normalize(str,chars,n,a.stride==320))return false;if(count+n>MaxQuads)return false;
  float em=screenW*s.size*.00001f,scale=em/40.f,tracking=screenW*s.tracking*.00001f; if(!(scale>0))return false;
  // Advance in nominal 40-pixel glyph space. Leave room for italic overhang.
  auto width=[&](u32 lo,u32 hi){float w=0;for(u32 j=lo;j<hi;j++)if(chars[j]!='\n'){float step=a.advance[s.font-1][u8(chars[j])-32]/64.f+tracking/scale;if(step<1)step=1;w+=step;}return w+16.f;};
  struct Line{u32 lo,hi;float w;};Line lines[64]{};u32 lc=0,pos=0;
  while(pos<n){if(lc>=64)return false;u32 start=pos,lastSpace=pos;while(pos<n&&chars[pos]!='\n'){if(chars[pos]==' ')lastSpace=pos;if(wrap&&pos>start&&width(start,pos+1)*scale>box.w){if(lastSpace>start)pos=lastSpace;break;}pos++;}lines[lc++]={start,pos,width(start,pos)};if(pos<n&&(chars[pos]=='\n'||chars[pos]==' '))pos++;else if(pos==start)pos++;}
  if(!lc)return false;float maxW=0;for(u32 i=0;i<lc;i++)if(lines[i].w>maxW)maxW=lines[i].w;float lineStep=40.f*leading*.01f;float f=box.w/maxW;if(scale>f)scale=f;f=box.h/(64.f+(lc-1)*lineStep);if(scale>f)scale=f;if(!(scale>0))return false;float y=box.y+(top?0:(box.h-(64.f+(lc-1)*lineStep)*scale)*.5f);
  for(u32 i=0;i<lc;i++){auto l=lines[i];float w=l.w*scale;float pen=box.x+(s.align==2?box.w-w:s.align==1?(box.w-w)*.5f:0)+8*scale;for(u32 j=l.lo;j<l.hi;j++){u32 ch=u8(chars[j])-32;if(chars[j]!=' '){View d{pen-8*scale,y,64*scale,64*scale};View src{float((ch%32)*64),float((s.font-1)*a.stride+(ch/32)*64),64,64};clippedQuad(a,d,src,box,s.color);}float step=a.advance[s.font-1][ch]/64.f+tracking/(em/40.f);if(step<1)step=1;pen+=step*scale;}y+=lineStep*scale;}return true;
 }
};

using TextBatch=QuadBatch<8192>;
