"""Draws the two tray/program icons: the sign DUB "tablet" in white on lapis (on grey when switched off)."""
from PIL import Image, ImageDraw, ImageFont
import os, sys
font = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'fonts', 'NotoSansCuneiform-Regular.ttf')
def one(sz, bg):
    k = 8; n = sz * k
    im = Image.new('RGBA', (n, n)); d = ImageDraw.Draw(im)
    d.rounded_rectangle((0, 0, n - 1, n - 1), radius=n * 0.2, fill=bg)
    f = ImageFont.truetype(font, int(n * (0.74 if sz <= 24 else 0.66)))
    b = d.textbbox((0, 0), '\U0001207e', font=f)
    d.text(((n - (b[2] - b[0])) / 2 - b[0], (n - (b[3] - b[1])) / 2 - b[1]), '\U0001207e', font=f, fill='white')
    return im.resize((sz, sz), Image.LANCZOS)
for name, bg in (('on', (38, 75, 140, 255)), ('off', (138, 146, 155, 255))):
    ims = [one(s, bg) for s in (256, 64, 48, 40, 32, 24, 20, 16)]
    ims[0].save(f'{sys.argv[1]}/{name}.ico', sizes=[i.size for i in ims], append_images=ims[1:])
ims[0].save(f'{sys.argv[1]}/icon-off.png'); one(256, (38, 75, 140, 255)).save(f'{sys.argv[1]}/icon-on.png')
