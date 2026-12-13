#include "core.hpp"
#include "live.hpp"
#include "map_overview.hpp"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <initializer_list>
static void put(u8* b,u32 off,u32 v){for(unsigned i=0;i<4;i++)b[off+i]=u8(v>>(i*8));}
int main(){
 u8 b[144]{};put(b,0,0x31545348);put(b,4,41);put(b,8,0xffffffff);put(b,20,100);put(b,24,0xffffff);put(b,56,100);put(b,80,1);put(b,84,3);put(b,88,0x4deeff);put(b,96,0xffb44d);put(b,112,0xd9e7ef);put(b,116,2);put(b,120,0xfffffffe);put(b,124,0xfffffdff);put(b,128,200);put(b,132,50);put(b,136,50);
 LiveStyle s;assert(readStyle(b,144,41,s)&&s.overviewZoom==200&&s.overviewPanX==50);assert(readStyle(b,96,41,s)&&s.overviewZoom==100);assert(!readStyle(b,143,41,s));
 put(b,128,401);assert(!readStyle(b,144,41,s));put(b,128,100);assert(!readStyle(b,144,41,s));put(b,128,400);put(b,132,101);assert(!readStyle(b,144,41,s));put(b,132,0);put(b,140,1);assert(!readStyle(b,144,41,s));put(b,140,0);assert(readStyle(b,144,41,s));
 Surface tile{};tile.page=41;tile.w=1280;tile.h=720;tile.count=1;tile.regions[0]={2,500,100,1200,400};
 unsigned cases=0;
 for(u32 z:{100u,125u,200u,300u,400u})for(u32 x:{0u,25u,50u,75u,100u})for(u32 y:{0u,25u,50u,75u,100u})for(bool c:{false,true})for(int wx=-2950;wx<=2950;wx+=100)for(int wy=-2950;wy<=2950;wy+=100){
  double zoom=z/100.,u=(wx/5980.+.5)*zoom-(zoom-1)*x/100.,v=(.5-wy/5980.)*zoom-(zoom-1)*y/100.;
  auto p=mapOverviewDot(tile,{0,0,1280,720},float(wx),float(wy),3,0xffaabb,0,c,z,x,y);
  if(std::abs(u)<1e-6||std::abs(u-1)<1e-6||std::abs(v)<1e-6||std::abs(v-1)<1e-6)continue;
  assert(p.valid==(u>=0&&u<=1&&v>=0&&v<=1));
  if(p.valid){double left=c?724:521,top=124,side=252;double px=left+u*side,py=top+v*side;px=std::max(left+p.radius,std::min(left+side-p.radius,px));py=std::max(top+p.radius,std::min(top+side-p.radius,py));assert(std::abs(p.x-px)<.001&&std::abs(p.y-py)<.001);}
  ++cases;
 }
 std::printf("PASS: %u crop projection/clipping cases, malformed record and legacy checks\n",cases);
}
