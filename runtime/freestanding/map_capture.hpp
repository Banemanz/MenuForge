#pragma once
// Native PrintMap owns game data/interaction. Redirect its existing rendering to
// a temporary full-size target. Ownership may be deferred to the caller until
// the end of the same DrawBackground invocation, never across frames or resets.
struct MapResult {bool invoked=false,drawn=false,restoreFailed=false;HRESULT hr=0;};
template<class Native> MapResult captureMap(Com* d,VP vp,View dest,Native native,Com** deferred=nullptr,u32 clearColor=0xff141820u,u32 width=0,u32 height=0){
 MapResult r{};if(!width)width=vp.Width;if(!height)height=vp.Height;if(width>4096||height>4096)return r;VP captureVP{0,0,width,height,0,1};if(!d||vp.X||vp.Y||!vp.Width||!vp.Height||vp.Width>4096||vp.Height>4096)return r;
 Com *old=nullptr,*depth=nullptr,*texture=nullptr,*target=nullptr;bool changed=false;
 auto restore=[&](){if(changed){HRESULT a=call(d,37,0u,old),b=call(d,39,depth),c=call(d,47,&vp);if(failed(a)||failed(b)||failed(c)){r.restoreFailed=true;r.hr=failed(a)?a:failed(b)?b:c;}}};
 auto clean=[&](){release(target);release(texture);release(depth);release(old);};
 auto check=[&](HRESULT h){if(failed(h)){r.hr=h;return false;}return true;};
 if(!check(call(d,38,0u,&old))||!old){clean();return r;}
 for(u32 i=1;i<4;i++){Com* extra=nullptr;HRESULT h=call(d,38,i,&extra);if(extra){release(extra);clean();return r;}if(!failed(h)){clean();return r;}}
 HRESULT depthHR=call(d,40,&depth);if(failed(depthHR)&&u32(depthHR)!=0x88760866u){r.hr=depthHR;clean();return r;}
 if(!check(call(d,23,width,height,1u,1u,21u,0u,&texture,(void*)nullptr))||!texture||!check(call(texture,18,0u,&target))||!target){clean();return r;}
 // Detach depth before swapping render targets (multisample/size compatibility).
 if(!check(call(d,39,(Com*)nullptr))){clean();return r;}changed=true;
 if(!check(call(d,37,0u,target))||!check(call(d,47,&captureVP))||!check(call(d,43,0u,(void*)nullptr,1u,clearColor,1.0f,0u))){restore();clean();return r;}
 native();r.invoked=true;restore();
 if(!r.restoreFailed&&deferred){*deferred=texture;texture=nullptr;r.drawn=true;}else if(!r.restoreFailed){Surface s{};s.w=vp.Width;s.h=vp.Height;DrawStatus st{};r.drawn=draw(d,texture,dest,s,-1,-1,-1,&st);r.hr=st.hr;r.restoreFailed=st.restoreFailed;}
 clean();return r;
}
