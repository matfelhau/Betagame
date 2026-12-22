"""Lager teksturene til rommet og pasientene. Kjør:  python3 teksturer.py <mappen Microsoft-Rocketbox/Assets/Avatars> <Verktoy/teksturer>
Krever Pillow og numpy. Pasientene bygger på Microsoft Rocketbox (MIT), se Verktoy/pasienter/LISENS-Rocketbox.md."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

AVATARER, UT = Path(sys.argv[1]), Path(sys.argv[2])
UT.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(4)


def lagre(navn, a):
    im = Image.fromarray(np.clip(a, 0, 255).astype("uint8"))
    im.save(UT / navn, quality=93) if navn.endswith("jpg") else im.save(UT / navn)


def stoy(h, w, sy, sx, r=rng):
    """Mykt støy som kan legges side om side uten skjøt."""
    ny, nx = max(2, h // sy), max(2, w // sx)
    a = np.pad(r.random((ny, nx)), 2, mode="wrap")
    ky, kx = h / ny, w / nx
    stor = Image.fromarray((a * 255).astype("uint8")).resize((round((nx + 4) * kx), round((ny + 4) * ky)), Image.BICUBIC)
    y, x = round(2 * ky), round(2 * kx)
    return np.asarray(stor)[y:y + h, x:x + w] / 255.0


def uskarp(a, r):
    return np.asarray(Image.fromarray(np.clip(a, 0, 255).astype("uint8")).filter(ImageFilter.GaussianBlur(r))).astype(np.float32)


def normal(hoyde, styrke):
    """Normalkart i OpenGL-retning fra et høydekart som kan legges side om side."""
    dx = (np.roll(hoyde, -1, 1) - np.roll(hoyde, 1, 1)) * styrke
    dy = (np.roll(hoyde, -1, 0) - np.roll(hoyde, 1, 0)) * styrke
    n = np.dstack([-dx, dy, np.ones_like(dx)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    return (n * 0.5 + 0.5) * 255


# ---------------------------------------------------------------- rommet
def gulv():
    w, n = 2048, 10
    g = np.zeros((w, w, 3))
    for i in range(n):
        x0, x1 = i * w // n, (i + 1) * w // n
        y, slutt = int(rng.integers(0, w)), 0
        while slutt < w:
            lengde = min(int(rng.integers(700, 1100)), w - slutt)
            if w - slutt - lengde < 500:
                lengde = w - slutt
            f = stoy(lengde, x1 - x0, 400, 14) * .55 + stoy(lengde, x1 - x0, 160, 4) * .45
            p = np.array([186, 151, 112]) * (.9 + .16 * rng.random()) * (.80 + .36 * f[..., None])
            p[:, :2] *= .62
            p[:2] *= .6
            g[(np.arange(lengde) + y + slutt) % w, x0:x1] = p
            slutt += lengde
    lagre("gulv.jpg", g)


def tre():
    f = stoy(2048, 2048, 1000, 60) * .45 + stoy(2048, 2048, 680, 14) * .35 + stoy(2048, 2048, 500, 4) * .2
    aar = .5 + .5 * np.sin((f * 9 + np.arange(2048)[None] * 10 * np.pi / 2048) * 2)
    lagre("tre.jpg", np.array([186, 146, 104]) * (.80 + .20 * f[..., None] + .10 * aar[..., None]))


def stoff():
    s = 1024
    y, x = np.mgrid[0:s, 0:s]
    vev = np.sin(x * np.pi / 4) * (((x // 4 + y // 4) % 2) * 2 - 1) * .5 + np.sin(y * np.pi / 4) * (((x // 4 + y // 4) % 2) * -2 + 1) * .5
    lagre("vev_n.png", normal(vev * .5 + stoy(s, s, 3, 3) * .5 + stoy(s, s, 60, 60) * 3, .35))
    lagre("puss_n.png", normal(stoy(s, s, 9, 9) + stoy(s, s, 4, 4) * .6 + stoy(s, s, 40, 40) * 2, .7))
    d = np.ones((s, s, 3)) * np.array([238, 238, 234])
    for p, b, c in ((0, 16, (134, 164, 176)), (30, 5, (134, 164, 176)), (64, 5, (206, 178, 140))):
        d[:, (x[0] % 128 >= p) & (x[0] % 128 < p + b)] = c
    lagre("dyne.jpg", d * (.965 + .035 * ((x // 2 + y // 2) % 2))[..., None])


def utsikt():
    """Vinterlandskap ved fjorden. Det er alltid ute av fokus bak ruten."""
    w, h = 1600, 1200
    t = np.linspace(0, 1, h)[:, None, None]
    im = np.repeat((1 - t) * np.array([168, 196, 226]) + t * np.array([255, 232, 206]), w, 1)
    for base, hoyde, fro, farge, sno in ((760, 380, 3, (150, 172, 200), .75), (820, 190, 8, (108, 132, 158), .45), (850, 70, 11, (66, 86, 98), .2)):
        r = np.random.default_rng(fro)
        aas = sum(np.interp(np.arange(w) / w * 2 ** o, np.arange(2 ** o + 2), r.random(2 ** o + 2)) * hoyde / 2 ** (o * .8) for o in range(1, 9))
        m = np.arange(h)[:, None] >= (base - aas).astype(int)
        s = stoy(h, w, 40, 30)[..., None]
        k = np.array(farge) * (.88 + .24 * s)
        k = np.where(s > .35, k * (1 - sno) + np.array([236, 240, 248]) * sno, k)
        im[m] = k[m]
    im[850:960] = np.array([172, 190, 206])
    im[960:] = np.array([236, 240, 246])
    P = Image.fromarray(np.clip(im, 0, 255).astype("uint8"))
    D = ImageDraw.Draw(P)
    for _ in range(26):
        x, b = int(rng.integers(0, w)), int(rng.integers(985, 1130))
        H = (b - 900) * rng.uniform(1.2, 2.0)
        for k in range(9):
            y, br = b - H + H * k / 9, H * .05 + H * .21 * k / 9
            D.polygon([(x, y - H * .05), (x - br, y + H * .13), (x + br, y + H * .13)], fill=(60, 78, 74))
    P.filter(ImageFilter.GaussianBlur(14)).resize((800, 600)).save(UT / "utsikt.jpg", quality=93)


def maleri(navn, farger, fro):
    r, w, h = np.random.default_rng(fro), 600, 440
    P = Image.new("RGB", (w, h), farger[0])
    D = ImageDraw.Draw(P)
    for i, c in enumerate(farger[1:]):
        y = h * (.35 + .16 * i)
        D.polygon([(0, h)] + [(x, y + 40 * np.sin(x / 90 + i * 2 + fro) + r.normal(0, 5)) for x in range(0, w + 20, 20)] + [(w, h)], fill=c)
    a = np.asarray(P.filter(ImageFilter.GaussianBlur(1.2))).astype(float)
    lagre(navn, a + (r.random((h // 4 + 1, w // 9 + 1)).repeat(4, 0).repeat(9, 1)[:h, :w, None] - .5) * 22)


def maaler():
    from PIL import ImageFont
    f = lambda s: ImageFont.truetype(str(Path(__file__).resolve().parents[1] / "fonter/Inter.ttf"), s)
    P = Image.new("RGB", (824, 624), (8, 14, 18))
    D = ImageDraw.Draw(P)
    for i, (n, v, c) in enumerate((("BT", "- - -", (230, 236, 238)), ("Puls", "- -", (108, 214, 140)), ("SpO2", "- -", (110, 200, 235)), ("Temp", "- -", (240, 196, 110)))):
        y = 30 + i * 148
        D.text((40, y + 38), n, font=f(46), fill=(140, 156, 164))
        D.text((360, y), v, font=f(104), fill=c)
        D.line((40, y + 140, 784, y + 140), fill=(34, 46, 52), width=3)
    P.save(UT / "maaler.png")


# ---------------------------------------------------------------- pasientene
def klaer(b, id_):
    """Beholder folder, sømmer og hender, og bytter stoffet. Gir farge og en maske for hud."""
    H, W = b.shape[:2]
    R, G, B = b[..., 0], b[..., 1], b[..., 2]
    L = b.mean(2)
    y, x = np.mgrid[0:H, 0:W]
    fold = np.clip(uskarp(L, 5) / np.maximum(uskarp(L, 60), 12), .6, 1.4) ** .9
    skarp = np.clip(L / np.maximum(uskarp(L, 10), 10), .7, 1.25)
    strikk = .86 + .22 * np.abs(np.sin((x + 4 * np.abs(((y / 7) % 1) - .5) * 2) * np.pi / 8)) * (.8 + .2 * np.sin(y * 2 * np.pi / 7))
    varm = (L > 95) & (R > G * 1.18) & (G > 70)
    korn = .96 + .08 * rng.random((H, W, 1))
    if id_ == "arvid":  # blå strikkejakke og lys skjorte
        hud = varm & (y > 1640)
        skjorte = (R > G * 1.6) & ~hud
        ytter, inner = np.array([74, 96, 112]), np.array([214, 220, 224])
    elif id_ == "solveig":  # lys lilla strikkejakke over den stripete genseren
        hud = varm & (y < 560)
        skjorte = (np.abs(R - B) < 60) & (R < G * 1.3) & (y > 850) & (y < 1760) & (x > 830) & (x < 1230)
        ytter, inner = np.array([140, 118, 140]), None
    else:  # leif: stripete flanellpyjamas
        hud = varm & (y > 1640)
        skjorte = np.zeros((H, W), bool)
        ytter, inner = np.array([176, 184, 170]), np.array([214, 220, 224])
        striper = (x % 64 < 9)[..., None]
    hud, skjorte = uskarp(hud * 255., 1.5) / 255, uskarp(skjorte * 255., 1.5) / 255
    if id_ == "leif":
        ut = np.where(striper, np.array([112, 74, 70]), ytter) * (fold * skarp)[..., None] * korn
    else:
        ut = ytter * (fold * strikk)[..., None] * korn
    indre = b * .92 if inner is None else inner * skarp[..., None]
    ut = ut * (1 - skjorte[..., None]) + indre * skjorte[..., None]
    if id_ == "arvid":
        ut[uskarp(((B > R * 1.05) & (L > 85) & (x > 980) & (x < 1050) & (y > 1250)) * 255., 2) > 90] = (96, 74, 54)  # knapper
    h = b * np.array([.95, 1, 1.04])
    h = h.mean(2, keepdims=True) * .18 + h * .82
    return ut * (1 - hud[..., None]) + h * hud[..., None], uskarp(hud * 255, 1)


def hode(h, id_):
    """Eldre hud: dypere linjer, blekere farge, aldersflekker og hvitt hår. Gir farge og høyde."""
    H, W = h.shape[:2]
    y, x = np.mgrid[0:H, 0:W]
    L = h.mean(2)
    d1, d2 = L - uskarp(L, 4), L - uskarp(L, 16)
    munn_oye = (y > 1180) & ((x < 420) | (y > 1430))
    metning = (h.max(2) - h.min(2)) / np.maximum(h.max(2), 1)
    m = uskarp(metning * 255, 5) / 255
    if id_ == "solveig":  # blondt hår er like mettet som huden, så huden er tegnet som et omriss (500 punkter bredt)
        P = Image.new("L", (W, H), 255)
        D = ImageDraw.Draw(P)
        k = W / 500
        for omriss in ([(168, 172), (172, 118), (190, 86), (215, 76), (300, 74), (330, 98), (346, 132), (352, 172), (366, 168), (380, 150), (390, 165), (384, 205),
                        (396, 252), (500, 250), (500, 300), (400, 306), (330, 340), (250, 354), (170, 340), (100, 302), (0, 300), (0, 250), (104, 252), (118, 205), (110, 165), (120, 150), (134, 168)],
                       [(0, 290), (102, 290), (102, 430), (168, 430), (168, 500), (0, 500)]):
            D.polygon([(px * k, py * k) for px, py in omriss], fill=0)
        haar = np.asarray(P.filter(ImageFilter.GaussianBlur(9))) / 255.0
        munn_oye = (y > 1190) & (x < 690) & ((x < 418) | (y > 1760))
    else:
        haar = np.clip((.36 - m) / .10, 0, 1) * (y < 900)
    dybde = (.55, .6) if id_ == "solveig" else (.7, .75)
    f = h + (d1 * dybde[0] + d2 * dybde[1])[..., None]
    g = f.mean(2, keepdims=True)
    hud = (g + (f - g) * .80) * np.array([.97, 1, 1.05])
    if id_ == "solveig":  # leppestiften bort
        lepper = uskarp(((h[..., 0] > h[..., 1] * 1.75) & (np.abs(x - 1000) < 140) & (y > 760) & (y < 920)) * 255., 5)[..., None] / 255
        hud = hud * (1 - lepper * .6) + (g * np.array([1.22, .92, .86])) * lepper * .6
    flekker = np.zeros((H, W), np.float32)
    for _ in range(70):
        cx, cy, r = rng.integers(300, 1750), rng.integers(120, 1000), rng.uniform(2.5, 10)
        flekker[((x - cx) ** 2 + ((y - cy) * rng.uniform(.7, 1.3)) ** 2) < r * r] = rng.uniform(.25, .8)
    hud = hud * (1 - uskarp(flekker * 255, 2.5)[..., None] / 255 * np.array([.20, .30, .38]))
    hvitt = np.clip((g * .6 + L[..., None] * .4) * 1.05 + 62, 0, 246) * np.array([1, .995, .975])
    ut = hud * (1 - haar[..., None]) + hvitt * haar[..., None]
    ut[munn_oye] = h[munn_oye]
    hoyde = (d1 * 3 + d2 * 2.2) * ~munn_oye
    return ut, hoyde


PASIENTER = {"arvid": "Adults/Male_Adult_03", "solveig": "Professions/Business_Female_02", "leif": "Professions/Business_Male_07"}


def pasient(id_, sti):
    mappe = AVATARER / sti / "Textures"
    les = lambda s, m="RGB": np.asarray(Image.open(next(mappe.glob(f"*_{s}.tga"))).convert(m)).astype(np.float32)
    farge, maske = klaer(les("body_color"), id_)
    lagre(f"{id_}_kropp.jpg", farge)
    lagre(f"{id_}_kropp_hud.png", np.asarray(Image.fromarray(maske.astype("uint8")).resize((512, 512))))
    lagre(f"{id_}_kropp_n.png", les("body_normal"))
    farge, hoyde = hode(les("head_color"), id_)
    lagre(f"{id_}_hode.jpg", farge)
    n = les("head_normal") / 127.5 - 1
    n[..., :2] += (normal(hoyde, .012) / 127.5 - 1)[..., :2]
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    lagre(f"{id_}_hode_n.png", (n * .5 + .5) * 255)
    if list(mappe.glob("*_opacity_color.tga")):
        o = les("opacity_color", "RGBA").copy() if id_ != "solveig" else np.asarray(Image.open(next(p for p in mappe.glob("*_opacity_color.tga") if "glasses" not in p.name)).convert("RGBA")).astype(np.float32).copy()
        o[..., :3] = np.clip(o[..., :3].mean(2, keepdims=True) * 1.15 + 62, 0, 245)
        lagre(f"{id_}_haar.png", o)
    for g in mappe.glob("*glasses_opacity_color.tga"):
        Image.open(g).convert("RGBA").save(UT / f"{id_}_briller.png")


if __name__ == "__main__":
    gulv(), tre(), stoff(), utsikt(), maaler()
    maleri("maleri1.jpg", [(232, 205, 170), (150, 170, 180), (92, 122, 130), (178, 140, 92), (120, 96, 62)], 1)
    maleri("maleri2.jpg", [(196, 212, 220), (130, 158, 170), (70, 98, 96), (196, 176, 120)], 5)
    for i, s in PASIENTER.items():
        pasient(i, s)
