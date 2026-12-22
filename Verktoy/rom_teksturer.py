"""Lager teksturene til rommet.  python Verktoy/rom_teksturer.py utmappe [håndskrift.ttf]"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ut = Path(sys.argv[1]); ut.mkdir(parents=True, exist_ok=True)
hand = sys.argv[2] if len(sys.argv) > 2 else None
rng = np.random.default_rng(4)


def stoy(h, b, fy, fx, okt=5):
    """Sømløs verdistøy"""
    r = np.zeros((h, b)); a = 1.0; s = 0
    for _ in range(okt):
        g = rng.random((max(1, fy), max(1, fx)))
        im = np.tile(g, (3, 3)).astype(np.float32)
        im = np.asarray(Image.fromarray(im).resize((b * 3, h * 3), Image.BICUBIC))[h:2 * h, b:2 * b]
        r += a * im; s += a; a *= .5; fy *= 2; fx *= 2
    r /= s
    return (r - r.min()) / (r.max() - r.min())


def rampe(v, *f):
    p = np.linspace(0, 1, len(f)); f = np.array(f, float)
    return np.stack([np.interp(v, p, f[:, i]) for i in range(3)], -1)


def lagre(navn, a): Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(ut / f"{navn}.png")


def normal(navn, h, styrke):
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * styrke; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * styrke
    n = np.stack([-dx, dy, np.ones_like(h)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True)
    lagre(navn, (n * .5 + .5) * 255)


# Bordplate i valnøtt
s = stoy(1024, 1024, 5, 2, 4); fin = stoy(1024, 1024, 160, 3, 3); y = np.linspace(0, 1, 1024)[:, None]
aarer = .5 + .5 * np.sin((y * 9 + s * 3.2) * 2 * np.pi)
v = np.clip(.50 * aarer + .50 * fin, 0, 1)
lagre("tre", rampe(v, (44, 24, 14), (86, 48, 27), (122, 74, 43)))
lagre("tre_ru", np.repeat((90 + 70 * (1 - v) + 40 * stoy(1024, 1024, 4, 4))[..., None], 3, 2))
normal("tre_n", fin * .6 + aarer * .4, 1.6)

# Tapet med smale striper
x = np.arange(1024)[None, :]; g = stoy(1024, 1024, 4, 4)
st = ((x % 128) < 64).astype(float); kant = ((x % 64) < 3).astype(float)
f = rampe(np.broadcast_to(st, (1024, 1024)), (72, 88, 74), (84, 101, 84)) + kant[..., None] * np.array([34, 30, 12])
lagre("tapet", f * (.80 + .25 * g[..., None]) + rng.normal(0, 2, (1024, 1024, 1)))
normal("tapet_n", stoy(1024, 1024, 256, 256, 2), 1.2)

# Gulnet plast
g = stoy(512, 512, 3, 3, 5)
lagre("plast", rampe(g, (196, 184, 150), (208, 199, 172), (214, 208, 186)))
normal("plast_n", rng.random((512, 512)) * .5 + stoy(512, 512, 128, 128, 1) * .5, .55)

# By om kvelden utenfor vinduet
im = Image.new("RGB", (1024, 768)); px = np.zeros((768, 1024, 3))
px[:] = rampe(np.linspace(0, 1, 768), (10, 16, 44), (38, 36, 84), (150, 74, 84), (224, 128, 78))[:, None]
im = Image.fromarray(px.astype(np.uint8)); d = ImageDraw.Draw(im)
for lag, (farge, hmin, hmax) in enumerate((((54, 40, 70), 160, 380), ((30, 25, 48), 120, 300), ((12, 12, 24), 60, 220))):
    x = -20
    while x < 1024:
        b = int(rng.integers(50, 120)); h = int(rng.integers(hmin, hmax)); y0 = 768 - h
        d.rectangle((x, y0, x + b, 768), fill=farge)
        for wy in range(y0 + 10, 768, 16):
            for wx in range(x + 7, x + b - 8, 13):
                if rng.random() < .34: d.rectangle((wx, wy, wx + 6, wy + 8), fill=[(255, 206, 120), (255, 176, 84), (190, 214, 255)][int(rng.integers(0, 3))])
        x += b + int(rng.integers(0, 12))
im.filter(ImageFilter.GaussianBlur(2.2)).save(ut / "by.png")


def lapp(navn, tekst, farge, blekk=(24, 32, 70), str_=70):
    im = Image.new("RGB", (512, 512), farge); d = ImageDraw.Draw(im)
    f = ImageFont.truetype(hand, str_) if hand else ImageFont.load_default(str_)
    if hand: f.set_variation_by_axes([700])
    d.multiline_text((256, 262), tekst, font=f, fill=blekk, anchor="mm", align="center", spacing=6); im.save(ut / f"{navn}.png")


lapp("lapp1", "Trust\nno one!", (250, 222, 92), str_=112)
lapp("lapp2", "Rent due\nFriday\n$800", (246, 150, 160), str_=104)

# Avisside
im = Image.new("RGB", (768, 1024), (222, 214, 194)); d = ImageDraw.Draw(im)
try: f = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf", 100)
except OSError: f = ImageFont.load_default(100)
d.text((384, 80), "The Market Post", font=f.font_variant(size=74), fill=(26, 25, 24), anchor="mm"); d.rectangle((40, 146, 728, 152), fill=(26, 25, 24))
f2 = f.font_variant(size=58); d.text((40, 180), "Stocks take\na dive", font=f2, fill=(26, 25, 24), spacing=4)
d.rectangle((40, 350, 470, 640), fill=(120, 116, 106)); d.line([(60, 400), (150, 380), (230, 470), (300, 440), (450, 610)], fill=(30, 28, 26), width=10)
for k, (x0, y0) in enumerate(((500, 350), (40, 670), (272, 670), (500, 670))):
    for y in range(y0, 990 if y0 > 600 else 640, 15): d.rectangle((x0, y, x0 + 220 - int(rng.integers(0, 50)), y + 5), fill=(120, 114, 104))
im.save(ut / "avis.png")
