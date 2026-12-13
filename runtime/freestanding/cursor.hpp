#pragma once
struct CursorSpec{u32 w=0,h=0,size=0,hotX=0,hotY=0;};
inline bool readCursor(const u8* b,u32 n,CursorSpec& out){if(!b||n!=24||rd(b)!=0x31524348)return false;CursorSpec s{rd(b+4),rd(b+8),rd(b+12),rd(b+16),rd(b+20)};if(!s.w||!s.h||s.w>128||s.h>128||s.size<50||s.size>1000||s.hotX>10000||s.hotY>10000)return false;out=s;return true;}
inline View cursorRect(CursorSpec s,View v,float x,float y){float w=v.w*s.size*.0001f,h=w*s.h/s.w;return {x-w*s.hotX*.0001f,y-h*s.hotY*.0001f,w,h};}

// Stock cursor has two draws: enlarged translucent shadow then opaque foreground.
// Only omit a shadow when a confirmed foreground from the same sprite was captured.
struct CursorPass{bool shadow=false;const void* sprite=nullptr;};
inline bool replayCursorPass(const CursorPass* calls,u32 count,u32 i,bool customPage,bool keepShadow){
 if(i>=count)return false;if(!customPage||keepShadow||!calls[i].shadow)return true;
 for(u32 j=0;j<count;j++)if(!calls[j].shadow&&calls[j].sprite==calls[i].sprite)return false;
 return true;
}
