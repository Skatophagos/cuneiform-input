"""Draws installer/side.bmp, the picture on the installer's first and last page (164 x 314)."""
from PIL import Image, ImageDraw, ImageFont
import os, sys
here = os.path.dirname(os.path.abspath(__file__)); cun = os.path.join(here, '..', 'fonts', 'NotoSansCuneiform-Regular.ttf')
k = 4; W, H = 164 * k, 314 * k
im = Image.new('RGB', (W, H), (38, 75, 140)); d = ImageDraw.Draw(im)
for i, (ch, y) in enumerate((('\U0001207e', 46), ('\U000122ac', 122))):      # DUB.SAR, "tablet writer"
    f = ImageFont.truetype(cun, 62 * k); b = d.textbbox((0, 0), ch, font=f)
    d.text(((W - (b[2] - b[0])) / 2 - b[0], y * k - b[1]), ch, font=f, fill=(255, 255, 255))
d.rectangle((24 * k, 214 * k, W - 24 * k, 214 * k + k), fill=(142, 176, 238))
lat = [p for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',) if os.path.exists(p)][0]
f = ImageFont.truetype(lat, 17 * k); t = 'Ṭupšarru'; b = d.textbbox((0, 0), t, font=f)
d.text(((W - (b[2] - b[0])) / 2 - b[0], 232 * k), t, font=f, fill=(255, 255, 255))
im.resize((164, 314), Image.LANCZOS).save(os.path.join(here, '..', 'installer', 'side.bmp'))
