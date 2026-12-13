#pragma once
struct PanelTransform{View src,dst;float x(float a)const{return dst.x+(a-src.x)*dst.w/src.w;}float y(float a)const{return dst.y+(a-src.y)*dst.h/src.h;}float sx(float a)const{return a*dst.w/src.w;}float sy(float a)const{return a*dst.h/src.h;}};
inline PanelTransform panelTransform(u32 p,View v,const WidgetBox& box){View src=p==0?View{v.x+v.w*.44f,v.y+v.h*.035f,v.w*.53f,v.h*.90f}:View{v.x+v.w*.10f,v.y+v.h*.18f,v.w*.80f,v.h*.66f};View dst=box.placed()?box.rect(v):src;return {src,dst};}
struct PanelBar{float x,y,progress;u32 width,height,added,percentage,border,color,addedColor;};
struct PanelPoly{float xy[8];u32 color;};
struct PanelFrame{RowText texts[128]{};u8 roles[128]{};PanelBar bars[64]{};PanelPoly polys[8]{};u32 textCount=0,barCount=0,polyCount=0;bool invoked=false,bad=false;
 void reset(){textCount=barCount=polyCount=0;invoked=bad=false;}
 bool complete(u32 p)const{return invoked&&!bad&&(p==2||textCount>0);}
};
