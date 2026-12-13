#include "d3d9_surface.hpp"
bool draw_surface(IDirect3DDevice9* d,safs::D3D9Surface& texture,safs::Surface& s){return texture.upload(d,s)&&texture.draw(d,s.fit(0,0,1280,720));}
