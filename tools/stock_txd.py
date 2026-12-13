"""Read-only mip-0 previews from PC SA TXDs. Preserve source TXD separately.
Unsupported rasters fail explicitly; no re-encoding of originals is attempted.
"""
import struct,re
from txd import read_chunk,NATIVE,check
from PIL import Image

def images(blob):
    _,root,end=read_chunk(blob,0,0x16);check(end==len(blob),'trailing data')
    _,info,pos=read_chunk(root,0,1);check(len(info)==4,'dictionary info')
    count,device=struct.unpack('<HH',info);check(device in (0,2) and count<=4096,'not PC D3D9 TXD')
    names=set()
    for _ in range(count):
        _,native,pos=read_chunk(root,pos,0x15);_,body,n=read_chunk(native,0,1)
        _,ext,n=read_chunk(native,n,3);check(n==len(native),'native trailing data')
        check(len(body)>=92,'native header');platform,filtering,name,mask,fmt,d3d,w,h,depth,mips,typ,flags=NATIVE.unpack_from(body)
        check(platform==9 and 1<=w<=4096 and 1<=h<=4096 and 1<=mips<=16 and typ==4,'unsupported raster structure')
        check(not flags&2 and not fmt&0x6000,'cube or paletted rasters not supported')
        name=name.split(b'\0',1)[0].decode('ascii');check(re.fullmatch('[a-zA-Z0-9_.-]{1,31}',name) is not None and name not in ('.','..') and name.lower() not in names,'unsafe/duplicate name');names.add(name.lower())
        offset=88;level0=None
        for level in range(mips):
            check(offset+4<=len(body),'truncated mip size');size=struct.unpack_from('<I',body,offset)[0];offset+=4
            check(size<=len(body)-offset,'truncated mip');data=body[offset:offset+size];offset+=size
            mw,mh=max(1,w>>level),max(1,h>>level)
            fourcc=struct.pack('<I',d3d)
            if fourcc in (b'DXT1',b'DXT3',b'DXT5'):
                block=8 if fourcc==b'DXT1' else 16;check(size==((mw+3)//4)*((mh+3)//4)*block,'invalid DXT mip size')
                if level==0: level0=Image.frombytes('RGBA',(w,h),data,'bcn',({b'DXT1':1,b'DXT3':2,b'DXT5':3}[fourcc],fourcc.decode()))
            elif d3d in (21,22):
                check(depth==32 and size==mw*mh*4,'invalid 32-bit mip')
                if level==0:level0=Image.frombytes('RGBA',(w,h),data,'raw','BGRA') if d3d==21 else Image.frombytes('RGB',(w,h),data,'raw','BGRX').convert('RGBA')
            else:raise ValueError(f'{name}: unsupported D3D format {d3d}; use Magic.TXD to export this texture')
        check(offset==len(body),'native raster trailing bytes')
        yield name,level0
    _,ext,pos=read_chunk(root,pos,3);check(pos==len(root),'dictionary trailing bytes')
