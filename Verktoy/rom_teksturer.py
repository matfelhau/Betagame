"""Lager teksturene til rommet.  python Verktoy/rom_teksturer.py utmappe [håndskrift.ttf]   (krever numpy, Pillow og opencv)"""
import sys
from pathlib import Path
import cv2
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


# Bordplate i mørk valnøtt
s = stoy(1024, 1024, 5, 2, 4); fin = stoy(1024, 1024, 160, 3, 3); y = np.linspace(0, 1, 1024)[:, None]
aarer = .5 + .5 * np.sin((y * 9 + s * 3.2) * 2 * np.pi)
v = np.clip(.45 * aarer + .55 * fin, 0, 1)
lagre("tre", rampe(v, (30, 19, 14), (56, 35, 24), (82, 54, 37)))
lagre("tre_ru", np.repeat((100 + 70 * (1 - v) + 40 * stoy(1024, 1024, 4, 4))[..., None], 3, 2))
normal("tre_n", fin * .6 + aarer * .4, 1.3)

# Malt vegg, og vevd skrivebordsmatte
normal("vegg_n", stoy(1024, 1024, 128, 128, 3), 3.0)
g = np.indices((512, 512)).sum(0) % 8 < 4
normal("filt_n", g * .15 + rng.random((512, 512)) * .5, .8)

# Byen om natten. Tegnes med ekte lysstyrke og gjøres uskarp som gjennom et objektiv, så lysene blir runde.
B, H = 1800, 1200
by = np.zeros((H, B, 3), np.float32)
by[:] = rampe(np.linspace(0, 1, H), (3, 5, 14), (9, 9, 30), (30, 16, 50), (46, 20, 52))[:, None]
im = Image.fromarray(by.astype(np.uint8)); d = ImageDraw.Draw(im); lys = Image.new("RGB", (B, H)); dl = ImageDraw.Draw(lys)
for lag, (farge, hmin, hmax, tett) in enumerate((((16, 13, 36), 560, 1040, .30), ((10, 9, 24), 420, 860, .26), ((5, 5, 13), 240, 620, .20))):
    x = -30
    while x < B:
        b = int(rng.integers(110, 230)); y0 = H - int(rng.integers(hmin, hmax)); d.rectangle((x, y0, x + b, H), fill=farge); dl.rectangle((x, y0, x + b, H), fill=(0, 0, 0))
        for wy in range(y0 + 16, H, 30):
            for wx in range(x + 12, x + b - 14, 24):
                if rng.random() < tett:
                    f = [(255, 178, 84), (255, 206, 140), (150, 190, 255), (255, 140, 60)][int(rng.integers(0, 4))]; k = rng.random() * .22 + .05
                    dl.rectangle((wx, wy, wx + 11, wy + 15), fill=tuple(int(c * k) for c in f))
        x += b + int(rng.integers(-10, 16))
fet = ImageFont.truetype(str(Path(__file__).parent / "fonter/Inter.ttf"), 74); fet.set_variation_by_axes([32, 800])
for x, y, t, f in ((190, 470, "HOTEL", (255, 40, 120)), (1610, 380, "NOODLES", (40, 220, 255)), (800, 420, "BAR", (255, 90, 40))):
    dl.rounded_rectangle((x - 52, y - 34, x + 52, y + len(t) * 70 + 26), 18, outline=f, width=7)
    for k, c in enumerate(t): dl.text((x, y + 30 + k * 70), c, font=fet, fill=f, anchor="mm")
glod = np.asarray(lys, np.float32) / 255
for _ in range(120):  # gatelys og biler nederst
    x, y = int(rng.integers(0, B)), int(H - abs(rng.normal(0, 230))) - 4; f = [(1, .62, .22), (1, .16, .10), (.95, .92, .8), (.2, .9, 1), (1, .2, .6)][int(rng.choice(5, p=[.5, .2, .2, .05, .05]))]
    cv2.circle(glod, (x, y), 3, tuple(float(c * rng.uniform(1, 3.2)) for c in f), -1)
grunn = (np.asarray(im, np.float32) / 255) ** 2.2
r = 12; skive = np.hypot(*np.mgrid[-r:r + 1, -r:r + 1]) <= r; skive = skive.astype(np.float32) / skive.sum()
lin = cv2.filter2D(glod ** 2.2 * 2.6 + grunn, -1, skive, borderType=cv2.BORDER_REPLICATE)
lin += .55 * cv2.resize(cv2.GaussianBlur(cv2.resize(lin, (B // 4, H // 4), interpolation=cv2.INTER_AREA), (0, 0), 22), (B, H))
def ut_(a): return np.clip(a / (1 + a * .35), 0, 1) ** (1 / 2.2) * 255
lagre("by", ut_(lin))
# Med regn på ruten: hver dråpe viser byen opp ned
vaat = cv2.GaussianBlur(lin, (0, 0), 5); skarp = cv2.GaussianBlur(lin, (0, 0), 14)
for _ in range(2600):
    r = float(np.clip(rng.lognormal(1.35, .55), 2, 15)); x, y = rng.uniform(16, B - 16), rng.uniform(20, H - 20)
    hale = rng.random() < .10 and r > 5
    n = int(r + 2); yy, xx = np.mgrid[int(y) - n:int(y) + n + 1, int(x) - n:int(x) + n + 1]; u, w = (xx - x) / r, (yy - y) / (r * 1.12); q = np.hypot(u, w)
    if yy.min() < 0 or xx.min() < 0 or yy.max() >= H or xx.max() >= B: continue
    a = np.clip((1 - q) * r * .7, 0, 1)[..., None]
    sx = np.clip(x - u * 150, 0, B - 1).astype(int); sy = np.clip(y - w * 190, 0, H - 1).astype(int)
    f = skarp[sy, sx] * (1.5 - 1.0 * q[..., None] ** 4) + .35 * vaat[yy, xx] + .05 * np.exp(-((u + .35) ** 2 + (w + .4) ** 2) * 22)[..., None]
    vaat[yy, xx] = vaat[yy, xx] * (1 - a) + f * a
    if hale:
        L = int(rng.uniform(40, 220)); y0 = max(0, int(y - L)); hb = max(1, int(r * .45)); vaat[y0:int(y - r), int(x) - hb:int(x) + hb] = lin[y0:int(y - r), int(x) - hb:int(x) + hb] * 1.12
lagre("by_regn", ut_(vaat))

# Bilde på veggen: fjell ved vann
px = rampe(np.linspace(0, 1, 1000), (18, 26, 52), (70, 62, 110), (214, 120, 110), (250, 196, 150))[:, None] * np.ones((1, 700, 1))
im = Image.fromarray(px.astype(np.uint8)); d = ImageDraw.Draw(im); d.ellipse((400, 330, 560, 490), fill=(255, 232, 205))
for k, f in enumerate(((104, 82, 128), (62, 52, 96), (30, 30, 62), (13, 16, 34))):
    n = stoy(4, 700, 1, 4, 6)[0]; d.polygon([(0, 1000)] + [(x, 560 + k * 95 - n[x] * (250 - k * 40)) for x in range(700)] + [(700, 1000)], fill=f)
im.save(ut / "bilde.png")


def lapp(navn, tekst, farge, blekk=(24, 32, 70), str_=70):
    im = Image.new("RGB", (512, 512), farge); d = ImageDraw.Draw(im)
    f = ImageFont.truetype(hand, str_) if hand else ImageFont.load_default(str_)
    if hand: f.set_variation_by_axes([700])
    d.multiline_text((256, 262), tekst, font=f, fill=blekk, anchor="mm", align="center", spacing=6); im.save(ut / f"{navn}.png")


lapp("lapp1", "Trust\nno one!", (250, 222, 92), str_=112)
lapp("lapp2", "Rent due\nFriday\n$800", (246, 150, 160), str_=104)
