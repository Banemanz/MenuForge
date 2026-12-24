"""Run native map processing against a user-owned image; no assets bundled."""
import argparse, pathlib, subprocess, tempfile, time
from PIL import Image
import numpy as np
p=argparse.ArgumentParser();p.add_argument('image');p.add_argument('output');p.add_argument('--key',default='728cb0');p.add_argument('--tolerance',type=int,default=12);p.add_argument('--mode',type=int,default=0,choices=[0,1,2]);a=p.parse_args()
root=pathlib.Path(__file__).resolve().parents[1];out=pathlib.Path(a.output);out.mkdir(parents=True,exist_ok=True)
im=Image.open(a.image).convert('RGBA');w,h=im.size;assert 0<w<=2048 and 0<h<=2048
rgba=np.array(im);raw=rgba[:,:,[2,1,0,3]].copy()
with tempfile.TemporaryDirectory() as d:
 d=pathlib.Path(d);raw.tofile(d/'source');subprocess.run(['clang++','-O2','-std=c++17',str(root/'tools/map_quality_probe.cpp'),'-o',str(d/'probe')],check=True)
 t=time.perf_counter();subprocess.run([str(d/'probe'),str(d/'source'),str(d/'result'),str(w),str(h),a.key,str(a.tolerance),str(a.mode)],check=True);elapsed=time.perf_counter()-t
 data=np.fromfile(d/'result',dtype=np.uint8);assert data.size==w*h*20
 matte=data[:w*h*4].reshape(h,w,4)[:,:,[2,1,0,3]];up=data[w*h*4:].reshape(h*2,w*2,4)[:,:,[2,1,0,3]]
 Image.fromarray(matte).save(out/'matte.png');Image.fromarray(up).save(out/'enhanced.png')
 bg=Image.new('RGBA',(w*2,h*2),'#122229');bg.alpha_composite(Image.fromarray(up));bg.convert('RGB').save(out/'composited.png')
 r,g,b=rgba[:,:,:3].astype(int).transpose(2,0,1);blue=(b-r>20)&(b-g>12)&(g-r>5)
 print(f'{w}x{h} -> {2*w}x{2*h}; {elapsed:.3f}s local native processing incl. file I/O')
 print(f'Blue-color proxy: {int(blue.sum())} source pixels; {int((blue&(matte[:,:,3]>20)).sum())} with alpha >20; diagnostic only, not a semantic water label.')
