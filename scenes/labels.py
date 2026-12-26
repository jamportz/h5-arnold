"""labels.py -- the small print, as pictures: white words on black. tex/pack.png is a battery's side, tex/lens.png runs round the ring of a lens."""
import os
from PIL import Image, ImageDraw, ImageFont
T = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'tex'); os.makedirs(T, exist_ok=True)
def font(size, bold=False):
    import subprocess
    p = subprocess.run(['fc-match', '-f', '%{file}', 'Inter:semibold' if bold else 'Inter'], capture_output=True, text=True).stdout; return ImageFont.truetype(p, size)
def pack(back=False):
    """A battery's side. The arrow points to its handle, which is to the right on one side and to the left on the other."""
    W, H = 2048, 1024; i = Image.new('L', (W, H), 0); d = ImageDraw.Draw(i); d.text((40, 20), 'H5', 255, font(300, True)); d.text((52, 372), 'Battery', 255, font(118)); y = 560
    for l in ('1.9 kWh   4.1 kg   48 V', 'One is enough to walk to the other.', 'Pull, swap, push.'): d.text((54, y), l, 190, font(66)); y += 92
    if back: d.line((144, 906, 850, 906), 255, 14); d.polygon([(144, 868), (54, 906), (144, 944)], 255)
    else: d.line((54, 906, 760, 906), 255, 14); d.polygon([(760, 868), (850, 906), (760, 944)], 255)
    d.text((890, 868), 'pull', 255, font(66)); d.rounded_rectangle((1640, 60, 1980, 400), 40, outline=190, width=12); f = font(150, True); d.text((1810, 230), '46', 190, f, anchor='mm'); i.save(T + ('/pack_back.png' if back else '/pack.png'))
def lens():
    """Round the ring there are six screws, a sixth of the way apart, the first at 383: the words stand between them."""
    W, H = 8192, 256; i = Image.new('L', (W, H), 0); d = ImageDraw.Draw(i); f = font(150)
    for k, t in enumerate(('H5 VARIO', '17 mm  1:0.95', 'OIL + WATER', '10 ELEMENTS', '4 GROUPS')): d.text((383 + (k + 0.5) * W / 6, 128), t, 255, f, anchor='mm')
    d.text((7760, 128), '∞', 255, f, anchor='mm'); d.ellipse((7930, 88, 8010, 168), fill=255); i.save(T + '/lens.png')
if __name__ == '__main__': pack(); pack(True); lens()
