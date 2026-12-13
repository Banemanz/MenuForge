"""Read-only asset copying and lossless PNG interchange for supported TXDs."""
import argparse,hashlib,json
from pathlib import Path
from txd import encode,decode,Texture
from PIL import Image

def copy_original(game,dest):
    game=game.resolve();dest=dest.resolve()
    if dest.is_relative_to(game): raise ValueError('destination must be outside original game directory')
    dest.mkdir(parents=True,exist_ok=False);records=[]
    # Copy frontend, fonts and loading textures from the user's actual install; no assumed presence.
    for src in sorted((game/'models').iterdir()):
        if not src.is_file() or src.suffix.lower()!='.txd':continue
        if not (src.stem.lower().startswith(('fronten','loadsc','font')) or src.stem.lower() in ('hud','menu')): continue
        if not src.resolve().is_relative_to(game): raise ValueError('source outside game')
        blob=src.read_bytes();target=dest/src.name
        with target.open('xb') as f:f.write(blob)
        records.append({'source':str(src.relative_to(game)),'file':src.name,'bytes':len(blob),'sha256':hashlib.sha256(blob).hexdigest()})
    (dest/'manifest.json').write_text(json.dumps(records,indent=2));return records

def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='cmd',required=True)
    a=sub.add_parser('copy-original');a.add_argument('game',type=Path);a.add_argument('dest',type=Path)
    a=sub.add_parser('unpack');a.add_argument('txd',type=Path);a.add_argument('dest',type=Path)
    a=sub.add_parser('preview-stock');a.add_argument('txd',type=Path);a.add_argument('dest',type=Path)
    a=sub.add_parser('pack');a.add_argument('dest',type=Path);a.add_argument('images',type=Path,nargs='+')
    a=p.parse_args()
    if a.cmd=='copy-original': print('Copied',len(copy_original(a.game,a.dest)),'original dictionaries')
    elif a.cmd=='unpack':
        textures=decode(a.txd.read_bytes());a.dest.mkdir(parents=True,exist_ok=False)
        for t in textures: Image.frombytes('RGBA',(t.width,t.height),t.bgra,'raw','BGRA').save(a.dest/(t.name+'.png'))
    elif a.cmd=='preview-stock':
        from stock_txd import images
        textures=list(images(a.txd.read_bytes()));a.dest.mkdir(parents=True,exist_ok=False)
        for name,im in textures:im.save(a.dest/(name+'.png'))
    else:
        ts=[]
        for src in a.images:
            with Image.open(src) as im:
                im=im.convert('RGBA');ts.append(Texture(src.stem,*im.size,im.tobytes('raw','BGRA')))
        with a.dest.open('xb') as f:f.write(encode(ts))
if __name__=='__main__':main()
