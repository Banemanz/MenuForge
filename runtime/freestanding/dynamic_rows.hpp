#pragma once
// Native action identity is read from the current table, never supplied by themes.
// Options can be extended/reordered by MenuExtender. Match original entries by
// semantic bytes (not their mutable X/Y), and preserve the actual native slot.
struct RowPlan {
 u32 count=0, mask=0, stockMask=0;
 Region dest[12]{}, src[12]{};
 u8 styleSlot[12]{};
};
inline bool overlaps(const Region& a,const Region& b){return a.l<b.r&&b.l<a.r&&a.t<b.b&&b.t<a.b;}
inline const Region* regionFor(const Surface& s,u32 slot){for(u32 j=0;j<s.count;j++)if(s.regions[j].slot==slot)return &s.regions[j];return nullptr;}
inline bool sameSemanticPage(const u8* a,const u8* b){if(!a||!b||!equalbytes(a,b,10))return false;for(u32 i=0;i<12;i++)if(!equalbytes(a+10+18*i,b+10+18*i,12))return false;return true;}
inline bool optionsShape(const u8* page){
 if(!page||!equalbytes(page,kNativeTable+33*226,8))return false;
 const u8* stock=kNativeTable+33*226;u32 used=0,extra=0;
 for(u32 i=0;i<12;i++){const u8* e=page+10+i*18;if(!e[0])continue;int match=-1;for(u32 j=0;j<5;j++)if(equalbytes(e,stock+10+18*j,12)){match=int(j);break;}
  if(match>=0){if(used&(1u<<match))return false;used|=1u<<match;}
  else { // Explicit navigation extension only; unknown action implementations remain native.
   if(e[0]!=5||!e[1]||e[8]!=0||++extra>3)return false;
  }
 }
 return used==31;
}
inline bool buildOptionsPlan(const Surface& s,const u8* page,const Region& extension,RowPlan& out){
 if(s.page!=33||s.count!=5||!optionsShape(page))return false;RowPlan p{};const u8* stock=kNativeTable+33*226;const Region* templ=regionFor(s,4);if(!templ)return false;u32 extras=0;
 for(u32 i=0;i<12;i++){const u8* e=page+10+18*i;if(!e[0])continue;int match=-1;for(u32 j=0;j<5;j++)if(equalbytes(e,stock+10+18*j,12)){match=int(j);break;}if(match<0)extras++;}
 if(extras&&(extension.l<0||extension.t<0||extension.r>int(s.w)||extension.b>int(s.h)||extension.r<=extension.l||extension.b-extension.t<int(extras)*8))return false;
 u32 next=0;
 for(u32 i=0;i<12;i++){const u8* e=page+10+18*i;if(!e[0])continue;int match=-1;for(u32 j=0;j<5;j++)if(equalbytes(e,stock+10+18*j,12)){match=int(j);break;}
  const Region* r=match>=0?regionFor(s,u32(match)):templ;if(!r)return false;Region d=*r;d.slot=i;
  if(match<0){d=extension;d.slot=i;int h=(extension.b-extension.t)/int(extras);d.t+=int(next)*h;d.b=d.t+h-(extras>1?2:0);next++;}
  for(u32 j=0;j<p.count;j++)if(overlaps(d,p.dest[j]))return false;
  p.dest[p.count]=d;p.src[p.count]=*r;p.styleSlot[p.count]=u8(match>=0?match:4);p.count++;p.mask|=1u<<i;if(match>=0)p.stockMask|=1u<<i;
 }
 out=p;return true;
}
// Page 7's native draw loop sets missing mission packs' action to 20 and emits
// no text. Only the exact stock identities plus this observed mutation allowed.
inline bool missionShape(const u8* page){if(!page)return false;auto* stock=kNativeTable+7*226;if(!equalbytes(page,stock,10))return false;for(u32 i=0;i<12;i++){auto* a=page+10+i*18;auto* b=stock+10+i*18;if(!equalbytes(a+1,b+1,11)||!(a[0]==b[0]||(i>=2&&b[0]==11&&a[0]==20)))return false;}return true;}
inline u32 missionMask(const u8* page){u32 mask=0;for(u32 i=0;i<12;i++){u8 a=page[10+18*i];if(a>1&&a!=20)mask|=1u<<i;}return mask;}
inline bool buildMissionPlan(const Surface& s,const u8* page,RowPlan& out){if(s.page!=7||!missionShape(page))return false;RowPlan p{};p.mask=missionMask(page);for(u32 i=0;i<s.count;i++){auto r=s.regions[i];if(p.mask&(1u<<r.slot)){p.dest[p.count]=p.src[p.count]=r;p.styleSlot[p.count++]=u8(r.slot);}}out=p;return true;}
inline bool samePlan(const RowPlan& a,const RowPlan& b){if(a.count!=b.count||a.mask!=b.mask||a.stockMask!=b.stockMask)return false;for(u32 i=0;i<a.count;i++)if(!equalbytes(&a.dest[i],&b.dest[i],sizeof(Region))||!equalbytes(&a.src[i],&b.src[i],sizeof(Region))||a.styleSlot[i]!=b.styleSlot[i])return false;return true;}
// Copy only validated page art into private pixels. Source and destination may
// differ in size; use bounded nearest-neighbour resampling once per layout.
inline bool composePlan(const Surface& atlas,const Surface& bg,const RowPlan& p,u8* pixels,Surface& out){
 if(!pixels||!atlas.pixels||!bg.pixels||atlas.page!=bg.page||atlas.w!=bg.w||atlas.h!=bg.h||!atlas.w||!atlas.h||p.count>12)return false;
 auto valid=[&](const Region& r){return r.l>=0&&r.t>=0&&r.r<=int(atlas.w)&&r.b<=int(atlas.h)&&r.r>r.l&&r.b>r.t;};u32 mask=0;
 for(u32 i=0;i<p.count;i++){const auto& a=p.src[i];const auto& b=p.dest[i];if(!valid(a)||!valid(b)||b.slot>=12||(mask&(1u<<b.slot)))return false;mask|=1u<<b.slot;for(u32 j=0;j<i;j++)if(overlaps(b,p.dest[j]))return false;}
 if(mask!=p.mask)return false;copybytes(pixels,bg.pixels,bg.w*bg.h*4);
 for(u32 i=0;i<p.count;i++){const auto& a=p.src[i];const auto& b=p.dest[i];u32 sw=a.r-a.l,sh=a.b-a.t,dw=b.r-b.l,dh=b.b-b.t;for(u32 y=0;y<dh;y++){auto* dst=pixels+((b.t+y)*bg.w+b.l)*4;const auto* src=atlas.pixels+((a.t+y*sh/dh)*atlas.w+a.l)*4;if(sw==dw)copybytes(dst,src,dw*4);else for(u32 x=0;x<dw;x++)copybytes(dst+x*4,src+(x*sw/dw)*4,4);}}
 out=atlas;out.pixels=pixels;out.count=p.count;for(u32 i=0;i<p.count;i++)out.regions[i]=p.dest[i];return true;
}
// Verify three independent absolute menu table operands in the installed
// Hoodlum code. A mod may relocate the table; the address is never assumed
// to be the old .data VA after relocation.
inline u32 resolveTableOperands(const u8* draw,const u8* input,const u8* second){
 const u8 a[]={0x8a,0x88},b[]={0x38,0x9c,0x4a},c[]={0x8a,0x81};
 if(!draw||!input||!second||!equalbytes(draw,a,2)||!equalbytes(input,b,3)||!equalbytes(second,c,2))return 0;
 u32 d=rd(draw+2),i=rd(input+3),s=rd(second+2);return d>=0x1000&&d==i&&d==s?d-10:0;
}
