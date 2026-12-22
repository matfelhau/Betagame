#include "Marked.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace kjerne
{
namespace
{
constexpr int DagMin = 24 * 60;

struct FSelskapsmal
{
	const char *Ticker, *Navn, *Bransje, *Om;
	double Kurs, Vol, Vekst, Vekt;
	const char* Pluss[4][2];
	const char* Minus[4][2];
};

const FSelskapsmal Maler[] = {
	{"NATT", "Nattlys Kraft", "Energi", "Vannkraft og vindmøller. Tjener mest når strømmen er dyr.", 142, 0.012, 0.0004, 0.24,
	 {{"Nattlys Kraft vinner storkontrakt i Danmark", "Avtalen varer i åtte år og er den største i selskapets historie."},
	  {"Tørr sommer sender strømprisen til værs", "Nattlys Kraft sitter med fulle magasiner og kan selge dyrt."},
	  {"Nattlys Kraft får bygge ny vindpark", "Departementet sa ja etter tre års behandling."},
	  {"Kutter kostnader raskere enn ventet", "Nattlys Kraft sier at sparingen gir full virkning allerede i år."}},
	 {{"Turbinhavari stanser Nattlys Kraft", "Reparasjonen kan ta flere uker, opplyser driftssjefen."},
	  {"Regnet høljer ned og strømprisen faller", "Magasinene renner over, og Nattlys Kraft må selge billig."},
	  {"Nei til ny vindpark", "Nattlys Kraft må skrive av planleggingen som tap."},
	  {"Kommunene vil ha mer i skatt", "Forslaget rammer Nattlys Kraft hardere enn konkurrentene."}}},
	{"FJEL", "Fjellfisk", "Oppdrett", "Røye og laks fra lukkede anlegg i fjellet. Svinger med fiskeprisen.", 58, 0.019, 0.0005, 0.18,
	 {{"Japan vil ha mer fisk fra Fjellfisk", "Kjøperen dobler bestillingen fra nyttår."},
	  {"Fiskeprisen på høyeste nivå på to år", "Fjellfisk har usolgt fisk og tjener godt på oppgangen."},
	  {"Nytt anlegg åpner før tiden", "Fjellfisk kan slakte de første fiskene allerede i høst."},
	  {"Fjellfisk får prisen for beste kvalitet", "Hotellkjeder i tre land har alt tatt kontakt."}},
	 {{"Sykdom i to av anleggene til Fjellfisk", "Mattilsynet krever at all fisken i anleggene slaktes."},
	  {"Fiskeprisen stuper", "For mye fisk i markedet presser Fjellfisk."},
	  {"Rømming fra Fjellfisk", "Flere tusen fisk er på frifot, og bot er varslet."},
	  {"Storkunde bytter ut Fjellfisk", "Kjeden mener prisen er blitt for høy."}}},
	{"TROL", "Trollheim Robotikk", "Teknologi", "Bygger industriroboter. Små kvartaler, store kontrakter.", 215, 0.022, 0.0009, 0.18,
	 {{"Bilfabrikk bestiller 400 roboter fra Trollheim", "Leveringen starter til våren og fyller fabrikken i halvannet år."},
	  {"Trollheim viser robot som kan sy", "Klesprodusenter sto i kø på messen i Hannover."},
	  {"Trollheim henter toppsjef fra konkurrenten", "Hun skal lede satsingen i USA."},
	  {"Patentseier til Trollheim", "Retten ga selskapet medhold på alle punkter."}},
	 {{"Robot fra Trollheim løp løpsk", "Ingen ble skadet, men kunden stanser hele linjen."},
	  {"Trollheim utsetter ny modell", "Programvaren er ikke klar, og kundene må vente til neste år."},
	  {"Grunnleggeren selger seg ned i Trollheim", "Han kaller det en privat sak."},
	  {"Trollheim taper patentsak", "Selskapet må betale erstatning til en konkurrent."}}},
	{"SKYG", "Skygge Data", "Teknologi", "Internett for folk flest. Vokser fort, tjener lite.", 74, 0.030, 0.0012, 0.14,
	 {{"Skygge Data passerer 100 000 kunder", "Veksten er dobbelt så høy som i fjor."},
	  {"Telegigant vurderer bud på Skygge Data", "Partene bekrefter at det er samtaler."},
	  {"Skygge Data kobler på alle skolene i fylket", "Avtalen gir faste inntekter i fem år."},
	  {"Skygge Data tjener penger for første gang", "Overskuddet er lite, men ingen hadde ventet det."}},
	 {{"Skygge Data var nede hele natten", "Kundene fikk verken e-post eller nettsider."},
	  {"Hackere tok kundelisten til Skygge Data", "Politiet etterforsker, og kundene sier opp."},
	  {"Priskrig på internett", "Skygge Data må halvere prisen for å holde på kundene."},
	  {"Skygge Data må hente mer penger", "Nye aksjer selges med stor rabatt."}}},
	{"VINT", "Vinterhavn Rederi", "Shipping", "Fjorten skip mellom Europa og Asia. Følger verdenshandelen.", 96, 0.017, 0.0002, 0.16,
	 {{"Fraktratene opp for femte uke på rad", "Vinterhavn har flere ledige skip enn konkurrentene."},
	  {"Vinterhavn selger gammelt skip med gevinst", "Kjøperen betalte langt over det meglerne ventet."},
	  {"Lang kontrakt til Vinterhavn", "Seks skip er leid ut i fire år."},
	  {"Billigere drivstoff løfter Vinterhavn", "Selskapet sparer millioner hver måned."}},
	 {{"Skip fra Vinterhavn på grunn", "Mannskapet er trygt, men lasten kan være tapt."},
	  {"Havnestreik lammer Vinterhavn", "Fem skip ligger fast, og hver dag koster penger."},
	  {"Fraktratene faller kraftig", "For mange nye skip gir lavere pris for alle."},
	  {"Vinterhavn må bytte motorer", "Nye miljøkrav kommer to år før planen."}}},
	{"BERG", "Bergtatt Spill", "Underholdning", "Lager dataspill. Ett spill i året avgjør alt.", 31, 0.038, 0.0006, 0.10,
	 {{"Nytt spill fra Bergtatt får toppkarakter", "Tre blader kaller det årets beste."},
	  {"Bergtatt selger ut på én helg", "Butikkene ber om nye esker allerede mandag."},
	  {"Hollywood vil filme spillet til Bergtatt", "Selskapet bekrefter at kontrakten er signert."},
	  {"Bergtatt med på ny spillkonsoll", "Spillet følger med i esken til alle kjøpere."}},
	 {{"Bergtatt utsetter julespillet", "Det kommer tidligst i februar, og julesalget ryker."},
	  {"Feil sletter lagrede spill", "Bergtatt må sende ut nye disketter til alle."},
	  {"Sjefsutvikleren forlater Bergtatt", "Han tar med seg fire kolleger."},
	  {"Slakt av nytt spill fra Bergtatt", "Anmelderne kaller det uferdig."}}},
};
constexpr int AntallSelskaper = 6;

const char* MarkedPluss[][2] = {
	{"Sentralbanken setter ned renten", "Billigere lån gir håp om bedre tider for bedriftene."},
	{"Færre ledige enn på ti år", "Folk bruker mer penger, viser ferske tall."},
	{"Rekord på børsen i New York", "Oppgangen smitter over på resten av verden."}};
const char* MarkedMinus[][2] = {
	{"Sentralbanken setter opp renten", "Lån blir dyrere, og bedriftene må spare."},
	{"Kraftig fall på børsene i Asia", "Investorer selger først og spør etterpå."},
	{"Prisene stiger raskere enn ventet", "Økonomer frykter flere rentehopp."}};
const char* Smaanytt[][2] = {
	{"%s bytter logo", "Den nye er nesten lik den gamle, sier de ansatte."},
	{"%s inviterer til åpen dag", "Det blir vafler og omvisning på lørdag."},
	{"%s flytter inn i nytt hovedkontor", "Flyttingen skal ikke påvirke driften."},
	{"%s sponser byens håndballag", "Avtalen gjelder ut sesongen."}};

struct FAvsender { const char* Navn; double Treff; bool Svindler; const char* Hilsen; };
// Treffsikkerheten vises aldri. Spilleren må lære hvem som er til å stole på.
const FAvsender Avsendere[] = {
	{"Rolf Enger", 0.82, false, "Hilsen Rolf\nRegnskap, 3. etasje"},
	{"Klara Moe", 0.64, false, "Klem fra Klara"},
	{"Børsuglen", 0.45, false, "- Børsuglen\nUgler ser i mørket"},
	{"Hurtig Rikdom AS", 0.12, true, "Med vennlig hilsen\nHurtig Rikdom AS"}};

const Oppgradering Oppgraderinger[] = {
	{"Modem 33.6", "Nyhetene kommer tidligere",
	 "Det gamle modemet henter nyhetene 12 minutter etter alle andre. Med dette får du dem etter 2 minutter, før kursen har rukket å flytte seg.", 4500},
	{"16 MB minne", "Ha alle programmer åpne",
	 "Maskinen klarer bare to programmer om gangen. Med mer minne kan du ha grafen, nyhetene og e-posten åpne samtidig.", 3000},
	{"Kursvakt 2.0", "Varsler rett i grafen",
	 "Høyreklikk i grafen og sett et varsel. Kursvakt stopper klokken og sier fra når kursen treffer.", 2500}};

double Klem(double V, double A, double B) { return V < A ? A : V > B ? B : V; }

struct FSkriver
{
	std::vector<uint8_t> D;
	static constexpr bool Leser = false;
	void Raa(void* P, size_t N) { auto* B = static_cast<uint8_t*>(P); D.insert(D.end(), B, B + N); }
};
struct FLeser
{
	const std::vector<uint8_t>& D;
	size_t P = 0;
	bool Feil = false;
	static constexpr bool Leser = true;
	void Raa(void* Ut, size_t N)
	{
		if (Feil || N > D.size() - P) { Feil = true; std::memset(Ut, 0, N); return; }
		std::memcpy(Ut, D.data() + P, N);
		P += N;
	}
};
template <class A, class T> void Tall(A& Ar, T& V) { Ar.Raa(&V, sizeof(T)); }
template <class A> void Tekst(A& Ar, std::string& S)
{
	uint32_t N = static_cast<uint32_t>(S.size());
	Tall(Ar, N);
	if constexpr (A::Leser)
	{
		if (N > Ar.D.size() - Ar.P) { Ar.Feil = true; return; }
		S.resize(N);
	}
	if (N) Ar.Raa(&S[0], N);
}
template <class A, class T, class F> void Liste(A& Ar, std::vector<T>& L, F Fn)
{
	uint32_t N = static_cast<uint32_t>(L.size());
	Tall(Ar, N);
	if constexpr (A::Leser)
	{
		if (N > Ar.D.size() - Ar.P) { Ar.Feil = true; return; }
		L.assign(N, T());
	}
	for (T& E : L) Fn(E);
}
template <class A> void ArkNyhet(A& Ar, Nyhet& N)
{
	Tall(Ar, N.Tid); Tall(Ar, N.Handelsminutt); Tall(Ar, N.Selskap); Tall(Ar, N.Retning);
	Tekst(Ar, N.Tittel); Tekst(Ar, N.Tekst); Tekst(Ar, N.Kilde); Tall(Ar, N.Lest);
}
}

double Tilfeldig::Tall()
{
	S += 0x9E3779B97F4A7C15ull;
	uint64_t Z = S;
	Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ull;
	Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBull;
	Z ^= Z >> 31;
	return static_cast<double>(Z >> 11) * (1.0 / 9007199254740992.0);
}
double Tilfeldig::Normal()
{
	const double U = 1.0 - Tall(), V = Tall();
	return std::sqrt(-2.0 * std::log(U)) * std::cos(6.283185307179586 * V);
}
int Tilfeldig::Heltall(int Antall) { return static_cast<int>(Tall() * Antall); }

const Oppgradering& OppgraderingInfo(EOppgradering O) { return Oppgraderinger[static_cast<int>(O)]; }

// ---------------------------------------------------------------- klokke

bool Marked::Handelsdag() const { return (Naa / DagMin) % 7 < 5; }
bool Marked::Aapent() const
{
	const int M = static_cast<int>(Naa % DagMin);
	return Handelsdag() && M >= AapnerMin && M < StengerMin;
}
std::string Marked::Klokkeslett(int64_t T)
{
	char B[16];
	std::snprintf(B, sizeof B, "%02d.%02d", static_cast<int>(T % DagMin / 60), static_cast<int>(T % 60));
	return B;
}
std::string Marked::Dato(int64_t T, bool MedUkedag)
{
	static const char* Uke[] = {"man", "tir", "ons", "tor", "fre", "lør", "søn"};
	static const char* Mnd[] = {"jan", "feb", "mar", "apr", "mai", "jun", "jul", "aug", "sep", "okt", "nov", "des"};
	const int64_t D = T / DagMin;
	// Dager siden 1970 til sivil dato (Howard Hinnants metode). 10. juni 1996 er dag 9657.
	const int64_t Z = D + 9657 + 719468;
	const int64_t Era = Z / 146097;
	const int64_t Doe = Z - Era * 146097;
	const int64_t Yoe = (Doe - Doe / 1460 + Doe / 36524 - Doe / 146096) / 365;
	const int64_t Doy = Doe - (365 * Yoe + Yoe / 4 - Yoe / 100);
	const int64_t Mp = (5 * Doy + 2) / 153;
	const int Dag = static_cast<int>(Doy - (153 * Mp + 2) / 5 + 1);
	const int M = static_cast<int>(Mp < 10 ? Mp + 3 : Mp - 9);
	char B[40];
	if (MedUkedag) std::snprintf(B, sizeof B, "%s %d. %s", Uke[D % 7], Dag, Mnd[M - 1]);
	else std::snprintf(B, sizeof B, "%d. %s", Dag, Mnd[M - 1]);
	return B;
}
int64_t Marked::KalenderFraHandel(int H)
{
	const int64_t D = H / MinPerDag;
	return (D / 5 * 7 + D % 5) * DagMin + AapnerMin + H % MinPerDag;
}

// ---------------------------------------------------------------- oppstart

void Marked::NyttSpill(uint64_t Fro)
{
	*this = Marked();
	Rng.S = Fro * 7919 + 17;
	Kontanter = StartKontanter;
	for (const FSelskapsmal& M : Maler)
	{
		Instrument I;
		I.Ticker = M.Ticker; I.Navn = M.Navn; I.Bransje = M.Bransje; I.Om = M.Om;
		I.Kurs = I.Verdi = I.Basis = M.Kurs * (0.85 + 0.3 * Rng.Tall());
		I.Vol = M.Vol; I.Vekst = M.Vekst; I.Vekt = M.Vekt;
		Instr.push_back(I);
	}
	Instrument F;
	F.Ticker = "BRED"; F.Navn = "Breddefondet"; F.Bransje = "Fond"; F.Fond = true;
	F.Om = "Eier litt av alle seks selskapene. Kjøp og salg skjer til kursen ved stengetid.";
	Instr.push_back(F);
	Pos.assign(Instr.size(), Posisjon());

	Forhistorie = true;
	Naa = 0;
	while (static_cast<int>(Instr[0].Historikk.size()) < ForhistorieDager * MinPerDag) Minutt();
	// Fram til mandag 2. september kl. 08.55, fem minutter før første åpning.
	while (!Handelsdag() || Naa % DagMin != AapnerMin - 5) Minutt();
	Forhistorie = false;
	Beskjeder.clear();
	// Det som alt er planlagt, blir med inn i spillet slik at første dag ikke er tom.
	for (Nyhet& N : Nyheter) N.Lest = true;

	LagTips();
	SendEpost("Marte Lien", "Velkommen til maskinen",
		"Hei!\n\nMaskinen til onkel er din nå. Han lot 20 000 kroner stå på kontoen og en lapp der det sto: «Ikke stol på alle.»\n\n"
		"Åpne Megleren for å handle. Dra i grafen for å gå bakover i tid, bruk hjulet for å zoome, og høyreklikk for å handle rett i grafen.\n\n"
		"Husleien på 800 kroner trekkes hver fredag.\n\nHilsen Marte");
}

// ---------------------------------------------------------------- tiden går

void Marked::Minutt()
{
	++Naa;
	const int M = static_cast<int>(Naa % DagMin);
	if (M == 7 * 60 && Handelsdag()) PlanleggDag();
	if (M == AapnerMin && Handelsdag()) Aapning();

	for (size_t K = 0; K < Ko.size();)
	{
		if (Ko[K].Tid <= Naa)
		{
			const Hendelse H = Ko[K];
			Ko.erase(Ko.begin() + static_cast<std::ptrdiff_t>(K));
			Utlos(H);
		}
		else ++K;
	}
	if (Aapent())
	{
		KursMinutt();
		if (!Forhistorie) SjekkGrenser();
	}
	if (M == StengerMin && Handelsdag()) Stenging();
}

void Marked::KursMinutt()
{
	double Fondskurs = 0;
	for (Instrument& I : Instr)
	{
		if (I.Fond) continue;
		const double PerMin = 1.0 / MinPerDag;
		const double S = I.Vol * std::sqrt(PerMin);
		I.Verdi *= std::exp(I.Vekst * PerMin + S * 0.75 * Rng.Normal());
		// Kursen jager verdien med en halveringstid på rundt et kvarter.
		const double Gap = std::log(I.Verdi / I.Kurs) + I.Hype;
		I.Kurs *= std::exp(0.045 * Gap + S * 0.45 * Rng.Normal());
		I.Kurs = std::max(I.Kurs, 0.5);
		I.Verdi = std::max(I.Verdi, 0.5);
		I.Historikk.push_back(static_cast<float>(I.Kurs));
		Fondskurs += I.Vekt * I.Kurs / I.Basis;
	}
	for (Instrument& I : Instr)
		if (I.Fond) { I.Kurs = I.Verdi = 100 * Fondskurs; I.Historikk.push_back(static_cast<float>(I.Kurs)); }
}

void Marked::Aapning()
{
	// Nyheter fra kvelden slår inn med et hopp, men ikke hele veien.
	for (Instrument& I : Instr)
		if (!I.Fond) I.Kurs *= std::exp(0.55 * std::log(I.Verdi / I.Kurs));
}

void Marked::Stenging()
{
	for (const Fondsordre& O : Fondsordrer)
	{
		Posisjon& P = Pos[O.Instr];
		const double K = Instr[O.Instr].Kurs;
		if (O.Kjop)
		{
			const int64_t A = static_cast<int64_t>(O.Belop / K);
			Kontanter += O.Belop - A * K;
			if (A > 0)
			{
				P.Snitt = (P.Snitt * P.Antall + A * K) / (P.Antall + A);
				P.Antall += A;
				Handler.push_back({SisteHandelsminutt(), O.Instr, A, K});
			}
		}
		else
		{
			P.Antall -= O.Antall;
			Kontanter += O.Antall * K;
			if (P.Antall == 0) P = Posisjon();
			Handler.push_back({SisteHandelsminutt(), O.Instr, -O.Antall, K});
		}
	}
	if (!Fondsordrer.empty()) Beskjeder.push_back({"Breddefondet", "Fondsordren er gjennomført til dagens sluttkurs."});
	Fondsordrer.clear();

	for (Instrument& I : Instr)
		if (!I.Fond) I.Vekst = Klem(I.Vekst + 0.0004 * Rng.Normal(), -0.003, 0.003);

	if (!Forhistorie && (Naa / DagMin) % 7 == 4)
	{
		Kontanter -= 800;
		if (Kontanter < 0)
			SendEpost("Husverten", "Du mangler penger", "Husleien er trukket, og kontoen er i minus. Selg noe før neste fredag.\n\nHusverten");
	}
}

void Marked::PlanleggDag()
{
	auto Legg = [&](int Type, int Selskap, double Effekt, int64_t T) {
		Hendelse H; H.Tid = T; H.Type = Type; H.Selskap = Selskap; H.Effekt = Effekt; Ko.push_back(H);
	};
	const int64_t Midnatt = Naa - Naa % DagMin;
	for (int I = 0; I < AntallSelskaper; ++I)
	{
		if (!Rng.Sjanse(0.30)) continue;
		// Selskaper med god trend får oftere gode nyheter.
		const double Fortegn = Rng.Sjanse(Klem(0.52 + Instr[I].Vekst * 60, 0.3, 0.7)) ? 1 : -1;
		const double E = Fortegn * (0.04 + Instr[I].Vol * (1.0 + 2.2 * Rng.Tall()));
		Legg(0, I, E, Midnatt + AapnerMin - 90 + Rng.Heltall(MinPerDag + 300));
	}
	if (Rng.Sjanse(0.18)) Legg(1, -1, (Rng.Sjanse(0.55) ? 1 : -1) * (0.02 + 0.025 * Rng.Tall()), Midnatt + AapnerMin + Rng.Heltall(MinPerDag));
	if (Rng.Sjanse(0.35)) Legg(0, Rng.Heltall(AntallSelskaper), 0, Midnatt + AapnerMin + Rng.Heltall(MinPerDag));
	if (!Forhistorie && Rng.Sjanse(0.6)) LagTips();
}

void Marked::Utlos(const Hendelse& H)
{
	switch (H.Type)
	{
	case 0:
		if (H.Effekt != 0) Instr[H.Selskap].Verdi *= std::exp(H.Effekt);
		LagSelskapsnyhet(H.Selskap, H.Effekt, true);
		break;
	case 1:
		for (Instrument& I : Instr)
			if (!I.Fond) I.Verdi *= std::exp(H.Effekt * (0.7 + 0.6 * Rng.Tall()));
		LagMarkedsnyhet(H.Effekt, true);
		break;
	case 2: Leverer(H.N); break;
	case 3: Instr[H.Selskap].Hype = 0; break;
	default: break;
	}
}

void Marked::Leverer(Nyhet N)
{
	N.Tid = Naa;
	Nyheter.push_back(N);
}

void Marked::LagSelskapsnyhet(int I, double Effekt, bool)
{
	Hendelse H;
	H.Type = 2;
	H.N.Selskap = I;
	H.N.Handelsminutt = std::max(0, SisteHandelsminutt());
	H.N.Retning = Effekt > 0 ? 1 : Effekt < 0 ? -1 : 0;
	H.N.Kilde = "Børsavisen";
	if (Effekt == 0)
	{
		const auto& T = Smaanytt[Rng.Heltall(4)];
		char B[160];
		std::snprintf(B, sizeof B, T[0], Instr[I].Navn.c_str());
		H.N.Tittel = B;
		H.N.Tekst = T[1];
	}
	else
	{
		const auto& T = Effekt > 0 ? Maler[I].Pluss[Rng.Heltall(4)] : Maler[I].Minus[Rng.Heltall(4)];
		H.N.Tittel = T[0];
		H.N.Tekst = T[1];
	}
	H.Tid = Naa + (Forhistorie ? 0 : Har(EOppgradering::Modem) ? 2 : 12);
	Ko.push_back(H);
}

void Marked::LagMarkedsnyhet(double Effekt, bool)
{
	Hendelse H;
	H.Type = 2;
	const auto& T = Effekt > 0 ? MarkedPluss[Rng.Heltall(3)] : MarkedMinus[Rng.Heltall(3)];
	H.N.Tittel = T[0];
	H.N.Tekst = T[1];
	H.N.Kilde = "Børsavisen";
	H.N.Retning = Effekt > 0 ? 1 : -1;
	H.N.Handelsminutt = std::max(0, SisteHandelsminutt());
	H.Tid = Naa + (Forhistorie ? 0 : Har(EOppgradering::Modem) ? 2 : 12);
	Ko.push_back(H);
}

void Marked::LagTips()
{
	const FAvsender& A = Avsendere[Rng.Heltall(4)];
	const int I = Rng.Heltall(AntallSelskaper);
	const std::string& Navn = Instr[I].Navn;
	const bool Opp = A.Svindler || Rng.Sjanse(0.55);
	const bool Sant = Rng.Sjanse(A.Treff);
	const int64_t Naar = Naa - Naa % DagMin + DagMin * (1 + Rng.Heltall(2)) + AapnerMin + Rng.Heltall(MinPerDag);

	Hendelse H;
	H.Type = 0;
	H.Selskap = I;
	H.Tid = Naar;
	const double Storrelse = 0.08 + Instr[I].Vol * (1.5 + 2 * Rng.Tall());
	if (Sant) { H.Effekt = Opp ? Storrelse : -Storrelse; Ko.push_back(H); }
	else if (A.Svindler)
	{
		// Svindlerne blåser opp kursen og selger når andre har kjøpt.
		Instr[I].Hype = 0.10;
		H.Type = 3; H.Tid = Naa - Naa % DagMin + AapnerMin + 150 + Rng.Heltall(200); Ko.push_back(H);
	}
	std::string Emne, T;
	if (A.Svindler)
	{
		Emne = "KJØP " + Instr[I].Ticker + " NÅ!!!";
		T = "Kjære investor,\n\n" + Navn + " skal til himmels! Våre eksperter ser en dobling denne uken. Kjøp før alle andre gjør det.\n\n";
	}
	else if (Opp)
	{
		Emne = "Noe på gang i " + Navn;
		T = "Hei,\n\nJeg hører at " + Navn + " har gode nyheter på vei. Det kommer nok ut i løpet av et par dager. Du har det ikke fra meg.\n\n";
	}
	else
	{
		Emne = "Pass deg for " + Navn;
		T = "Hei,\n\nHar du aksjer i " + Navn + "? Da ville jeg solgt. Folk der inne er bekymret, og det blir nok kjent snart.\n\n";
	}
	SendEpost(A.Navn, Emne, T + A.Hilsen, I);
}

void Marked::SendEpost(const std::string& Fra, const std::string& Emne, const std::string& T, int Selskap)
{
	Epost E;
	E.Tid = Naa; E.Fra = Fra; E.Emne = Emne; E.Tekst = T; E.Selskap = Selskap;
	Post.push_back(E);
}

// ---------------------------------------------------------------- handel

double Marked::Kurtasje(double Belop) { return std::max(29.0, Belop * 0.001); }

int64_t Marked::MaksKjop(int I) const
{
	const double K = Instr[I].Kurs;
	if (Kontanter <= 0) return 0;
	if (Instr[I].Fond) return static_cast<int64_t>(Kontanter / K);
	int64_t A = static_cast<int64_t>(std::max(0.0, Kontanter - 29) / K);
	while (A > 0 && A * K + Kurtasje(A * K) > Kontanter) --A;
	return A;
}

std::string Marked::Kjop(int I, int64_t Antall)
{
	if (Antall <= 0) return "Velg hvor mange du vil kjøpe.";
	const double K = Instr[I].Kurs;
	if (Antall > MaksKjop(I)) return "Du har ikke nok penger på kontoen.";
	if (Instr[I].Fond)
	{
		Kontanter -= Antall * K;
		Fondsordrer.push_back({I, Antall * K, 0, true});
		return "";
	}
	if (!Aapent()) return "Børsen er stengt. Den åpner kl. 09.00 på hverdager.";
	Posisjon& P = Pos[I];
	Kontanter -= Antall * K + Kurtasje(Antall * K);
	P.Snitt = (P.Snitt * P.Antall + Antall * K) / (P.Antall + Antall);
	P.Antall += Antall;
	Handler.push_back({SisteHandelsminutt(), I, Antall, K});
	return "";
}

std::string Marked::Selg(int I, int64_t Antall)
{
	Posisjon& P = Pos[I];
	int64_t Ledig = P.Antall;
	for (const Fondsordre& O : Fondsordrer) if (O.Instr == I && !O.Kjop) Ledig -= O.Antall;
	if (Antall <= 0) return "Velg hvor mange du vil selge.";
	if (Antall > Ledig) return "Du eier ikke så mange.";
	if (Instr[I].Fond)
	{
		Fondsordrer.push_back({I, 0, Antall, false});
		return "";
	}
	if (!Aapent()) return "Børsen er stengt. Den åpner kl. 09.00 på hverdager.";
	const double K = Instr[I].Kurs;
	Kontanter += Antall * K - Kurtasje(Antall * K);
	P.Antall -= Antall;
	Handler.push_back({SisteHandelsminutt(), I, -Antall, K});
	if (P.Antall == 0) { P.Snitt = P.Stopp = P.Maal = 0; }
	return "";
}

void Marked::SjekkGrenser()
{
	for (size_t K = 0; K < Pos.size(); ++K)
	{
		Posisjon& P = Pos[K];
		const int I = static_cast<int>(K);
		const double Kurs = Instr[K].Kurs;
		if (P.Varsel > 0 && (P.VarselOver ? Kurs >= P.Varsel : Kurs <= P.Varsel))
		{
			P.Varsel = 0;
			Beskjeder.push_back({"Kursvakt", Instr[K].Navn + " har nådd kursen du ville vite om.", I});
		}
		if (Instr[K].Fond || P.Antall <= 0) continue;
		const bool Stopp = P.Stopp > 0 && Kurs <= P.Stopp;
		const bool Maal = P.Maal > 0 && Kurs >= P.Maal;
		if ((Stopp || Maal) && Selg(I, P.Antall).empty())
			Beskjeder.push_back({Stopp ? "Stopplinjen ble truffet" : "Målet er nådd", "Alle aksjene i " + Instr[K].Navn + " er solgt.", I});
	}
}

bool Marked::KjopOppgradering(EOppgradering O)
{
	const int I = static_cast<int>(O);
	if (Oppgr[I] || Kontanter < Oppgraderinger[I].Pris) return false;
	Kontanter -= Oppgraderinger[I].Pris;
	Oppgr[I] = true;
	return true;
}

double Marked::Formue() const
{
	double F = Kontanter;
	for (size_t I = 0; I < Pos.size(); ++I) F += Pos[I].Antall * Instr[I].Kurs;
	for (const Fondsordre& O : Fondsordrer) if (O.Kjop) F += O.Belop;
	return F;
}

double Marked::DagStart(int I) const
{
	const auto& H = Instr[I].Historikk;
	const int N = static_cast<int>(H.size());
	const int Dag = (N - 1) / MinPerDag;
	return Dag > 0 ? H[Dag * MinPerDag - 1] : H[0];
}
double Marked::Endring(int I) const { return Instr[I].Kurs / DagStart(I) - 1; }
int Marked::UlesteNyheter() const { return static_cast<int>(std::count_if(Nyheter.begin(), Nyheter.end(), [](const Nyhet& N) { return !N.Lest; })); }
int Marked::UlestEpost() const { return static_cast<int>(std::count_if(Post.begin(), Post.end(), [](const Epost& E) { return !E.Lest; })); }

// ---------------------------------------------------------------- lagring

template <class A> void Marked::Arkiver(A& Ar)
{
	Tall(Ar, Naa); Tall(Ar, Kontanter); Tall(Ar, Rng.S); Tall(Ar, Oppgr);
	Liste(Ar, Instr, [&](Instrument& I) {
		Tekst(Ar, I.Ticker); Tekst(Ar, I.Navn); Tekst(Ar, I.Bransje); Tekst(Ar, I.Om);
		Tall(Ar, I.Fond); Tall(Ar, I.Kurs); Tall(Ar, I.Verdi); Tall(Ar, I.Vol); Tall(Ar, I.Vekst);
		Tall(Ar, I.Hype); Tall(Ar, I.Vekt); Tall(Ar, I.Basis);
		Liste(Ar, I.Historikk, [&](float& F) { Tall(Ar, F); });
	});
	Liste(Ar, Pos, [&](Posisjon& P) { Tall(Ar, P.Antall); Tall(Ar, P.Snitt); Tall(Ar, P.Stopp); Tall(Ar, P.Maal); Tall(Ar, P.Varsel); Tall(Ar, P.VarselOver); });
	Liste(Ar, Nyheter, [&](Nyhet& N) { ArkNyhet(Ar, N); });
	Liste(Ar, Post, [&](Epost& E) { Tall(Ar, E.Tid); Tekst(Ar, E.Fra); Tekst(Ar, E.Emne); Tekst(Ar, E.Tekst); Tall(Ar, E.Selskap); Tall(Ar, E.Lest); });
	Liste(Ar, Handler, [&](Handel& H) { Tall(Ar, H.Handelsminutt); Tall(Ar, H.Instr); Tall(Ar, H.Antall); Tall(Ar, H.Kurs); });
	Liste(Ar, Fondsordrer, [&](Fondsordre& O) { Tall(Ar, O.Instr); Tall(Ar, O.Belop); Tall(Ar, O.Antall); Tall(Ar, O.Kjop); });
	Liste(Ar, Ko, [&](Hendelse& H) { Tall(Ar, H.Tid); Tall(Ar, H.Type); Tall(Ar, H.Selskap); Tall(Ar, H.Effekt); ArkNyhet(Ar, H.N); });
}

std::vector<uint8_t> Marked::Lagre() const
{
	FSkriver S;
	uint32_t Merke = 0x31544B4D; // «MKT1», økes når formatet endres
	Tall(S, Merke);
	Marked Kopi = *this;
	Kopi.Arkiver(S);
	return S.D;
}

bool Marked::Last(const std::vector<uint8_t>& Data)
{
	FLeser L{Data};
	uint32_t Merke = 0;
	Tall(L, Merke);
	if (Merke != 0x31544B4D) return false;
	Marked Ny;
	Ny.Arkiver(L);
	if (L.Feil || Ny.Instr.size() != AntallSelskaper + 1 || Ny.Pos.size() != Ny.Instr.size()) return false;
	for (const Instrument& I : Ny.Instr)
		if (I.Historikk.empty() || I.Historikk.size() != Ny.Instr[0].Historikk.size()) return false;
	*this = Ny;
	return true;
}
}
