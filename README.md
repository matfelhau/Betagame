# Pasientspillet

Et øvingsspill for førsteårs sykepleierstudenter, laget i Unreal Engine 5.9. Du går inn til én pasient, ser, spør, måler, vurderer og handler. Så ringer du legen med ISBAR og får en forklarende tilbakemelding. Innholdet er til øving, og erstatter ikke prosedyrene på arbeidsplassen.

## Kom i gang

1. Høyreklikk `Pasientspill.uproject` og velg **Generate Visual Studio project files**, eller åpne filen og svar ja til å bygge.
2. Trykk **Play** i kartet `Rommet`.

| Tast | Gjør |
| --- | --- |
| 1 til 9 | Velger svaret eller spørsmålet med det tallet |
| 0 til 3 | Setter NEWS2-poeng på målingen som vises |
| S, P, M, T, V | Se, spør, mål, tiltak og vurder. Tab går til neste |
| R | Ringer legen |
| Enter | Den grønne knappen |
| J, O | Journal og ordliste |
| Mellomrom | Viser hele replikken med en gang |
| Page Up, Page Down | Ruller i listen |
| Esc | Meny, eller lukker et vindu |

Alt kan også gjøres med musen. Fagord i teksten kan trykkes på.

## Slik henger det sammen

- `Content/Kasus` har pasientene, ordlisten og kildene. Formatet står i `Dokumenter/OPPSKRIFT.md`.
- `Source/Pasientspill/Kjerne` er reglene i ren C++ uten Unreal: `Pasientfil` leser og sjekker filene, `News2` regner poeng, `Okt` er én gjennomspilling med tilbakemelding, og `Fremgang` er det som lagres.
- `Spill` holder tilstanden. `Grensesnitt` er rammen og byggeklossene, `Skjermer` er innholdet på hver skjerm, og `Stil` har fargene og skriftene.
- `Spiller` styrer kamera og taster, og `Pasientaktor` styrer ansiktet til pasienten.

En ny pasient trenger en fil i `Content/Kasus`, en modell, og navnet sitt i listen i `FSpill::Last`. Kjør `gjennomgang` etter hver endring i pasientfilene.

## Tester

Kommandoene for testene av kjernen står øverst i filene i `Tester`. De trenger ikke Unreal.

Selve spillet prøves fra kommandolinjen. Alle valgene står øverst i `Selvtest.cpp`.

```
UnrealEditor.exe Pasientspill.uproject -game -windowed -ResX=1920 -ResY=1080 -Selvtest -Bildemappe=C:/bilder -log
UnrealEditor.exe Pasientspill.uproject -game -windowed -ResX=2560 -ResY=720 -Bilde=C:/bilder/bred.png -Skjerm=samtale
```

Selvtesten skriver `SELVTEST FERDIG: 0 feil` i loggen når alt er i orden.

## Det koden venter å finne i Content

Mangler noe av dette, blir det logget, og spillet fortsetter uten.

**Kartet** `/Game/Kart/Rommet` har fire aktører med tagg (Actor Tags):

| Tagg | Aktør |
| --- | --- |
| `kam_rom` | CameraActor med hele rommet. Brukes i menyen, i vaktrapporten og bak tilbakemeldingen |
| `kam_samtale` | CameraActor nær senga. Pasienten er til venstre for midten, i øvre halvdel av bildet |
| `kam_hode` | CameraActor tett på ansiktet |
| `pasient` | Hvilken som helst aktør. Pasienten får samme plass, retning og skala |

Bruk vanlig CameraActor. Bare plass, retning og synsfelt blir lest. Synsfeltet gjelder et bilde i 16:9, og bredere skjermer viser mer på sidene. Pasienten skal ikke ligge i kartet, for den lages av spillet.

**Pasientene** ligger i `/Game/Pasienter/<modell>/SK_<modell>`, der `<modell>` er feltet i pasientfilen: `arvid`, `solveig` og `leif`. Posituren ligger i bindingen, og ingen animasjon brukes. Origo er det punktet som skal ligge der taggen `pasient` er.

Morph targets fra Microsoft Rocketbox: `AK_01`, `AK_02`, `AK_03`, `AK_09`, `AK_10`, `AK_25`, `AK_30`, `AK_31`, `AK_44`, `AK_45`, `AU_25_LipsPart`, `AU_41_LidDroop` og `AA_VI_01` til `AA_VI_14`, alle med sine fulle navn. Importen kan gjerne legge noe foran eller bak navnet. `Pust` er valgfri: 0 er utpust og 1 er innpust.

**Skriftene** ligger i `Content/Skrift`. `InterHalvfet.ttf` og `News.ttf` er faste utgaver laget av de variable skriftene i `Verktoy/fonter`, siden Slate ikke kan velge vekt i en variabel skrift. Inter har vekt 620 og størrelse 20, og Newsreader har vekt 420 og størrelse 32. Begge er under SIL Open Font License.
