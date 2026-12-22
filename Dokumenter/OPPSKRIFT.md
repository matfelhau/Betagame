# Pasientspillet: felles oppskrift for alle team

Et øvingsspill i Unreal Engine 5.9 for en **førsteårs sykepleierstudent**. Spilleren går inn til én pasient, ser, spør, måler, vurderer, handler, gir ISBAR-rapport og får en forklarende tilbakemelding. All spilltekst er på norsk bokmål. Avdeling 1 er sykehjemmet *Solbakken* (oppdiktet). Sengepost, akuttmottak og hjemmesykepleie vises som «kommer senere».

## Faste prinsipper
- **Faglig riktighet går foran alt.** Hver faglig påstand har en kilde (helst norsk: Helsedirektoratet, FHI, Norsk legemiddelhåndbok, NEL, VAR, Sykepleien, NKT/kommunale USHT). Er noe usikkert, utelat det.
- Sykepleier **observerer, vurderer og varsler. Legen stiller diagnosen** og forordner. Alternativene heter «Hva mistenker du?», aldri «diagnose». Legemidler gis bare etter forordning eller lokal prosedyre.
- Forklar fagord, forkortelser og normalverdier første gang de møtes (ordlisten).
- Øving er standard, uten klokke som stresser. Hint er skjult bak en liten knapp og kommer i to trinn. Ikke marker riktige valg på forhånd (Mathias, 2026-12-22).
- Kilder vises ikke i spillet (Mathias, 2026-12-22). `kilde`-feltene brukes bare til å kontrollere innholdet.
- Ingen straff for å spørre mye. Alvorlige feil forklares, ikke hånes.
- Pasienten er et menneske: respektfull, troverdig muntlig tale, aldri en vits om demens.
- Oppdiktede personer. Ingen ekte navn på institusjoner i pasientene.
- Skriv korte, vanlige setninger. Ingen tankestrek, ingen piler.

## Tre pasienter i første versjon
| id | pasient | tilstand (legen konkluderer) | særlig læring |
|---|---|---|---|
| `arvid` | Arvid Nilsen, 82, mann, rom 4 | Urinveisinfeksjon med delir. RF 20, SpO2 96 luft, BT 128/74, puls 96, ny forvirring, temp 38,2 = NEWS2 5 | Ny forvirring, NEWS2, pårørende som kilde, urinstiks alene er ikke nok hos eldre |
| `solveig` | Solveig Berg, 79, kvinne, rom 7 | Dehydrering (væskemangel) etter dager med løs mage, bruker vanndrivende | Drikkeliste, hud og slimhinner, svimmel ved oppreising, falltrygghet |
| `leif` | Leif Haugen, 74, mann, rom 2 | Lavt blodsukker (føling) hos insulinbruker som spiste lite. Våken og kan svelge | Mål blodsukker tidlig ved akutt endring, raskt sukker, mål på nytt etter 15 min, så langsomme karbohydrater |

## Mapper og eierskap (bare eieren endrer)
- `Dokumenter/FAG.md`, `Content/Kasus/ordliste.json`, `Content/Kasus/kilder.json`: Team Fag
- `Content/Kasus/arvid.json`, `solveig.json`, `leif.json`: Team Pasienter
- `Source/`, `Config/`, `*.uproject`, `Tester/`: Team Spill
- `Verktoy/`, `Content/Rom`, `Content/Pasienter`: Team Grafikk (leder)

## Pasientfil (UTF-8 JSON)
Alle `id` er små bokstaver, tall og understrek. Alle `kilde`-felt er id-er i `kilder.json`.
```
{ "id","avdeling":"sykehjem","rom":"4","modell":"arvid",
  "pasient":{"navn","alder":82,"kjonn":"mann","vanlig":"slik er pasienten til vanlig",
             "diagnoser":[..],"medisiner":[{"navn","hvorfor"}],"allergier":"..."},
  "start":{"kl":"08:10","rapport":"fra nattevakten"},
  "ser":[{"id","sted":"ansikt|hud|pust|hender|nattbord|rom","tekst","funn":["id"]}],
  "apning":"pasientens første replikk",
  "sporsmal":[{"id","gruppe":"orientering|plager|smerte|vaeske|vannlating|mat|medisiner|annet","hvem":"pasient|parorende|kollega",
               "tekst","svar","sceneanvisning"(valgfri),"uttrykk":"rolig|urolig|smerte|sliten|forvirret|glad",
               "funn":["id"],"krever":["sporsmal-id"](valgfri),"min":1,
               "god":true|false,"hvorfor":"kort om hvorfor spørsmålet er godt/ledende"(valgfri)}],
  "malinger":[{"id":"rf|spo2|oksygen|bt|puls|bevissthet|temp|blodsukker|vekt|urinstiks|kapillaerfylling|hudturgor|bladder","visning":"96","enhet":"per min",
               "verdi":96 (bt: systolisk + "dia"; bevissthet: "A|C|V|P|U"; oksygen: "luft|oksygen"),
               "slik":"hvordan man måler riktig, én til to setninger","tolkning":"hva tallet sier hos denne pasienten","funn":["id"],"min":2}],
  "funn":[{"id","tekst","viktig":true,"abcde":"A|B|C|D|E","hvorfor","kilde":"id"}],
  "vurdering":{"mistanke":[{"id","tekst","riktig":true|false,"hvorfor"}]  (4 stk, én riktig),
               "hast":[{"id":"naa|time|dag","tekst","riktig","hvorfor"}],
               "taler_for":["funn-id"], "taler_mot":[{"funn":"id","hva":"hvilken annen forklaring det svekker"}]},
  "tiltak":[{"id","tekst","type":"viktig|nyttig|unodig|skadelig","hvorfor","kilde","min":5,
             "krever_maling":["id"](valgfri),"forst":true (hvis det må komme før andre),
             "gir_tilstand":"id"(valgfri)}],
  "tilstander":[{"id","tekst":"hva som skjer","replikk","uttrykk","malinger":{"puls":{"verdi":..,"visning":".."}}}],
  "isbar":{"I":[{"tekst","riktig","hvorfor"}],"S":[..],"B":[..],"A":[..],"R":[..]}   (3 valg per bokstav, én riktig),
  "legen":"hva legen svarer og konkluderer med etter rapporten",
  "tilbakemelding":{"tittel_godt","tittel_ok","tittel_svakt","forklaring":"hva som skjedde i kroppen, enkelt","husk":["3 punkter"],"kilder":["id"]},
  "hint":[{"fase":"se|snakk|mal|vurder|tiltak|isbar","tekst","mangler":["funn-id"]}] }
```
`ordliste.json`: `[{"ord":"delir","ogsa":["akutt forvirring"],"forklaring","normalt"(valgfri),"kilde"}]`
`kilder.json`: `[{"id","tittel","utgiver","url","hentet":"2026-12-22"}]`

## Spillflyt
Avdelingsvalg, pasientvalg, rommet (rapport, journal, se på pasienten), samtale med spørsmål, målinger med NEWS2 der spilleren selv setter poengene i øving, vurdering (mistanke og hast), tiltak, ISBAR, legens svar, tilbakemelding. Man kan gå fritt mellom samtale, målinger og tiltak til man ringer legen. Tid i spillet går bare når man gjør noe (`min`).

NEWS2-poeng regnes i koden (skala 1): RF ≤8:3, 9–11:1, 12–20:0, 21–24:2, ≥25:3. SpO2 ≤91:3, 92–93:2, 94–95:1, ≥96:0. Oksygen: 2, luft: 0. Systolisk ≤90:3, 91–100:2, 101–110:1, 111–219:0, ≥220:3. Puls ≤40:3, 41–50:1, 51–90:0, 91–110:1, 111–130:2, ≥131:3. Bevissthet A:0, C/V/P/U:3. Temp ≤35,0:3, 35,1–36,0:1, 36,1–38,0:0, 38,1–39,0:1, ≥39,1:2.

## Utseende
Papir #FAF7F0, blekk #1D2B28, dempet #5D6B66, mørk grønn #12312B, valgt/hovedknapp #1F6B58, sandknapp #ECE7DA, strek #DDD6C6, lys grønn #E4ECE6, feil #A5432F. NEWS-farger 0–3: #E4ECE6 #F6E39B #F3B76B #DD6B5A. Inter til grensesnitt, News (Newsreader) til det pasienten sier. Pasienten skal alltid være synlig til venstre for midten; panelene ligger nederst til venstre og til høyre.
