#pragma once
template<u32 N> inline bool drawTextBatch(Com* d,Com* tex,const QuadBatch<N>& batch,DrawStatus* status){
 if(!batch.count)return true;if(!d||!tex||batch.count>N)return false;Com* state=nullptr;HRESULT hr=call(d,59,1u,&state);if(failed(hr)||!state){if(status)status->fail("text CreateStateBlock",failed(hr)?hr:-1);return false;}hr=call(state,4);if(failed(hr)){if(status)status->fail("text Capture",hr);release(state);return false;}
 bool ok=true;auto set=[&](HRESULT h){if(failed(h)){ok=false;if(status)status->fail("text SetState/DrawPrimitiveUP",h);}};
 set(call(d,92,(void*)nullptr));set(call(d,107,(void*)nullptr));set(call(d,89,0x144u));
 const u32 rs[][2]={{7,0},{14,0},{137,0},{22,1},{28,0},{15,0},{27,1},{19,5},{20,6},{174,0},{52,0},{194,0},{168,15},{152,0},{8,3},{16,1},{136,1},{29,0},{128,0},{171,1},{206,0}};
 for(auto& a:rs)set(call(d,57,a[0],a[1]));set(call(d,65,0u,tex));
 const u32 ts[][3]={{0,1,4},{0,2,2},{0,3,0},{0,4,4},{0,5,2},{0,6,0},{0,11,0},{0,24,0},{0,28,1},{1,1,1},{1,4,1}};for(auto& a:ts)set(call(d,67,a[0],a[1],a[2]));
 const u32 ss[][2]={{1,3},{2,3},{11,0},{6,2},{5,2},{7,0}};for(auto& a:ss)set(call(d,69,0u,a[0],a[1]));if(ok)set(call(d,83,4u,batch.count*2,(void*)batch.vertices,u32(sizeof(TextVertex))));
 hr=call(state,5);if(failed(hr)){ok=false;if(status){status->restoreFailed=true;status->fail("text StateBlock Apply",hr);}}release(state);return ok;
}
