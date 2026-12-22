"""Pakker skrifter, bilder og selskapslogoer til Content/Maskin/maskin.dat, som spillet leser ved oppstart.
Kjør fra prosjektmappen:  python Verktoy/pakk.py   (krever Pillow og numpy)"""
import math
import struct
from pathlib import Path
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter, ImageFont

ROT = Path(__file__).resolve().parent
# Samme rekkefølge som ESkrift: fil, størrelse, vekt
SKRIFTER = [("Inter", 14, 450), ("Inter", 14, 620), ("Inter", 16, 440), ("Inter", 16, 600), ("Inter", 21, 620), ("Inter", 34, 640),
            ("News", 40, 640), ("News", 26, 640), ("News", 21, 420)]


def skrift(fil, str_, vekt):
    def lag(s):
        f = ImageFont.truetype(str(ROT / "fonter" / f"{fil}.ttf"), s, layout_engine=ImageFont.Layout.BASIC)
        f.set_variation_by_axes([min(32, max(14, str_)), vekt] if fil == "Inter" else [vekt, min(72, str_)])
        return f
    f, stor = lag(str_), lag(str_ * 32)
    asc, desc = f.getmetrics()
    bredde = {c: stor.getlength(chr(c)) / 32 for c in range(256) if c >= 32 and not 127 <= c < 160}
    tall = max(bredde[ord(c)] for c in "0123456789")  # alle sifre er like brede, så kursene står stille
    ut = struct.pack("<2i", asc, desc)
    for c in range(256):
        w = bredde.get(c, 0)
        dx = 0
        if chr(c).isdigit() and c < 128:
            dx, w = (tall - w) / 2, tall
        ut += struct.pack("<h", round(w * 64))
        for fase in range(4):
            if not w:
                ut += struct.pack("<4h", 0, 0, 0, 0)
                continue
            im = Image.new("L", (str_ * 3, str_ * 3))
            ImageDraw.Draw(im).text((str_ + dx + fase / 4, str_ * 2), chr(c), font=f, fill=255, anchor="ls")
            k = im.getbbox()
            if not k:
                ut += struct.pack("<4h", 0, 0, 0, 0)
                continue
            ut += struct.pack("<4h", k[2] - k[0], k[3] - k[1], k[0] - str_, str_ * 2 - k[1]) + im.crop(k).tobytes()
    return ut


def logo(n):
    """Selskapslogoene, tegnet stort og skalert ned"""
    s = 400
    im = Image.new("RGBA", (s, s)); d = ImageDraw.Draw(im)
    bunn = ["1467c9", "0f8b8d", "e4572e", "5b3fd6", "17324d", "3c7a3f", "d99a1c"][n]
    d.rounded_rectangle((0, 0, s - 1, s - 1), 96, fill="#" + bunn); h = "#ffffff"
    if n == 0:  # foss
        for k, (x, y0, y1) in enumerate(((110, 90, 270), (200, 90, 320), (290, 90, 230))): d.line((x, y0, x, y1), fill=h, width=46); d.ellipse((x - 23, y0 - 23, x + 23, y0 + 23), fill=h); d.ellipse((x - 23, y1 - 23, x + 23, y1 + 23), fill=h)
    elif n == 1:  # fisk
        d.ellipse((60, 120, 290, 280), fill=h); d.polygon([(265, 200), (350, 115), (350, 285)], fill=h); d.ellipse((112, 172, 142, 202), fill="#" + bunn)
    elif n == 2:  # robot
        d.rounded_rectangle((85, 135, 315, 315), 44, fill=h); d.line((200, 135, 200, 82), fill=h, width=22); d.ellipse((178, 52, 222, 96), fill=h)
        for x in (150, 250): d.ellipse((x - 26, 190, x + 26, 242), fill="#" + bunn)
        d.rounded_rectangle((150, 266, 250, 284), 9, fill="#" + bunn)
    elif n == 3:  # formørkelse
        d.ellipse((75, 75, 325, 325), fill=h); d.ellipse((128, 60, 350, 282), fill="#" + bunn)
    elif n == 4:  # skip
        d.polygon([(60, 215), (340, 215), (290, 300), (110, 300)], fill=h); d.rectangle((130, 150, 180, 200), fill=h); d.rectangle((195, 110, 245, 200), fill=h); d.rectangle((260, 165, 295, 200), fill=h)
        d.line([(50 + i * 5, 335 + 12 * math.sin(i / 4.5)) for i in range(61)], fill="#7fd0ff", width=16)
    elif n == 5:  # måne over ås
        d.ellipse((215, 75, 315, 175), fill="#ffe08a"); m = Image.new("L", (s, s)); ImageDraw.Draw(m).ellipse((-40, 205, 330, 560), fill=255); ImageDraw.Draw(m).ellipse((190, 250, 520, 600), fill=255)
        r = Image.new("L", (s, s)); ImageDraw.Draw(r).rounded_rectangle((0, 0, s - 1, s - 1), 96, fill=255); im.paste(Image.new("RGBA", (s, s), h), (0, 0), Image.composite(m, Image.new("L", (s, s)), r))
    else:  # fondets kake
        d.pieslice((75, 85, 315, 325), 0, 270, fill=h); d.pieslice((95, 65, 335, 305), 270, 360, fill="#ffe9b8")
    return im.resize((40, 40), Image.LANCZOS)


def bilde(navn, str_=None):
    im = Image.open(ROT / "bilder" / f"{navn}.png").convert("RGBA")
    return im.resize(str_, Image.LANCZOS) if str_ else im


ut = bytearray(b"MDAT") + struct.pack("<I", len(SKRIFTER))
for s in SKRIFTER:
    ut += skrift(*s)
bak = ImageEnhance.Brightness(bilde("bak").convert("RGB")).enhance(.80)
bilder = [bak.convert("RGBA"), bak.filter(ImageFilter.GaussianBlur(26)).convert("RGBA")]
for n in ("megler", "nyheter", "epost", "butikk", "maskin", "disk"):
    bilder += [bilde(n, (44, 44)), bilde(n, (22, 22))]
bilder += [bilde(n) for n in ("fiber", "minne", "kursvakt")] + [logo(n) for n in range(7)]
ut += struct.pack("<I", len(bilder))
for im in bilder:
    r, g, b, a = im.split()
    ut += struct.pack("<2i", *im.size) + Image.merge("RGBA", (b, g, r, a)).tobytes()
(ROT.parent / "Content" / "Maskin" / "maskin.dat").write_bytes(ut)
print(len(ut) // 1024, "kB")
