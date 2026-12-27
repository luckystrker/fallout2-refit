# SPDX-License-Identifier: GPL-3.0-or-later
"""Optional export of the wizard and README illustrations on Windows.
Requires Pillow, numpy, resvg-py and the Windows Bahnschrift font.
The exported resources are already included in the repository.
"""
import io
import os
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont
import resvg_py

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / 'installer' / 'art'
DOCS = ROOT / 'docs' / 'media'
AA = Image.Resampling.LANCZOS


def vector(name, width):
    data = resvg_py.svg_to_bytes(svg_path=str(ART / (name + '.svg')), width=width)
    with Image.open(io.BytesIO(data)) as im:
        return im.convert('RGBA')


def grain(image):
    pixels = np.asarray(image.convert('RGB'), dtype=np.float32)
    rng = np.random.default_rng(2241)
    dust = rng.normal(0, 3.8, (image.height, image.width, 1)).astype(np.float32)
    return Image.fromarray(np.uint8(np.clip(pixels + dust, 0, 255)))


def panorama(art, english):
    im = art.resize((3200, 1376), AA)
    mark = vector('refit', 2352).resize((1176, 517), AA)
    im.alpha_composite(mark, (245, 329))
    label = ('A NEW INTERFACE FOR FALLOUT 2' if english else 'НОВЫЙ ИНТЕРФЕЙС ДЛЯ FALLOUT 2')
    font = ImageFont.truetype(str(Path(os.environ['WINDIR']) / 'Fonts/bahnschrift.ttf'), 60)
    font.set_variation_by_name('Bold SemiCondensed')
    draw = ImageDraw.Draw(im)
    widths = [font.getlength(c) + 5.3 for c in label]
    x = 833 - (sum(widths) - 5.3) / 2
    for ch, width in zip(label, widths):
        draw.text((int(x), 966), ch, font=font, anchor='ls', fill='#f8eaca')
        x += width
    path = DOCS / ('guide-en.jpg' if english else 'guide-ru.jpg')
    grain(im.resize((1600, 688), AA)).save(path, quality=94, subsampling=0, optimize=True)


def main():
    art = vector('wasteland', 4800)
    # The wizard shows the water tank and the road in a vertical crop.
    side = art.crop((1060 * 3, 0, 1444 * 3, art.height))
    grain(side.resize((1056, 1896), AA)).save(ART / 'wasteland.jpg', quality=94,
                                               subsampling=0, optimize=True)
    vector('refit', 1980).resize((990, 436), AA).save(ART / 'wordmark.png', optimize=True)
    vector('app', 512).save(ART / 'refit.ico',
                            sizes=[(n, n) for n in (16, 20, 24, 32, 40, 48, 64, 128, 256)])
    for english in (False, True):
        panorama(art, english)


if __name__ == '__main__':
    main()
