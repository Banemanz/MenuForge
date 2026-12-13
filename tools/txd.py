"""Lossless PC D3D9 RenderWare 3.6 TXD subset for FrontendStudio.
No dependencies for the binary codec. Original dictionaries may be copied verbatim.
"""
import struct, re
from dataclasses import dataclass
VERSION=0x1803FFFF
HEADER=struct.Struct('<III')
NATIVE=struct.Struct('<II32s32sIIHHBBBB')
MAX_TEXTURE=4096

def check(cond,msg):
    if not cond: raise ValueError(msg)

def chunk(kind, data): return HEADER.pack(kind,len(data),VERSION)+data

def read_chunk(data,pos,kind=None):
    check(0<=pos<=len(data)-12,'truncated chunk header')
    t,n,v=HEADER.unpack_from(data,pos); end=pos+12+n
    check(end<=len(data),'chunk crosses parent boundary')
    check(v==VERSION,'unsupported RenderWare version')
    check(kind is None or t==kind,'unexpected chunk type')
    return t,data[pos+12:end],end

@dataclass(frozen=True)
class Texture:
    name:str
    width:int
    height:int
    bgra:bytes

def encode(textures):
    textures=list(textures);check(1<=len(textures)<=64,'texture count')
    names=set();parts=[chunk(1,struct.pack('<HH',len(textures),2))]
    for t in textures:
        check(isinstance(t.name,str) and re.fullmatch('[a-zA-Z0-9_]{1,31}',t.name),'texture name')
        check(t.name.lower() not in names,'duplicate texture');names.add(t.name.lower())
        check(1<=t.width<=MAX_TEXTURE and 1<=t.height<=MAX_TEXTURE and len(t.bgra)==4*t.width*t.height,'texture dimensions')
        header=NATIVE.pack(9,0x3302,t.name.encode(),b'',0x500,21,t.width,t.height,32,1,4,1)
        parts.append(chunk(0x15,chunk(1,header+struct.pack('<I',len(t.bgra))+t.bgra)+chunk(3,b'')))
    return chunk(0x16,b''.join(parts)+chunk(3,b''))

def decode(data):
    _,root,end=read_chunk(data,0,0x16);check(end==len(data),'trailing data')
    _,info,pos=read_chunk(root,0,1);check(len(info)==4,'dictionary struct size')
    count,device=struct.unpack('<HH',info);check(device==2 and 1<=count<=64,'dictionary device/count')
    result=[];names=set()
    for _ in range(count):
        _,native,pos=read_chunk(root,pos,0x15);_,body,n=read_chunk(native,0,1)
        _,ext,n=read_chunk(native,n,3);check(n==len(native) and not ext,'unsupported native extension')
        check(len(body)>=92,'native header truncated')
        platform,filtering,name,mask,fmt,d3d,w,h,depth,mips,typ,flags=NATIVE.unpack_from(body)
        check(platform==9 and fmt==0x500 and d3d==21 and depth==32 and mips==1 and typ==4 and flags in (0,1),'unsupported native raster format')
        check(1<=w<=MAX_TEXTURE and 1<=h<=MAX_TEXTURE,'dimensions')
        size=struct.unpack_from('<I',body,88)[0];check(size==w*h*4 and len(body)==92+size,'invalid pixel length')
        check(b'\0' in name,'unterminated name');name=name.split(b'\0',1)[0].decode('ascii')
        check(re.fullmatch('[a-zA-Z0-9_]{1,31}',name) is not None and name.lower() not in names,'invalid or duplicate name');names.add(name.lower())
        result.append(Texture(name,w,h,body[92:]))
    _,ext,pos=read_chunk(root,pos,3);check(pos==len(root) and not ext,'unsupported dictionary extension')
    return result
