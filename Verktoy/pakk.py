"""Pakker skrifter og bilder til Content/Maskin/maskin.dat, som spillet leser ved oppstart.
Kjør fra prosjektmappen:  python Verktoy/pakk.py   (krever Pillow)"""
import struct
from pathlib import Path
from PIL import Image, ImageEnhance

ROT = Path(__file__).resolve().parent
SKRIFTER = ["helvR08", "helvB08", "helvR10", "helvB10", "helvB14", "helvB24", "timB24", "timB14", "timR12", "timR14", "courB10"]


def les_pcf(sti):
    d = sti.read_bytes()
    n = struct.unpack_from("<I", d, 4)[0]
    tab = {t[0]: t for t in (struct.unpack_from("<4I", d, 8 + 16 * i) for i in range(n))}

    def start(typ):
        _, _, _, off = tab[typ]
        fmt = struct.unpack_from("<I", d, off)[0]
        return off + 4, fmt, ">" if fmt & 4 else "<"

    p, fmt, e = start(4)  # mål
    maal = []
    if fmt & 0x100:
        k = struct.unpack_from(e + "H", d, p)[0]
        for i in range(k):
            l, r, w, a, s = (x - 128 for x in struct.unpack_from("5B", d, p + 2 + 5 * i))
            maal.append((l, r, w, a, s))
    else:
        k = struct.unpack_from(e + "I", d, p)[0]
        maal = [struct.unpack_from(e + "5h", d, p + 4 + 12 * i) for i in range(k)]
    p, fmt, e = start(8)  # punktbilder
    k = struct.unpack_from(e + "I", d, p)[0]
    off = struct.unpack_from(e + f"{k}I", d, p + 4)
    data = p + 4 + 4 * k + 16
    pad, msb, enhet = 1 << (fmt & 3), bool(fmt & 8), 1 << ((fmt >> 4) & 3)
    p, fmt2, e = start(32)  # tegntabell
    c0, c1, r0, r1, _ = struct.unpack_from(e + "5H", d, p)
    tegn = {}
    for c in range(c0, c1 + 1):
        i = struct.unpack_from(e + "H", d, p + 10 + 2 * (c - c0))[0]
        if i == 0xFFFF:
            continue
        l, r, w, a, s = maal[i]
        b, h = r - l, a + s
        rad = ((b + 7) // 8 + pad - 1) // pad * pad
        px = bytearray()
        for y in range(h):
            for x in range(b):
                o = x // 8
                if msb != bool(fmt & 4) and enhet > 1:
                    o ^= enhet - 1
                v = d[data + off[i] + y * rad + o]
                px.append((v >> (7 - x % 8 if msb else x % 8)) & 1)
        tegn[c] = (w, b, h, l, a, bytes(px))
    p, fmt, e = start(2)  # høyde
    asc, desc = struct.unpack_from(e + "2i", d, p + 8)
    return asc, desc, tegn


def bilde(navn, str_=None, farger=0):
    im = Image.open(ROT / "bilder" / f"{navn}.png").convert("RGBA")
    if str_:
        im = im.resize(str_, Image.LANCZOS)
    if farger:
        im = im.convert("RGB").quantize(farger, dither=Image.Dither.FLOYDSTEINBERG).convert("RGBA")
    return im


ut = bytearray(b"MDAT") + struct.pack("<I", len(SKRIFTER))
for s in SKRIFTER:
    asc, desc, tegn = les_pcf(ROT / "fonter" / f"{s}.pcf")
    ut += struct.pack("<2i", asc, desc)
    for c in range(256):
        w, b, h, l, a, px = tegn.get(c, (0, 0, 0, 0, 0, b""))
        ut += struct.pack("<5h", w, b, h, l, a) + px
bak = ImageEnhance.Brightness(bilde("bak")).enhance(1.25)
bak = bak.convert("RGB").quantize(96, dither=Image.Dither.FLOYDSTEINBERG).convert("RGBA")
bilder = [bak]
for n in ("megler", "nyheter", "epost", "butikk", "maskin", "disk"):
    bilder += [bilde(n, (56, 56)), bilde(n, (22, 22))]
bilder += [bilde(n) for n in ("modem", "minne", "kursvakt")]
ut += struct.pack("<I", len(bilder))
for im in bilder:
    r, g, b, a = im.split()
    ut += struct.pack("<2i", *im.size) + Image.merge("RGBA", (b, g, r, a)).tobytes()
(ROT.parent / "Content" / "Maskin" / "maskin.dat").write_bytes(ut)
print(len(ut) // 1024, "kB")
