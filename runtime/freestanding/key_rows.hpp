#pragma once
// Hoodlum labels use StretchY(69+ordinal*step) at 57FA83/9F.
// DrawControllerBound receives 69 at 57FAF5 and truncates y to integer.
inline int keyRowIndex(u32 mode,bool joy,float y,View v){if(mode>1||!(v.h>0))return -1;float step=(mode?13.f:joy?11.f:15.f)*v.h/448.f;float first=v.y+69.f*v.h/448.f;float n=(y-first)/step;if(n<-.25f)return -1;int i=int(n+.5f);float err=y-(first+i*step);if(err<0)err=-err;if(err>step*.24f+1.f||i<0||i>=int(mode?25:joy?28:22))return -1;return i+(mode?28:0);}
inline float keyRowStep(u32 mode,bool joy,View v){return (mode?13.f:joy?11.f:15.f)*v.h/448.f;}
inline View keyTextBox(u32 mode,bool joy,View v,float x,float y,bool value){float step=keyRowStep(mode,joy,v);int row=keyRowIndex(mode,joy,y,v);if(row<0)return {};float top=v.y+(69.f+(row-(mode?28:0))*(mode?13.f:joy?11.f:15.f))*v.h/448.f;float w=value?v.w*72.f/640.f:v.x+v.w*263.f/640.f-x;float right=v.x+v.w*620.f/640.f;if(x+w>right)w=right-x;return {x,top,w,step*.92f};}
