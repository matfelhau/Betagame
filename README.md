# Betagame

Et åpent spill om aksjer og fond, laget i Unreal Engine 5.9. Alt skjer på en datamaskin, sent på kvelden med regn og neon utenfor vinduet. All tekst i spillet er på engelsk.

## Kom i gang

1. Høyreklikk `Betagame.uproject` og velg **Generate Visual Studio project files**, eller åpne filen og svar ja til å bygge.
2. Trykk **Play** i kartet `Rommet`.

| Tast | Gjør |
| --- | --- |
| Venstreklikk i grafen | Åpner handelsmenyen |
| Dra i grafen | Går bakover i tid |
| Hjul | Zoomer |
| Talltaster | Skriver antall |
| Mellomrom | Pause |
| Tab | Lener deg bakover |
| Esc | Startmenyen |

## Slik henger det sammen

- `Source/Betagame/Kjerne/Marked` er økonomien: kurser, nyheter, tips og handel.
- `Source/Betagame/Kjerne/Maskin` er skrivebordet og programmene. Fargene ligger samlet i `Tema`.
- `Source/Betagame/Skjerm` viser maskinen på glasset i rommet, og `Spiller` styrer mus, taster og kamera.
- Nye oppgraderinger legges i `EOppgradering` og tabellen `Oppgraderinger` i `Marked.cpp`, med et bilde i `EBilde` og `Verktoy/pakk.py`.

Mappen `Kjerne` er ren C++ uten Unreal, så den kan testes for seg selv. Kommandoene står øverst i filene i `Tester`.

## Bygge grafikken på nytt

- `python Verktoy/pakk.py` pakker skrifter og bilder til `Content/Maskin/maskin.dat`.
- `blender -b -P Verktoy/blender/rom.py -- teksturmappe Verktoy/rom/rom.glb` lager rommet. Teksturene kommer fra `Verktoy/rom_teksturer.py`. Kopier `by.png` til `Verktoy/rom/By.png`; det er bildet bak regnet i vinduet.
- `Verktoy/bygg_rom.py` kjøres i Unreal og lager materialet, lyset og kartet.

Skriftene er Inter og Newsreader, begge under SIL Open Font License. Lisensene ligger i `Verktoy/fonter`.

Utgaven med 90-tallsmaskin er bevart i commit `40b8696`.
