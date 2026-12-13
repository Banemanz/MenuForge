#pragma once
// Native row identity and fresh frame capture. Never persist game save names or values.
inline bool rowPage(u32 p){switch(p){case 0:case 2:case 3:case 4:case 7:case 8:case 9:case 10:case 11:case 12:case 13:case 14:case 16:case 17:case 18:case 20:case 21:case 26:case 27:case 31:case 33:case 36:case 39:case 40:return true;default:return false;}}
inline u32 rowAction(u32 p,u32 s){return p<44&&s<12?kNativeTable[p*226+10+s*18]:0;}
inline bool sliderAction(u32 a){return a==27||a==28||a==29||a==61||a==62;}
inline bool rowReady(const Surface& s,u32 p){if(!rowPage(p)||s.page!=p||s.count>12)return false;u32 seen=0;for(u32 i=0;i<s.count;i++){auto& a=s.regions[i];if(a.slot>=12||(seen&(1u<<a.slot))||a.r<=a.l||a.b<=a.t)return false;seen|=1u<<a.slot;for(u32 j=0;j<i;j++){auto& b=s.regions[j];if(a.l<b.r&&b.l<a.r&&a.t<b.b&&b.t<a.b)return false;}}return seen==kNativeHitSlots[p];}
constexpr u32 fontBytes=61;
struct RowText{bool valid;float x,y;u8 font[fontBytes];char text[400];};
struct RowFrame{
 u32 page=44,labels=0;int row=-1;bool collecting=false,bad=false;RowText title{},info{},helper{},name[12]{},value[12]{};u8 bars[12]{},segments[12]{};
 void begin(u32 p){page=p;row=-1;labels=0;bad=false;collecting=true;title.valid=info.valid=helper.valid=false;for(int i=0;i<12;i++){name[i].valid=value[i].valid=false;bars[i]=segments[i]=0;}}
 void next(){if(collecting&&++row>=12)bad=true;}
 bool validRow()const{return collecting&&row>=0&&row<12&&!bad;}
 bool complete(u32 p,u32 required=~0u)const{if(p>=44)return false;if(required==~0u)required=kNativeHitSlots[p];if(collecting||bad||page!=p||!rowPage(p)||row!=11||(labels&required)!=required)return false;if(p==8||p==11||p==12||p==17||p==20||p==21||p==31){if(!info.valid&&!name[0].valid)return false;}if(!required&&!info.valid&&!title.valid&&!name[0].valid)return false;for(u32 i=0;i<12;i++)if(sliderAction(rowAction(p,i))&&segments[i]!=16)return false;return true;}
 void segment(u32 c){if(!validRow())return;if(c==0xfff1cbac||c==0xff6b5a4a){if(segments[row]>=16){bad=true;return;}segments[row]++;if(c==0xfff1cbac)bars[row]++;}}
};
inline int sliderClick(const Surface& s,View v,int slot,int x){for(u32 i=0;i<s.count;i++)if(int(s.regions[i].slot)==slot){auto& q=s.regions[i];float mid=v.x+(q.l+q.r)*.5f*v.w/s.w;return x<mid?-1:1;}return 0;}
