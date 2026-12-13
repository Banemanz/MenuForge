#pragma once
// Windows SDK backend; host owns the device, BeginScene/EndScene and reset notification.
#include "txd_surface.hpp"
#include <d3d9.h>
#include <cstring>
namespace safs {
class D3D9Surface {
    IDirect3DTexture9* texture_=nullptr;
    IDirect3DDevice9* owner_=nullptr;
    unsigned w_=0,h_=0;
public:
    D3D9Surface()=default;D3D9Surface(const D3D9Surface&)=delete;D3D9Surface& operator=(const D3D9Surface&)=delete;
    ~D3D9Surface(){release();}
    void release(){if(texture_)texture_->Release();texture_=nullptr;owner_=nullptr;w_=h_=0;}
    // Call before Reset/ResetEx. Reupload from CPU Surface after reset/device replacement.
    bool upload(IDirect3DDevice9* d,const Surface& s){
        if(!d||!s.width||!s.height||s.bgra.size()!=uint64_t(s.width)*s.height*4)return false;
        IDirect3DTexture9 *gpu=nullptr,*staging=nullptr;
        if(FAILED(d->CreateTexture(s.width,s.height,1,0,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&gpu,nullptr)))return false;
        if(FAILED(d->CreateTexture(s.width,s.height,1,0,D3DFMT_A8R8G8B8,D3DPOOL_SYSTEMMEM,&staging,nullptr))){gpu->Release();return false;}
        D3DLOCKED_RECT lr{};HRESULT hr=staging->LockRect(0,&lr,nullptr,0);
        if(SUCCEEDED(hr)){if(lr.Pitch<int(s.width*4)||!lr.pBits){staging->UnlockRect(0);hr=E_FAIL;}else{for(unsigned y=0;y<s.height;++y)std::memcpy(static_cast<uint8_t*>(lr.pBits)+size_t(y)*lr.Pitch,s.bgra.data()+size_t(y)*s.width*4,s.width*4);hr=staging->UnlockRect(0);}}
        if(SUCCEEDED(hr))hr=d->UpdateTexture(staging,gpu);staging->Release();if(FAILED(hr)){gpu->Release();return false;}
        release();texture_=gpu;owner_=d;w_=s.width;h_=s.height;return true;
    }
    // Decode the page dictionary before uploading, with no writes to game TXDs.
    bool upload_page(IDirect3DDevice9* d,const std::filesystem::path& dir,unsigned page,Surface& layout){
        Surface candidate;if(!load_txd_page(dir,page,candidate)||!upload(d,candidate))return false;
        layout=std::move(candidate);return true;
    }
    // Within the native scene, after the native menu/font flush at a verified host hook.
    // No Present, Reset, window mutations or second swapchain.
    bool draw(IDirect3DDevice9* d,View v,const Surface* layout=nullptr,int selected=-1,int mx=-1,int my=-1){
        if(!texture_||d!=owner_||!(v.w>0&&v.h>0))return false;
        IDirect3DStateBlock9* state=nullptr;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&state)))return false;
        if(FAILED(state->Capture())){state->Release();return false;}
        struct Vertex{float x,y,z,rhw,u,v;};const float l=v.x-.5f,t=v.y-.5f,r=l+v.w,b=t+v.h;
        Vertex verts[]={{l,t,0,1,0,0},{r,t,0,1,1,0},{l,b,0,1,0,1},{r,b,0,1,1,1}};
        HRESULT hr=S_OK;
        auto set=[&](HRESULT h){if(FAILED(h)&&SUCCEEDED(hr))hr=h;};
        set(d->SetVertexShader(nullptr));set(d->SetPixelShader(nullptr));set(d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1));
        set(d->SetRenderState(D3DRS_ZENABLE,FALSE));set(d->SetRenderState(D3DRS_ZWRITEENABLE,FALSE));set(d->SetRenderState(D3DRS_LIGHTING,FALSE));set(d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE));set(d->SetRenderState(D3DRS_FOGENABLE,FALSE));set(d->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE));set(d->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE));set(d->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE));set(d->SetRenderState(D3DRS_STENCILENABLE,FALSE));set(d->SetRenderState(D3DRS_SRGBWRITEENABLE,FALSE));set(d->SetRenderState(D3DRS_COLORWRITEENABLE,15));set(d->SetRenderState(D3DRS_CLIPPLANEENABLE,0));set(d->SetRenderState(D3DRS_FILLMODE,D3DFILL_SOLID));
        set(d->SetTexture(0,texture_));set(d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1));set(d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE));set(d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1));set(d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE));set(d->SetTextureStageState(0,D3DTSS_TEXCOORDINDEX,0));set(d->SetTextureStageState(0,D3DTSS_TEXTURETRANSFORMFLAGS,D3DTTFF_DISABLE));set(d->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE));set(d->SetTextureStageState(1,D3DTSS_ALPHAOP,D3DTOP_DISABLE));
        set(d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP));set(d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP));set(d->SetSamplerState(0,D3DSAMP_SRGBTEXTURE,0));set(d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR));set(d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR));set(d->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE));
        if(SUCCEEDED(hr))set(d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,verts,sizeof(Vertex)));
        // Dynamic focus and cursor, after the baked background. Same viewport transform as hit test.
        if(SUCCEEDED(hr)&&layout){
            struct CV{float x,y,z,rhw;DWORD color;};
            auto line=[&](float x,float y,float x2,float y2,DWORD c){CV a[]={{x-.5f,y-.5f,0,1,c},{x2-.5f,y2-.5f,0,1,c}};set(d->DrawPrimitiveUP(D3DPT_LINELIST,1,a,sizeof(CV)));};
            set(d->SetTexture(0,nullptr));set(d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE));set(d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE));set(d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE));
            if(SUCCEEDED(hr))for(const auto& q:layout->regions)if(int(q.slot)==selected){float x=v.x+q.l*v.w/layout->width,y=v.y+q.t*v.h/layout->height,x2=v.x+q.r*v.w/layout->width,y2=v.y+q.b*v.h/layout->height;line(x,y,x2,y,0xffffcc66);line(x2,y,x2,y2,0xffffcc66);line(x2,y2,x,y2,0xffffcc66);line(x,y2,x,y,0xffffcc66);}
            if(SUCCEEDED(hr)&&mx>=v.x&&my>=v.y&&mx<v.x+v.w&&my<v.y+v.h){line(float(mx),float(my),float(mx),float(my+15),0xffffffff);line(float(mx),float(my),float(mx+10),float(my+10),0xffffffff);line(float(mx+10),float(my+10),float(mx+4),float(my+10),0xffffffff);}
        }
        HRESULT restored=state->Apply();state->Release();return SUCCEEDED(hr)&&SUCCEEDED(restored);
    }
};
}
