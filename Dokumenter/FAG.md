# Faglig grunnlag for Pasientspillet

Hentet 22.12.2026. Kilde-id i `kode` viser til `Content/Kasus/kilder.json`. **[V]** betyr egen vurdering uten direkte kilde: den kan styre spillet, men skal ikke vises som et kildebelagt faktum. Kildene er lest gjennom et verktøy som gjengir innholdet, så ordrette sitater må kontrolleres mot nettsiden før de brukes. En sykepleier eller faglærer bør lese pasientene før spillet brukes i undervisning.

## 0. Avvik fra oppskriften. Les dette først

1. **NEWS2-grensene stemmer.** Alle er kontrollert, også at C, V, P og U gir 3 poeng. `hdir_news2_tabell` `kb_news2_kort`
2. **Arvid får 5 poeng, riktig regnet.** RF 0, SpO2 0, luft 0, BT 0, puls 1, ny forvirring 3, temp 1. Men 5 poeng og mulig infeksjon betyr «vurder sepsis umiddelbart». **Riktig hast er `naa`, ikke `dag`.** `hdir_news2_tabell`
3. **«Mål på nytt etter 15 min» er ikke det den kommunale fagprosedyren sier.** Den sier **5 til 10 minutter** (`ah_fagprosedyre_diabetes`). Helsenorge sier 10 til 15 minutter når følingen kommer kort tid etter insulin (`helsenorge_foling`). Skriv «etter omtrent 10 minutter, og følg stedets prosedyre». Godta 5 til 15.
4. **Mat etterpå har en betingelse.** Gi mat, for eksempel en brødskive, hvis det er mer enn 30 minutter til neste måltid. `ah_fagprosedyre_diabetes`
5. **Arvid trenger mer enn forvirring.** Han må ha nye plager fra urinveiene. Forvirring og positiv urinstiks alene er ikke nok. `asp_urinprove` `hdir_uvi_sykehjem`
6. **Feber hos mann er ikke en enkel blærekatarr.** Legen må vurdere om infeksjonen har nådd nyrer eller prostata. `hdir_uvi`

### Dette lot seg ikke bekrefte
- Helsedirektoratets eget generelle NEWS2-kort kunne ikke åpnes. Poengene er bekreftet i deres antibiotikatabell, responsen i kort fra Kompetansebroen og Grimstad.
- Ingen norsk kilde ble funnet som sier at **vanndrivende** skal pauses ved diaré. Skriv bare at legen må vurdere det.
- Ingen åpnet kilde sier hvor hudturgor bør måles hos eldre. Ikke skriv at brystbenet er «riktig sted».
- Ingen åpnet kilde gir en egen normaltemperatur for eldre. Ikke oppgi en.
- Ingen åpnet kilde gir et daglig drikkemål for sykehjemspasienter. Ikke oppgi milliliter som krav.
- Hvem som kan gi glukagon i en kommune, følger av ordinering og lokal prosedyre.

## 1. Normalverdier og NEWS2

| Måling | Vanlig hos voksne | 0 poeng i NEWS2 | Merk hos eldre |
|---|---|---|---|
| Respirasjonsfrekvens | 12 til 20 | 12 til 20 | Tell 30 sek og gang med 2. Tell et helt minutt hvis uregelmessig, under 12 eller over 20 |
| SpO2 | 95 til 99 % | 96 % eller mer | Kalde fingre, neglelakk og bevegelse gir feil |
| Blodtrykk | 100/60 til 140/90 | systolisk 111 til 219 | Sammenlign med det vanlige. «0 poeng» er ikke det samme som normalt |
| Puls | 55 til 90 | 51 til 90 | Kjenn om den er jevn. Tell et minutt hvis uregelmessig eller over 100 |
| Temperatur | 36,4 til 37,5 | 36,1 til 38,0 | Feber kan mangle ved alvorlig infeksjon |
| Kapillærfylling | ca. 2 til 3 sek | teller ikke | Trykk i 5 sek. Over 3 er for lenge. Kulde påvirker |
| Blodsukker fastende | 4 til 7 mmol/L | teller ikke | Legen kan sette egne mål ved diabetes |

Kilde: `grimstad_klinobs`, NEWS2-kolonnen `hdir_news2_tabell`. Poeng for temperatur starter på 38,1, så 37,9 kan være en viktig endring selv om den gir 0 poeng **[V]**.

**Poeng**

| | 3 | 2 | 1 | 0 | 1 | 2 | 3 |
|---|---|---|---|---|---|---|---|
| RF | ≤8 | | 9–11 | 12–20 | | 21–24 | ≥25 |
| SpO2, skala 1 | ≤91 | 92–93 | 94–95 | ≥96 | | | |
| Tilført oksygen | | ja | | nei | | | |
| Systolisk BT | ≤90 | 91–100 | 101–110 | 111–219 | | | ≥220 |
| Puls | ≤40 | | 41–50 | 51–90 | 91–110 | 111–130 | ≥131 |
| Bevissthet | | | | A | | | C, V, P, U |
| Temperatur | ≤35,0 | | 35,1–36,0 | 36,1–38,0 | 38,1–39,0 | ≥39,1 | |

- Skala 2 for SpO2 brukes bare når lege har dokumentert det. `hdir_news2_tabell`
- C betyr **ny** forvirring. Er du usikker på om den er ny, regn den som ny. `si_news2`
- Bare det systoliske tallet gir poeng. `kristiansand_news2`
- Blodsukker, smerte, urinmengde og hudfarge gir ingen poeng. Pasienten kan være alvorlig syk med lav sum. `hdir_news2_tabell` `kb_news2_kort`
- Bruk målingene i ro til NEWS2, ikke dem fra stående blodtrykkstest. **[V]**

**Respons i kommunen** (`grimstad_isbar`, `kb_abcde_brett`, `grimstad_kurve`)

| Sum | Ny måling | Hva sykepleier gjør |
|---|---|---|
| 0 | minst hver 12. time | Vanlig oppfølging. Ring ved bekymring |
| 1 til 4 | minst hver 4. til 6. time | Vurder tiltak og om lege skal kontaktes |
| 3 i én måling | minst hver time | Kontakt lege for vurdering |
| 5 til 6 | minst hver time | Kontakt lege **umiddelbart**, eventuelt 113. Tenk sepsis |
| 7 eller mer | hele tiden | Kontakt lege umiddelbart, eventuelt 113. Bli hos pasienten |

- Er du bekymret, kontakter du lege uansett sum. `kristiansand_news2`
- Sammenlign med pasientens vanlige NEWS, og med avklaringer om behandlingsnivå. `kristiansand_fagdag`
- Ved mistanke om sepsis bør pasienten legges inn umiddelbart. `hdir_sepsis`
- qSOFA er rask pust (22 eller mer), systolisk 100 eller lavere og endret mental tilstand. To tegn eller flere: lege umiddelbart. Kildene skriver grensene litt ulikt. Arvid har ett tegn. Ett tegn utelukker ikke sepsis. `grimstad_sepsis`
- Legevakt har nummer 116 117, akutt fare for liv 113. `grimstad_klinobs`

## 2. ABCDE og ISBAR

| | Se etter | Kan gjøres |
|---|---|---|
| A luftveier | Snakker pasienten? Snorking, fremmedlegeme | Hakeløft, sideleie, fjern det som sperrer |
| B pust | Frekvens, dybde, strev, lyd, blå lepper, SpO2 | Hev overkroppen, ro, veiledning |
| C sirkulasjon | Hudfarge, kaldsvette, puls, BT, kapillærfylling, inn og ut av væske | Legg ned, hev bena, tilby drikke hvis pasienten er trygt våken |
| D bevissthet | ACVPU, ny forvirring, tegn på slag, **blodsukker** | Trygge luftveier, behandle lavt blodsukker |
| E resten | Temperatur, hud, sår, smerte, mage, urin, kateter | Etter funn |

Kilde: `kb_abcde_brett` `grimstad_klinobs`. Mål alltid blodsukker ved endret bevissthet. Finn og behandle det farligste før du går videre. Start på nytt når noe endrer seg.

**Hjerneslag:** Be pasienten prate, smile og løfte begge armene. Går ikke dette, ring 113. `grimstad_isbar`

**Oksygen** er et legemiddel og ordineres av lege. I alvorlig akutt situasjon kan sykepleier starte mens legen kontaktes, etter lokale rutiner. `grimstad_klinobs`

**ISBAR** (`kb_abcde_brett` `grimstad_isbar`)
- **I:** navn, funksjon, arbeidssted. Pasientens navn og fødselsdato.
- **S:** hvorfor du ringer. Si straks at det haster hvis det gjør det.
- **B:** relevante sykdommer, medisiner, allergier, hvordan pasienten er til vanlig, siste døgn.
- **A:** funn etter ABCDE, NEWS2 og hva du er bekymret for.
- **R:** hva du ønsker, hva du har gjort. Avtal ny måling og når du ringer igjen. Gjenta beskjeden.

Riktig svar i spillet bør ha tall, endring fra vanlig og en tydelig bestilling. Feil svar bør være uklare, ikke dumme. **[V]**

## 3A. Arvid: urinveisinfeksjon med delir

**Typisk hos eldre**
- Fra urinveiene: svie, hyppig vannlating, sterk trang, ny lekkasje, smerte over blæren. `asp_urinprove`
- Opp mot nyrene: feber, smerte i siden. Omtrent én av tre eldre har ikke feber. Rask puls og plutselig forvirring forekommer. `nhi_pyelonefritt`
- Delir: starter på timer til dager, svinger, svekker oppmerksomheten. Kan være stille og døsig, og blir da ofte oversett. `tidsskriftet_delir`

**Urinstiks: nyttig eller misvisende?**
- Prøve tas bare ved mistanke om urinveisinfeksjon, ikke fast ved uro eller lukt. `asp_urinprove` `sykepleien_antibiotika`
- Verken strimmel eller dyrkning kan skille infeksjon fra bakterier uten sykdom. `asp_urinprove`
- Opptil 50 % av kvinner på sykehjem har bakterier uten å være syke. Tallet gjelder kvinner: ikke bruk det om Arvid. `hdir_uvi_sykehjem`
- Dette kalles asymptomatisk bakteriuri og skal ikke behandles med antibiotika. `hdir_uvi_sykehjem` `hdir_abu`
- Et negativt svar er mer til å stole på enn et positivt, men er ikke sikkert (negativ prediktiv verdi 83 % i snitt). `sykepleien_urinstiks`
- Når pasienten **har** symptomer: ta strimmel (ikke ved kateter), snakk med lege, og ta dyrkning **før** antibiotika. `asp_lommekort` `hdir_uvi_sykehjem`

**Kildene er litt uenige om forvirring.** Sjekklisten fra Antibiotikasenteret sier at forvirring hos skrøpelige eldre oftest har andre årsaker. Lommekortet deres regner likevel delir som et generelt infeksjonstegn. Trygg formulering: «Delir må utredes. Det beviser ikke urinveisinfeksjon.» `asp_urinprove` `asp_lommekort`

**Delirverktøy**
- 4AT: årvåkenhet (0/4), alder, fødselsdato, sted og år (0/1/2), måneder baklengs (0/1/2), akutt endring (0/4). 4 eller mer: mulig delir og/eller kognitiv svikt. 1 til 3: mulig kognitiv svikt. Ikke en diagnose. `fourat_norsk`
- Endringen må være oppstått siste to uker og fortsatt være der siste døgn. Pårørende eller personale må spørres. `fourat_norsk`
- CAM tar 5 til 10 minutter og krever opplæring. Helsedirektoratet anbefaler CAM og 4AT for å finne delir på sykehjem, ikke for å skille det fra demens. `sykepleien_delir`
- Mistanke om delir behandles som delir til det er avkreftet. `nsf_delir` `ah_delir`

**Sykepleier gjør uten ordinering**
- NEWS2, blodsukker, 4AT. Se etter smerte, full blære, forstoppelse, lite drikke, nye medisiner. `ah_delir` `asp_lommekort`
- Rolig rom, én fast person, briller, høreapparat, klokke, pårørende til stede, drikke, trygghet mot fall. `ah_delir` `tidsskriftet_delir`
- Urinprøve når symptomene tilsier det, etter lokal rutine.

**Lege nå**
- NEWS2 5 eller mer, eller 3 i én måling. To eller flere qSOFA-tegn. Mistanke om sepsis.
- 113: tegn på hjerneslag, vekkes ikke, alvorlig pustebesvær. `kb_abcde_brett` `grimstad_klinobs`
- Antibiotika, febernedsettende og beroligende er legens avgjørelse. Mål temperatur før paracetamol. `kristiansand_news2`

**Vanlige feil:** tro at det er demensen, stole på urinstiks alene, glemme blodsukker og full blære, gi beroligende i stedet for å finne årsaken, vente til neste dag. Benzodiazepiner kan forverre delir. `tidsskriftet_delir`

| Ligner på | Skiller seg ved |
|---|---|
| Demens | Kommer langsomt, bevisstheten er normal `sykepleien_delir` |
| Lavt blodsukker | Måles på et minutt, under 4,0 |
| Hjerneslag | Skjevt ansikt, lammet arm, talevansker, plutselig start |
| Full blære | Liten eller ingen vannlating, smerte nederst i magen, blæreskanner **[V]** |
| Lungebetennelse | Hoste, rask pust, lavere SpO2 **[V]** |
| Bakterier uten sykdom | Ingen nye plager fra urinveiene |

Legens svar: «mest sannsynlig urinveisinfeksjon som har utløst delir», med vurdering av sepsis og innleggelse. Legen kan ikke være helt sikker på telefon. **[V]**

## 3B. Solveig: væskemangel med vanndrivende

**Typisk hos eldre**
- Eldre kjenner mindre tørste. Svimmelhet, svakhet, lavt blodtrykk, økt forvirring og fall er vanlige følger. `nhi_dehydrering_eldre`
- Mindre og mørkere urin, tørre slimhinner, vekttap, nedsatt hudturgor. `sundhed_dehydrering`
- Vekttap under 5 % er lett, 5 til 10 % moderat, over 10 % alvorlig. `sundhed_dehydrering`
- Pulsen stiger først. **Blodtrykket kan være normalt lenge.** `nlh_vaesketap`
- Enkelttegn er usikre hos eldre. Se flere sammen. Tørr munn kan komme av medisiner. `pmc_dehydrering`
- Nedsatt hudturgor kan også komme av alder. Bruk det som støtte, aldri som bevis. **[V]**
- Blodprøver må bekrefte type og alvor. `nlh_vaesketap`

**Vanndrivende:** Gir mer urin og kan gi væskemangel, lavt blodtrykk, svimmelhet ved oppreising og ubalanse i salter, særlig hos eldre. Alvorlig dehydrering er en kontraindikasjon for hydroklortiazid. Dehydrering kan skade nyrene. `nhi_vanndrivende` `nlh_hydroklortiazid` `nhi_akutt_nyre`

Å stoppe eller endre en medisin er en ordinering, altså **legens avgjørelse**. `hdir_legemiddel_def` Riktig handling: ring legen før neste dose og spør. «Jeg dropper tabletten på egen hånd» er feil. «Jeg gir den som vanlig uten å si fra» er også feil. **[V]**

**Blodtrykk liggende og stående** (`sshf_ortostatisk`, `cdc_ortostatisk`)
1. La pasienten ligge i ro. Sykehusprosedyren sier 10 minutter, CDC sier 5.
2. Mål blodtrykk og puls liggende.
3. Hjelp pasienten opp. Stå tett ved, med seng eller stol bak. **[V]**
4. Mål blodtrykk og puls etter 1 og 3 minutter stående. Spør om svimmelhet.
5. Unormalt: systolisk ned minst 20, eller diastolisk ned minst 10, innen 3 minutter. `nhi_ortostatisk` CDC regner svimmelhet som unormalt også uten så stort fall.
- Avbryt og legg pasienten ned ved uttalt svimmelhet eller nær besvimelse. Ikke reis en pasient som er sløv, svært dårlig eller har lavt blodtrykk liggende. **[V]**
- På Sørlandet sykehus gjøres testen etter legens ordinering. I spillet: «etter lokal rutine». `sshf_ortostatisk`

**Sykepleier gjør uten ordinering**
- NEWS2, vekt, drikkeliste, urin og avføring. Små slurker ofte, tilby drikke gjennom dagen. `nhi_dehydrering_eldre` `nhi_dehydrering_forstehjelp`
- Salt, for eksempel buljong, kan være nyttig ved diaré. `nhi_torste` Spør lege først ved hjertesvikt, nyresvikt eller væskerestriksjon. **[V]**
- Følg til toalettet, ringesnor i nærheten, sitt på sengekanten først. **[V]**
- Ved mulig smittsom diaré: enerom, frakk, hansker, munnbind og håndvask. Håndsprit virker dårligere mot norovirus. `fhi_norovirus` `fhi_norovirus_handbok`

**Lege når?** Samme dag når pasienten er våken, drikker og NEWS2 er lav. **Nå** ved NEWS2 5 eller mer, 3 i én måling, ny forvirring, besvimelse, blod i avføringen, sterke magesmerter, lite eller ingen urin, eller når pasienten ikke får i seg drikke. NEWS2-delen har kilde, resten er **[V]**. Drypp og væske under huden må ordineres.

**Vanlige feil:** vente på tørste, stole på normalt blodtrykk, la pasienten gå alene, presse i store mengder på én gang, gi stoppende middel mot diaré uten lege **[V]**, glemme å si fra om vanndrivende.

| Ligner på | Skiller seg ved |
|---|---|
| Bare medisinbivirkning | Ingen væsketap, svimmel etter ny eller økt dose **[V]** |
| Urinveisinfeksjon | Svie, hyppig trang, feber. Mørk urin alene er ikke nok |
| Lavt blodsukker | Måles |
| Krystallsyke (svimmelhet fra øret) | Snurrer ved hodebevegelser, ikke blodtrykksfall **[V]** |
| Blødning | Svart eller blodig avføring, blek: lege nå **[V]** |
| Hjertesvikt | Vekt **opp**, hevelser, tung pust **[V]** |

## 3C. Leif: føling, våken insulinbruker

**Typisk**
- Lavt er **under 4,0 mmol/L**. `ah_fagprosedyre_diabetes` `grimstad_klinobs` (Et annet ark fra Aldring og helse sier 3,9.)
- Skjelving, svette, blek, sulten, hjertebank, uro, hodepine. Alvorlig: forvirring, sløv, utydelig tale, kramper. `ah_fagprosedyre_diabetes` `helsenorge_foling`
- **Mange eldre får ikke typiske tegn.** `ah_fagprosedyre_diabetes` Enkelte betablokkere kan skjule tegnene. `nhi_hypoglykemi`
- Årsak: for mye insulin i forhold til mat og aktivitet. `nhi_hypoglykemi`

**Handling når pasienten er våken og svelger trygt** (`ah_fagprosedyre_diabetes`)
1. Mål blodsukker med en gang. Rene hender, søl av sukker gir feil tall. **[V]** Får du ikke målt raskt, behandle når du mistenker føling. **[V]**
2. Gi **10 til 15 gram raskt sukker**: ett glass jus eller brus med sukker, to glass melk, 4 til 6 sukkerbiter, eller en halv til én spiseskje honning.
3. Ikke sjokolade først. Fett gjør at sukkeret virker saktere. Ikke lettbrus.
4. Bli hos pasienten. Mål på nytt etter **5 til 10 minutter** (se avvik 3).
5. Fortsatt under 4,0: gi en ny porsjon og mål igjen **[V]**. Ikke gi sukker uten stans til alle plager er borte.
6. Gi brødskive eller annen mat hvis det er over 30 minutter til neste måltid.
7. Finn årsaken, skriv det i journalen og meld fra til legen. Alle episoder skal meldes.

**Sløv, bevisstløs, kramper eller svelger ikke trygt**
- **Aldri mat eller drikke til en bevisstløs pasient.** `ah_lavt_blodsukker` I spillet gjelder dette også når pasienten er for sløv til å svelge trygt. **[V]**
- Frie luftveier, stabilt sideleie, **ring 113** og si at pasienten har diabetes. `ah_lavt_blodsukker`
- Glukagon som sprøyte eller nesespray, etter ordinering eller lokal prosedyre. `helsenorge_foling` `hdir_legemiddel_def`
- Fagprosedyren lar AMK vente til glukagon ikke har virket på 15 minutter. Spillet bruker det tryggeste: ring 113 straks ved bevisstløshet. **[V]**
- Virkningen er kort. Gi drikke og mat når pasienten er våken og svelger. `helsenorge_foling`
- Noen prosedyrer beskriver sukkergelé på slimhinnene ved svelgevansker. `sshf_hypoglykemi` `grimstad_klinobs` Ikke lær dette bort i spillet, førsteårsstudenten kan misforstå. **[V]**

**Lege når?** Rask behandling først, så legen. Nå hvis pasienten ikke blir bedre, faller igjen, eller blir sløv **[V]**. Ellers samme dag, før neste insulindose **[V]**. Dosen er legens avgjørelse: ikke dropp eller endre insulin på egen hånd. Tabletter av typen sulfonylurea kan gi lavt blodsukker som varer rundt et døgn. `ah_fagprosedyre_diabetes`

**Vanlige feil:** ringe lege før sukker er gitt, gi insulin fordi «han har diabetes», brødskive først, gå fra pasienten, ikke måle på nytt, skylde på alder. **NEWS2 måler ikke blodsukker**, så lav sum kan lure deg.

| Ligner på | Skiller seg ved |
|---|---|
| Hjerneslag | Lavt blodsukker kan gi utydelig tale. Mål. Har han slagtegn: ring 113, ikke vent |
| Høyt blodsukker | Tørst, mye urin, utvikler seg saktere, høy måling |
| Delir av infeksjon | Feber eller andre infeksjonstegn, normalt blodsukker |
| Angst | Først når blodsukkeret er målt og normalt **[V]** |
| Hjerteinfarkt | Brystsmerter, tung pust, kaldsvett med normalt blodsukker: 113 **[V]** |

## 4. Påstander som kan brukes

| Påstand | Kilde-id |
|---|---|
| NEWS2-grensene i tabellen over | `hdir_news2_tabell` |
| Ny forvirring gir 3 poeng | `hdir_news2_tabell` |
| Usikker på om forvirringen er ny: regn den som ny | `si_news2` |
| NEWS2 5 eller mer og mulig infeksjon: vurder sepsis umiddelbart | `hdir_news2_tabell` |
| 3 i én måling: kontakt lege, mål minst hver time | `grimstad_isbar` |
| 5 til 6: lege umiddelbart. 7 eller mer: ikke gå fra pasienten | `grimstad_isbar` |
| Lav sum utelukker ikke alvorlig sykdom | `kb_news2_kort` |
| Ring lege når du er bekymret, uansett sum | `kristiansand_news2` |
| Tiltak bygger på nye observasjoner etter ABCDE | `hdir_rask_respons` |
| Mål alltid blodsukker ved endret bevissthet | `grimstad_klinobs` |
| Mistanke om sepsis: innleggelse umiddelbart | `hdir_sepsis` |
| Øretermometer kan overse feber | `fhi_feber` |
| Urinfunn alene er ikke grunn til behandling | `hdir_uvi_sykehjem` |
| Bakterier uten symptomer behandles ikke | `hdir_abu` |
| Strimmel skiller ikke infeksjon fra ufarlige bakterier | `asp_urinprove` |
| Forvirring hos skrøpelige eldre har oftest andre årsaker enn UVI | `asp_urinprove` |
| Dyrkning tas før antibiotika | `hdir_uvi_sykehjem` |
| Én av tre eldre med nyrebekkenbetennelse har ikke feber | `nhi_pyelonefritt` |
| Delir kommer raskt og svinger, demens kommer langsomt | `sykepleien_delir` |
| Delir har ofte flere årsaker samtidig | `sf_delir_sykehjem` |
| Miljøtiltak virker best både for å forebygge og behandle delir | `sf_delir_sykehjem` |
| 4AT 4 eller mer: mulig delir og/eller kognitiv svikt | `fourat_norsk` |
| Pårørende er viktige kilder ved delir | `tidsskriftet_delir` |
| Full blære, forstoppelse, smerte og medisiner kan utløse delir | `ah_delir` |
| Eldre kjenner mindre tørste | `nhi_dehydrering_eldre` |
| Dehydrering øker faren for fall og forvirring | `nhi_dehydrering_eldre` |
| Blodtrykket kan være normalt lenge ved væsketap | `nlh_vaesketap` |
| Flere tegn sammen er sikrere enn ett hos eldre | `pmc_dehydrering` |
| Vanndrivende øker faren for væskemangel og blodtrykksfall hos eldre | `nlh_hydroklortiazid` |
| Eldre tåler blodtrykksfall ved oppreising dårligere | `nlh_eldre` |
| Fall på 20 systolisk eller 10 diastolisk innen 3 min er unormalt | `nhi_ortostatisk` |
| Blodtrykk måles etter 1 og 3 min stående | `sshf_ortostatisk` |
| Å endre en medisin krever rekvireringsrett | `hdir_legemiddel_def` |
| Håndvask framfor sprit ved mulig norovirus | `fhi_norovirus` |
| Lavt blodsukker er under 4,0 mmol/L | `ah_fagprosedyre_diabetes` |
| Mange eldre får ikke typiske tegn på føling | `ah_fagprosedyre_diabetes` |
| 10 til 15 gram raskt sukker til våken pasient | `ah_fagprosedyre_diabetes` |
| Ny vurdering og måling etter 5 til 10 min | `ah_fagprosedyre_diabetes` |
| Måling etter 10 til 15 min når følingen kommer kort etter insulin | `helsenorge_foling` |
| Sjokolade forsinker opptaket av sukker | `ah_fagprosedyre_diabetes` |
| Mat hvis over 30 min til neste måltid | `ah_fagprosedyre_diabetes` |
| Aldri mat eller drikke til bevisstløs, ring 113 | `ah_lavt_blodsukker` |
| Alle episoder dokumenteres og meldes til lege | `ah_fagprosedyre_diabetes` |

Mangler du en kilde her, utelat påstanden eller spør Team Fag. Ikke lån en kilde-id som handler om noe annet.
