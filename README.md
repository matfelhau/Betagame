# Kasinospill

Bygg og driv ditt eget kasino, laget i Unreal Engine 5.9. Alle penger i spillet er lekepenger.

**En kveld:** kjøp spill og sett dem på gulvet, velg husets fordel, behold nok i kassen til gevinster, åpne dørene og gjør opp. Målet er å gå fra kjelleren til å eie hele bygget.

| Tast | Gjør |
| --- | --- |
| Venstreklikk | Plasserer, eller velger en ting for å flytte og selge |
| Høyreklikk eller Esc | Avbryter |
| 1 til 4 | Velger hva du vil kjøpe. Når det er åpent, setter 1 til 3 farten |
| Mellomrom | Pause når det er åpent |
| Hjul | Zoomer |
| M | Lyd av og på |
| Esc | Meny |

## Slik henger det sammen

- `Source/Kasinospill/Kjerne` er reglene, i ren C++ uten Unreal. Priser og innsatser står i `Data` og `Lokaldata` i `Kasino.cpp`.
- `Lokalet` bygger rommet, spillene og gjestene av former fra `Former`. Det finnes ingen modellfiler.
- `Spiller` er mus, taster og kamera. `Grensesnitt` er panelene. `Lyd` lager lydene.
- `Tekst.h` har all tekst i spillet.

## Bygge

1. Bygg `KasinospillEditor Win64 Development`.
2. Kjør `Verktoy/bygg_innhold.py` i Unreal én gang. Den lager materialene og det tomme kartet. Kommandoen står øverst i filen.
3. Pakk med `RunUAT BuildCookRun`.

Reglene testes med `Tester/kjerne_test.cpp`, og hele spillet med `-Selvtest -Bildemappe=<full sti>`. Kommandoene står øverst i filene.

Skriftene er Inter og Newsreader, begge under SIL Open Font License.
