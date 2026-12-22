"""Lager lydene til maskinen som WAV.  python Verktoy/lyder.py utmappe"""
import sys, wave
from pathlib import Path
import numpy as np

F = 44100; ut = Path(sys.argv[1]); ut.mkdir(parents=True, exist_ok=True); rng = np.random.default_rng(1)
t = lambda s: np.arange(int(F * s)) / F


def tone(f, s, fall=8, form="myk"):
    x = t(s); b = np.sin(2 * np.pi * f * x)
    if form == "pc": b = .6 * np.sign(b) * .5 + .4 * b
    else: b = b + .3 * np.sin(4 * np.pi * f * x) + .12 * np.sin(6 * np.pi * f * x)
    return b * np.exp(-fall * x) * np.minimum(1, x * 400)


def stoy(s, fall, glatt=1):
    n = rng.normal(0, 1, int(F * s)); n = np.convolve(n, np.ones(glatt) / glatt, "same") * glatt ** .5
    return n * np.exp(-fall * t(s))


def miks(*d):
    n = max(int(F * p) + len(a) for p, a, _ in d); r = np.zeros(n)
    for p, a, v in d: i = int(F * p); r[i:i + len(a)] += a * v
    return r


def lagre(navn, a, v=.6):
    a = a / np.abs(a).max() * v; k = min(400, len(a)); a[-k:] *= np.linspace(1, 0, k)
    with wave.open(str(ut / f"S_{navn}.wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(F); w.writeframes((a * 32767).astype("<i2").tobytes())


lagre("Klikk", miks((0, stoy(.03, 260, 3), 1), (.055, stoy(.025, 320, 2), .5)), .28)
lagre("Kjop", miks((0, tone(660, .18, 16), .7), (.08, tone(990, .4, 9), 1)), .42)
lagre("Salg", miks((0, tone(990, .18, 16), .7), (.08, tone(740, .4, 9), 1)), .42)
lagre("Beskjed", miks((0, tone(784, .5, 7), 1), (.11, tone(1047, .7, 6), .8)), .42)
lagre("Feil", miks((0, tone(196, .28, 6, "pc"), 1), (.02, tone(147, .3, 6, "pc"), .7)), .36)
lagre("Epost", miks((0, tone(880, .3, 10), .8), (.10, tone(1109, .3, 10), .8), (.20, tone(1319, .7, 6), 1)), .42)
# Oppstart: bryter, vifte, harddisk og et pip
s = 5.0; x = t(s); vifte = np.convolve(rng.normal(0, 1, len(x)), np.ones(60) / 60, "same") * np.minimum(1, x / 1.6) * np.minimum(1, (s - x) / 1.2) * .9
disk = [(.7 + k * .055 + rng.random() * .04, stoy(.02, 220, 5), .22 + .2 * rng.random()) for k in range(60) if rng.random() < .62]
akk = [(2.75 + i * .09, tone(f, 2.0, 2.0), .10) for i, f in enumerate((262, 392, 523, 659, 988))]
lagre("Oppstart", miks((0, vifte, .8), (0, stoy(.08, 90, 6), .9), (.35, tone(1000, .16, 1, "pc"), .16), *disk, *akk), .5)
