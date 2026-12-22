// All tekst spilleren ser i spillet, samlet slik at språket er lett å bytte.
#pragma once

#include "CoreMinimal.h"

namespace tekst
{
inline const TCHAR* const Navn[] = {TEXT("Spilleautomat"), TEXT("Blackjackbord"), TEXT("Rulettbord"), TEXT("Bar")};
inline const TCHAR* const Flertall[] = {TEXT("Automater"), TEXT("Blackjack"), TEXT("Rulett"), TEXT("Bar")};
inline const TCHAR* const Om[] = {
	TEXT("1 plass. Små innsatser, trygg start."),
	TEXT("3 plasser. Jevn inntekt."),
	TEXT("4 plasser. Store penger inn og ut."),
	TEXT("Selger drikke og holder gjestene i godt humør.")};
inline const TCHAR* const Lokaler[] = {TEXT("Kjelleren"), TEXT("Klubben"), TEXT("Palasset")};

inline constexpr TCHAR Kasse[] = TEXT("Kasse");
inline constexpr TCHAR Kveld[] = TEXT("Kveld %d");
inline constexpr TCHAR Omdomme[] = TEXT("Omdømme");
inline constexpr TCHAR Gjester[] = TEXT("Gjester");
inline constexpr TCHAR Ventet[] = TEXT("ca. %d i kveld");
inline constexpr TCHAR Inne[] = TEXT("%d inne nå");
inline constexpr TCHAR Lan[] = TEXT("Gjeld %s");

inline constexpr TCHAR Oddstittel[] = TEXT("Husets fordel");
inline constexpr TCHAR Oddsforklaring[] = TEXT("Høyt tall gir mer per gjest, men færre kommer og de går fortere.");
inline const TCHAR* const Oddsdom[] = {TEXT("Gavmildt"), TEXT("Rimelig"), TEXT("Stivt"), TEXT("Røverpris")};
inline constexpr TCHAR Kassetittel[] = TEXT("Er kassen stor nok?");
inline const TCHAR* const Kassedom[] = {TEXT("Trygt"), TEXT("Litt tynt"), TEXT("Farlig")};
inline constexpr TCHAR Kasserad[] = TEXT("Ha minst %s igjen til gevinster og regninger.");
inline constexpr TCHAR Regninger[] = TEXT("Lønn og husleie i kveld: %s");
inline constexpr TCHAR Aapne[] = TEXT("Åpne dørene");
inline constexpr TCHAR TrengerSpill[] = TEXT("Kjøp et spill først");

inline constexpr TCHAR Reklame[] = TEXT("Reklame");
inline constexpr TCHAR OmReklame[] = TEXT("40 % flere gjester i kveld.");
inline constexpr TCHAR Bestilt[] = TEXT("Bestilt");
inline constexpr TCHAR Utvid[] = TEXT("Flytt til %s");
inline constexpr TCHAR OmUtvid[] = TEXT("Større lokale, flere gjester og høyere husleie.");
inline constexpr TCHAR Bygg[] = TEXT("Kjøp hele bygget");
inline constexpr TCHAR OmBygg[] = TEXT("Målet i spillet. Aldri mer husleie.");
inline constexpr TCHAR Eier[] = TEXT("Du eier bygget");

inline constexpr TCHAR HintPlasser[] = TEXT("Klikk på gulvet for å plassere. Høyreklikk for å avbryte.");
inline constexpr TCHAR HintStart[] = TEXT("Velg noe å kjøpe nederst, og sett det på gulvet.");
inline constexpr TCHAR HintKlar[] = TEXT("Kjøp mer, eller åpne dørene når du er klar. Klikk på en ting for å flytte eller selge den.");
inline constexpr TCHAR Flytt[] = TEXT("Flytt");
inline constexpr TCHAR Selg[] = TEXT("Selg for %s");
inline constexpr TCHAR Avbryt[] = TEXT("Avbryt");
inline constexpr TCHAR IkkeRaad[] = TEXT("Du har ikke råd til dette.");
inline constexpr TCHAR IkkePlass[] = TEXT("Her er det ikke plass. Raden foran må også være fri.");
inline constexpr TCHAR Stenger[] = TEXT("Da kommer ikke gjestene frem.");
inline constexpr TCHAR ForLite[] = TEXT("Du trenger %s.");

inline constexpr TCHAR KveldenNaa[] = TEXT("Kvelden så langt");
inline constexpr TCHAR Stengt[] = TEXT("Dørene er stengt. De siste går hjem.");
inline constexpr TCHAR StorGevinst[] = TEXT("Storgevinst! En gjest vant %s.");
inline constexpr TCHAR Laanet[] = TEXT("Kassen ble tom! Banken lånte deg %s. Går du tom igjen, er du konkurs.");

inline constexpr TCHAR Oppgjor[] = TEXT("Oppgjør etter kveld %d");
inline constexpr TCHAR Lonn[] = TEXT("Lønn");
inline constexpr TCHAR Husleie[] = TEXT("Husleie");
inline constexpr TCHAR Avdrag[] = TEXT("Avdrag på lånet");
inline constexpr TCHAR Resultat[] = TEXT("Resultat");
inline constexpr TCHAR Gjestelinje[] = TEXT("%d gjester. %d gikk fornøyde, %d gikk sure og %d fant ingen plass.");
inline constexpr TCHAR Omdommelinje[] = TEXT("Omdømme %d → %d");
inline constexpr TCHAR RadPlass[] = TEXT("Flere gikk fordi alt var opptatt. Du trenger flere spill.");
inline constexpr TCHAR RadSur[] = TEXT("Mange gikk sure. Prøv lavere husfordel, eller en bar i nærheten.");
inline constexpr TCHAR RadFaa[] = TEXT("Du har ledige plasser. Reklame eller lavere husfordel gir flere gjester.");
inline constexpr TCHAR RadUflaks[] = TEXT("Gjestene hadde flaks i kveld. Over tid vinner huset.");
inline constexpr TCHAR RadBra[] = TEXT("God kveld! Bruk litt av overskuddet på noe nytt.");
inline constexpr TCHAR Neste[] = TEXT("Neste kveld");

inline constexpr TCHAR Konkurs[] = TEXT("Kassen er tom");
inline constexpr TCHAR OmKonkurs[] = TEXT("Du klarte ikke å betale det du skyldte, og banken låner deg ikke mer. Prøv kvelden på nytt, og behold litt mer i kassen.");
inline constexpr TCHAR Prov[] = TEXT("Prøv kvelden på nytt");
inline constexpr TCHAR Nytt[] = TEXT("Nytt spill");

inline constexpr TCHAR Velkommen[] = TEXT("Ditt eget kasino");
inline const TCHAR* const Regler[] = {
	TEXT("Kjøp spill og sett dem på gulvet."),
	TEXT("La det ligge nok igjen i kassen. Gevinstene betales derfra."),
	TEXT("Åpne dørene, og se om huset vinner.")};
inline constexpr TCHAR Maal[] = TEXT("Du starter i en kjeller. Målet er å eie hele bygget.");
inline constexpr TCHAR Start[] = TEXT("Sett i gang");
inline constexpr TCHAR Fortsett[] = TEXT("Fortsett");
inline constexpr TCHAR Meny[] = TEXT("Pause");
inline constexpr TCHAR LydPaa[] = TEXT("Lyd: på");
inline constexpr TCHAR LydAv[] = TEXT("Lyd: av");
inline constexpr TCHAR Avslutt[] = TEXT("Avslutt");
inline constexpr TCHAR OmMeny[] = TEXT("Spillet lagres før hver kveld.");
inline constexpr TCHAR Seier[] = TEXT("Bygget er ditt!");
inline constexpr TCHAR OmSeier[] = TEXT("Du startet i kjelleren og eier nå hele kasinoet. Det tok %d kvelder. Du kan spille videre så lenge du vil.");

/** 12500 blir «12 500 kr». Mellomrommene deler aldri linjen. */
inline FString Kr(int64 Belop, bool bFortegn = false)
{
	FString Tall = FString::Printf(TEXT("%lld"), FMath::Abs(Belop));
	for (int32 I = Tall.Len() - 3; I > 0; I -= 3) Tall.InsertAt(I, TEXT("\u00A0"));
	return (Belop < 0 ? TEXT("−") : bFortegn && Belop > 0 ? TEXT("+") : TEXT("")) + Tall + TEXT("\u00A0kr");
}
}
