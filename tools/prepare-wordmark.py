"""Rebuild Flora Dragon's wordmark with Pillow and the pinned Google Fonts face."""
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from urllib.request import urlopen

from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parents[1]
# TikTok Sans, copyright 2024 TikTok Inc., SIL Open Font License 1.1.
FONT = ('https://raw.githubusercontent.com/google/fonts/'
        'dd7137463f65b214676ecbc34ae6a12564700a4f/ofl/tiktoksans/'
        'TikTokSans%5Bopsz,slnt,wdth,wght%5D.ttf')
DIGEST = '0e7f0a3e924c9a86478fc6fc2946de2e4ab8fc704ed72ee40434ade94bb9b0c6'


def main():
    with urlopen(FONT, timeout=30) as response:
        data = response.read()
    if sha256(data).hexdigest() != DIGEST:
        raise ValueError('Unexpected TikTok Sans font digest')

    scale = 8
    font = ImageFont.truetype(BytesIO(data), 18 * scale)
    # Axis order in this face is optical size, width, weight, slant.
    font.set_variation_by_axes([18, 76, 400, 0])
    text = 'SlashTheDragon'
    left, top, right, bottom = font.getbbox(text)
    ink = Image.new('L', (right - left, bottom - top))
    ImageDraw.Draw(ink).text((-left, -top), text, font=font, fill=255)
    # Match the original ink width, bottom edge and 16 grey levels.
    ink = ink.crop(ink.getbbox()).resize((103, 17), Image.Resampling.LANCZOS)
    mark = Image.new('L', (107, 22))
    mark.paste(ink, (2, 2))
    mark = mark.point([17 * round(value / 17) for value in range(256)])
    mark.save(ROOT / 'wasm/web/slash-the-dragon.gif', optimize=True)


if __name__ == '__main__':
    main()
