"""Prepare the optional embedded HD preview art from locally supplied images.
No web downloads or game files required. Run before building the editor.
"""
from pathlib import Path
import argparse
from PIL import Image

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('waterless', type=Path)
p.add_argument('watered', type=Path)
a = p.parse_args()
root = Path(__file__).resolve().parents[1] / 'desktop/web'
for kind, source in [('waterless', a.waterless), ('watered', a.watered)]:
    with Image.open(source) as im:
        if im.width != im.height or not 1 <= im.width <= 2048:
            raise ValueError(f'{source}: expected square full-world map <=2048 pixels')
        im = im.convert('RGBA' if kind == 'waterless' else 'RGB')
        if kind == 'waterless' and im.getchannel('A').getextrema()[0] == 255:
            raise ValueError('waterless artwork must have an actual alpha channel')
        target = root / f'starter-{kind}.png'
        im.save(target, optimize=True)
        if target.stat().st_size > 12000000:
            target.unlink()
            raise ValueError('PNG exceeds 12 MB asset limit')
        print(f'{target}: {im.width}x{im.height}, {target.stat().st_size} bytes')
