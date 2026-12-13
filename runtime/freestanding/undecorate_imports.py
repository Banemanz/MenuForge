#!/usr/bin/env python3
"""Set COFF short-import name type UNDECORATE for stdcall Win32 exports.
Keep decorated COFF linker symbol, resolve undecorated Windows DLL name.
See Microsoft PE/COFF short import header IMPORT_OBJECT_NAME_UNDECORATE.
"""
import pathlib, struct, sys, re
for name in sys.argv[1:]:
    p=pathlib.Path(name); b=bytearray(p.read_bytes()); assert b[:8]==b'!<arch>\n'; pos=8; count=0
    while pos<len(b):
        h=b[pos:pos+60]; assert len(h)==60 and h[58:60]==b'`\n'; size=int(h[48:58]); off=pos+60; assert off+size<=len(b)
        if b[off:off+4]==b'\0\0\xff\xff':
            assert size>=20 and struct.unpack_from('<H',b,off+6)[0]==0x14c
            sym=bytes(b[off+20:off+size]).split(b'\0',1)[0]
            assert re.fullmatch(rb'_[A-Za-z][A-Za-z0-9]*@\d+',sym),sym
            flags=struct.unpack_from('<H',b,off+18)[0]; struct.pack_into('<H',b,off+18,(flags&~0x1c)|(3<<2)); count+=1
        pos=off+size+(size%2)
    assert pos==len(b) and count; p.write_bytes(b); print(f'{p}: {count} stdcall imports normalized')
