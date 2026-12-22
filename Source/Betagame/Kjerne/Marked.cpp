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
	{"FALL", "Fallwater Power", "Energy", "Hydro plants and wind farms. Earns most when electricity is expensive.", 142, 0.012, 0.0004, 0.24,
	 {{"Fallwater Power wins major Danish contract", "The deal runs for eight years and is the largest in the company's history."},
	  {"Dry summer sends power prices soaring", "Fallwater Power has full reservoirs and can sell at a premium."},
	  {"Fallwater Power cleared to build new wind farm", "The ministry said yes after a three-year review."},
	  {"Costs falling faster than expected", "Fallwater Power says the savings will take full effect this year."}},
	 {{"Turbine failure halts Fallwater Power", "Repairs could take several weeks, says the head of operations."},
	  {"Heavy rain drags down power prices", "The reservoirs are overflowing, and Fallwater Power has to sell cheap."},
	  {"New wind farm rejected", "Fallwater Power must write off the planning costs."},
	  {"Local councils want higher taxes", "The proposal would hit Fallwater Power harder than its rivals."}}},
	{"COLD", "Coldwater Fisheries", "Fish farming", "Char and salmon from enclosed mountain farms. Moves with the price of fish.", 58, 0.019, 0.0005, 0.18,
	 {{"Japan wants more fish from Coldwater", "The buyer is doubling its order from New Year."},
	  {"Fish prices at a two-year high", "Coldwater has unsold stock and gains from the rise."},
	  {"New farm opens ahead of schedule", "Coldwater can bring its first fish to market this autumn."},
	  {"Coldwater wins top quality award", "Hotel chains in three countries have already been in touch."}},
	 {{"Disease found at two Coldwater farms", "Inspectors have ordered all fish at the sites destroyed."},
	  {"Fish prices plunge", "Too much fish on the market is squeezing Coldwater."},
	  {"Mass escape at Coldwater", "Thousands of fish are on the loose, and a fine is on its way."},
	  {"Major customer drops Coldwater", "The chain says the price has become too high."}}},
	{"TROL", "Trollheim Robotics", "Technology", "Builds industrial robots. Small quarters, big contracts.", 215, 0.022, 0.0009, 0.18,
	 {{"Car maker orders 400 Trollheim robots", "Deliveries start in spring and will fill the factory for 18 months."},
	  {"Trollheim unveils a robot that can sew", "Clothing makers lined up at the trade fair in Hanover."},
	  {"Trollheim hires top executive from rival", "She will lead the push into the United States."},
	  {"Patent victory for Trollheim", "The court sided with the company on every point."}},
	 {{"Trollheim robot runs wild", "No one was hurt, but the customer has shut down the whole line."},
	  {"Trollheim delays new model", "The software isn't ready, and customers must wait until next year."},
	  {"Founder sells shares in Trollheim", "He calls it a private matter."},
	  {"Trollheim loses patent case", "The company must pay damages to a competitor."}}},
	{"UMBR", "Umbra Online", "Technology", "Cloud storage for everyone. Growing fast, earning little.", 74, 0.030, 0.0012, 0.14,
	 {{"Umbra Online passes 10 million users", "Growth is twice as fast as last year."},
	  {"Tech giant considers bid for Umbra Online", "Both sides confirm that they are talking."},
	  {"Umbra Online signs every school in the country", "The deal brings steady income for five years."},
	  {"Umbra Online posts first ever profit", "It is a small one, but nobody saw it coming."}},
	 {{"Umbra Online down all night", "Millions could not open their own files."},
	  {"Hackers steal Umbra Online customer list", "Police are investigating, and customers are leaving."},
	  {"Price war in the cloud", "Umbra Online has to halve its prices to keep customers."},
	  {"Umbra Online needs more cash", "New shares are being sold at a steep discount."}}},
	{"WNTR", "Winterhaven Shipping", "Shipping", "Fourteen ships between Europe and Asia. Follows world trade.", 96, 0.017, 0.0002, 0.16,
	 {{"Freight rates up for fifth week in a row", "Winterhaven has more free ships than its competitors."},
	  {"Winterhaven sells old ship at a profit", "The buyer paid far more than brokers expected."},
	  {"Long contract for Winterhaven", "Six ships have been chartered for four years."},
	  {"Cheaper fuel lifts Winterhaven", "The company is saving millions every month."}},
	 {{"Winterhaven ship runs aground", "The crew is safe, but the cargo may be lost."},
	  {"Port strike paralyses Winterhaven", "Five ships are stuck, and every day costs money."},
	  {"Freight rates fall sharply", "Too many new ships mean lower prices for everyone."},
	  {"Winterhaven must replace engines", "New environmental rules arrive two years early."}}},
	{"HILL", "Hollow Hill Games", "Entertainment", "Makes computer games. One game a year decides everything.", 31, 0.038, 0.0006, 0.10,
	 {{"New Hollow Hill game gets top marks", "Critics call it the best of the year."},
	  {"Hollow Hill breaks sales record in one weekend", "Two million copies were downloaded by Monday."},
	  {"Hollywood to film Hollow Hill game", "The company confirms that the contract is signed."},
	  {"Hollow Hill game bundled with new console", "Every buyer gets a copy."}},
	 {{"Hollow Hill delays its Christmas game", "It will arrive in February at the earliest, missing the holiday sales."},
	  {"Bug wipes saved games", "Hollow Hill is rushing out a patch, but players are furious."},
	  {"Lead developer quits Hollow Hill", "He is taking four colleagues with him."},
	  {"Critics savage new Hollow Hill game", "Reviewers call it unfinished."}}},
};
constexpr int AntallSelskaper = 6;

const char* MarkedPluss[][2] = {
	{"Central bank cuts interest rates", "Cheaper loans raise hopes of better times for business."},
	{"Unemployment at a ten-year low", "People are spending more, new figures show."},
	{"Record high on Wall Street", "The rally is spreading to the rest of the world."}};
const char* MarkedMinus[][2] = {
	{"Central bank raises interest rates", "Loans get more expensive, and companies must cut back."},
	{"Asian markets tumble", "Investors are selling first and asking questions later."},
	{"Prices rising faster than expected", "Economists fear more rate hikes."}};
const char* Smaanytt[][2] = {
	{"%s changes its logo", "Staff say the new one looks almost like the old one."},
	{"%s to hold open day", "There will be waffles and guided tours on Saturday."},
	{"%s moves into new headquarters", "The move will not affect operations."},
	{"%s sponsors local football team", "The deal lasts until the end of the season."}};

struct FAvsender { const char* Navn; double Treff; bool Svindler; const char* Hilsen; };
// Treffsikkerheten vises aldri. Spilleren må lære hvem som er til å stole på.
const FAvsender Avsendere[] = {
	{"Ralph Emerson", 0.82, false, "Regards, Ralph\nAccounting, 3rd floor"},
	{"Clara Moss", 0.64, false, "Love, Clara"},
	{"Night Owl", 0.45, false, "- Night Owl\nOwls see in the dark"},
	{"Fast Fortune Ltd", 0.12, true, "Yours sincerely,\nFast Fortune Ltd"}};

const Oppgradering Oppgraderinger[] = {
	{"Fiber 1000", "Get the news earlier",
	 "Your old connection gets the news after everyone else. Fiber is almost instant, so you can act before the price has moved.", 4500},
	{"32 GB memory", "Keep every program open",
	 "Your computer can only run a few programs at a time. With more memory you can have the chart, the news, your mail and the store open together.", 3000},
	{"PriceWatch Pro", "Alerts in the chart",
	 "Click in the chart to set an alert. PriceWatch stops the clock and tells you when the price gets there.", 2500}};

const Nivaa Nivaaer[] = {
	{"Easy", "Calm prices, more money and news that says who it helps.", 30000, 400, 5, 4, 1, 0.012, 0.55, 5, 3},
	{"Normal", "Bigger swings and higher rent. The news still gives hints.", 25000, 600, 15, 8, 2, 0.025, 0.8, 3, 3},
	{"Hard", "Wild prices, late news and no hints at all.", 20000, 800, 29, 12, 2, 0.045, 1.0, 0, 2}};

std::string Penger(double V)
{
	char B[40];
	std::snprintf(B, sizeof B, "%.0f", std::fabs(V));
	std::string S = B;
	for (int I = static_cast<int>(S.size()) - 3; I > 0; I -= 3) S.insert(static_cast<size_t>(I), ",");
	return "$" + S;
}
double Klem(double V, double A, double B) { return V < A ? A : V > B ? B : V; }

struct FSkriver
{
	uint32_t Versjon = 2;
	std::vector<uint8_t> D;
	static constexpr bool Leser = false;
	void Raa(void* P, size_t N) { auto* B = static_cast<uint8_t*>(P); D.insert(D.end(), B, B + N); }
};
struct FLeser
{
	const std::vector<uint8_t>& D;
	uint32_t Versjon = 2;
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

const Nivaa& NivaaInfo(EVansk V) { return Nivaaer[static_cast<int>(V)]; }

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
	std::snprintf(B, sizeof B, "%02d:%02d", static_cast<int>(T % DagMin / 60), static_cast<int>(T % 60));
	return B;
}
std::string Marked::Dato(int64_t T, bool MedUkedag)
{
	static const char* Uke[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
	static const char* Mnd[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
	const int64_t D = T / DagMin;
	// Dager siden 1970 til sivil dato (Howard Hinnants metode). 10. juni 2024 er dag 19884.
	const int64_t Z = D + 19884 + 719468;
	const int64_t Era = Z / 146097;
	const int64_t Doe = Z - Era * 146097;
	const int64_t Yoe = (Doe - Doe / 1460 + Doe / 36524 - Doe / 146096) / 365;
	const int64_t Doy = Doe - (365 * Yoe + Yoe / 4 - Yoe / 100);
	const int64_t Mp = (5 * Doy + 2) / 153;
	const int Dag = static_cast<int>(Doy - (153 * Mp + 2) / 5 + 1);
	const int M = static_cast<int>(Mp < 10 ? Mp + 3 : Mp - 9);
	char B[40];
	if (MedUkedag) std::snprintf(B, sizeof B, "%s %d %s", Uke[D % 7], Dag, Mnd[M - 1]);
	else std::snprintf(B, sizeof B, "%d %s", Dag, Mnd[M - 1]);
	return B;
}
int64_t Marked::KalenderFraHandel(int H)
{
	const int64_t D = H / MinPerDag;
	return (D / 5 * 7 + D % 5) * DagMin + AapnerMin + H % MinPerDag;
}

// ---------------------------------------------------------------- oppstart

void Marked::NyttSpill(uint64_t Fro, EVansk V)
{
	*this = Marked();
	Vansk = V;
	const Nivaa& Nv = NivaaInfo(V);
	Rng.S = Fro * 7919 + 17;
	Kontanter = StartBelop = DagFormue = Nv.Kontanter;
	for (const FSelskapsmal& M : Maler)
	{
		Instrument I;
		I.Ticker = M.Ticker; I.Navn = M.Navn; I.Bransje = M.Bransje; I.Om = M.Om;
		I.Kurs = I.Verdi = I.Basis = M.Kurs * (0.85 + 0.3 * Rng.Tall());
		I.Vol = M.Vol; I.Vekst = M.Vekst; I.Vekt = M.Vekt;
		Instr.push_back(I);
	}
	Instrument F;
	F.Ticker = "BROD"; F.Navn = "Broadview Fund"; F.Bransje = "Fund"; F.Fond = true;
	F.Om = "Owns a little of all six companies. Orders are filled at the closing price.";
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

	RoligTil = Naa - Naa % DagMin + Nv.RoligeDager * DagMin;
	if (Nv.RoligeDager > 0)
	{
		// Første dag begynner med en tydelig god nyhet, og ingenting annet skjer med det selskapet den dagen.
		Laerselskap = Rng.Heltall(AntallSelskaper);
		Ko.erase(std::remove_if(Ko.begin(), Ko.end(), [&](const Hendelse& G) { return G.Selskap == Laerselskap || G.N.Selskap == Laerselskap; }), Ko.end());
		Hendelse H;
		H.Selskap = Laerselskap; H.Effekt = 0.075; H.Tid = Naa - Naa % DagMin + AapnerMin + 5;
		Ko.push_back(H);
		Leksjon = 0;
	}
	LagTips();
	SendEpost("Martha Lane", "Welcome to the computer",
		std::string("Hi!\n\nUncle's computer is yours now. He left ") + Penger(StartBelop) + " in the account and a note that said: \"Trust no one.\"\n\n"
		"Open Broker to trade. Drag the chart to go back in time, use the wheel to zoom, and click in the chart to trade right there.\n\n"
		"The rent of " + Penger(Nv.Husleie) + " is taken every Friday.\n\nMartha");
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
	const double Jag = NivaaInfo(Vansk).Jag, Uro = NivaaInfo(Vansk).Uro * (Rolig() ? 0.7 : 1);
	for (Instrument& I : Instr)
	{
		if (I.Fond) continue;
		const double PerMin = 1.0 / MinPerDag;
		const double S = I.Vol * Uro * std::sqrt(PerMin);
		I.Verdi *= std::exp(I.Vekst * PerMin + S * 0.75 * Rng.Normal());
		// Kursen jager verdien. Halveringstiden er rundt et kvarter på Hard og en time på Easy.
		const double Gap = std::log(I.Verdi / I.Kurs) + I.Hype;
		I.Kurs *= std::exp(Jag * Gap + S * 0.45 * Rng.Normal());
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
			Handler.push_back({SisteHandelsminutt(), O.Instr, -O.Antall, K, (K - P.Snitt) * O.Antall});
			if (P.Antall == 0) P = Posisjon();
		}
	}
	if (!Fondsordrer.empty()) Beskjeder.push_back({"Broadview Fund", "Your fund order was filled at today's closing price."});
	Fondsordrer.clear();

	for (Instrument& I : Instr)
		if (!I.Fond) I.Vekst = Klem(I.Vekst + 0.0004 * Rng.Normal(), -0.003, 0.003);

	if (!Forhistorie && (Naa / DagMin) % 7 == 4)
	{
		Kontanter -= NivaaInfo(Vansk).Husleie;
		if (Kontanter < 0)
			SendEpost("Your landlord", "You are short of money", "The rent has been taken and your account is overdrawn. Sell something before next Friday.\n\nYour landlord");
	}
	if (!Forhistorie) SendDagsrapport();
}

// Forklarer hvorfor kursene gikk som de gjorde, for alt spilleren eier eller handlet i dag.
void Marked::SendDagsrapport()
{
	const double Formuen = Formue(), Endret = Formuen - DagFormue;
	DagFormue = Formuen;
	const int Forste = SisteHandelsminutt() / MinPerDag * MinPerDag;
	std::string T;
	for (size_t K = 0; K < Instr.size(); ++K)
	{
		const int I = static_cast<int>(K);
		double Gevinst = 0;
		bool Solgte = false, Handlet = false;
		for (const Handel& H : Handler)
			if (H.Instr == I && H.Handelsminutt >= Forste) { Handlet = true; if (H.Antall < 0) { Solgte = true; Gevinst += H.Gevinst; } }
		if (!Handlet && !Pos[K].Antall) continue;
		const double E = Endring(I);
		char B[64];
		std::snprintf(B, sizeof B, " %s %.1f%% today", E >= 0 ? "rose" : "fell", std::fabs(E) * 100);
		T += Instr[K].Navn + B;
		if (Instr[K].Fond) T += ". The fund follows all six companies.";
		else if (const Nyhet* N = Aarsak(I)) T += " after the story \"" + N->Tittel + "\".";
		else T += ". There was no big news behind it. Prices always wander a little.";
		if (Solgte) T += std::string(" You sold with a ") + (Gevinst >= 0 ? "profit" : "loss") + " of " + Penger(Gevinst) + ".";
		if (E < -0.02 && !Instr[K].Fond && Pos[K].Antall) T += " To limit a loss like this, click below the price in the chart and set a stop.";
		T += "\n\n";
	}
	if (T.empty()) return;
	const bool Fredag = (Naa / DagMin) % 7 == 4;
	SendEpost("Your broker", std::string("Today you ") + (Endret >= 0 ? "made " : "lost ") + Penger(Endret),
		T + (Fredag ? "The rent of " + Penger(NivaaInfo(Vansk).Husleie) + " was taken today.\n\n" : "") + "You are now worth " + Penger(Formuen) + ".\n\nYour broker");
}

void Marked::PlanleggDag()
{
	auto Legg = [&](int Type, int Selskap, double Effekt, int64_t T) {
		Hendelse H; H.Tid = T; H.Type = Type; H.Selskap = Selskap; H.Effekt = Effekt; Ko.push_back(H);
	};
	const int64_t Midnatt = Naa - Naa % DagMin;
	if (Rolig()) // minst én god nyhet mens børsen er åpen
	{
		const int I = Rng.Heltall(AntallSelskaper);
		Legg(0, I, 0.06, Midnatt + AapnerMin + 30 + Rng.Heltall(200));
	}
	for (int I = 0; I < AntallSelskaper; ++I)
	{
		if (!Rng.Sjanse(Rolig() ? 0.15 : 0.30)) continue;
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
	H.N.Kilde = "The Market Post";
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
	H.Tid = Naa + (Forhistorie ? 0 : Har(EOppgradering::Fiber) ? NivaaInfo(Vansk).MedFiber : NivaaInfo(Vansk).Forsinkelse);
	Ko.push_back(H);
}

void Marked::LagMarkedsnyhet(double Effekt, bool)
{
	Hendelse H;
	H.Type = 2;
	const auto& T = Effekt > 0 ? MarkedPluss[Rng.Heltall(3)] : MarkedMinus[Rng.Heltall(3)];
	H.N.Tittel = T[0];
	H.N.Tekst = T[1];
	H.N.Kilde = "The Market Post";
	H.N.Retning = Effekt > 0 ? 1 : -1;
	H.N.Handelsminutt = std::max(0, SisteHandelsminutt());
	H.Tid = Naa + (Forhistorie ? 0 : Har(EOppgradering::Fiber) ? NivaaInfo(Vansk).MedFiber : NivaaInfo(Vansk).Forsinkelse);
	Ko.push_back(H);
}

void Marked::LagTips()
{
	const FAvsender& A = Avsendere[Rolig() ? 0 : Rng.Heltall(4)]; // bare Ralph i de rolige dagene, og da har han rett
	int I = Rng.Heltall(AntallSelskaper);
	if (I == Laerselskap && Leksjon >= 0) I = (I + 1) % AntallSelskaper;
	const std::string& Navn = Instr[I].Navn;
	const bool Opp = A.Svindler || Rng.Sjanse(0.55);
	const bool Sant = Rng.Sjanse(Rolig() ? 1 : A.Treff);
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
		Emne = "BUY " + Instr[I].Ticker + " NOW!!!";
		T = "Dear investor,\n\n" + Navn + " is going to the moon! Our experts expect it to double this week. Buy before everyone else does.\n\n";
	}
	else if (Opp)
	{
		Emne = "News coming at " + Navn;
		T = "Hi,\n\nI hear that " + Navn + " has good news on the way. It should be out within a couple of days. You didn't hear it from me.\n\n";
	}
	else
	{
		Emne = "Careful with " + Navn;
		T = "Hi,\n\nDo you own shares in " + Navn + "? I would sell. People on the inside are worried, and it will probably come out soon.\n\n";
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

double Marked::Kurtasje(double Belop) const { return std::max(NivaaInfo(Vansk).Gebyr, Belop * 0.001); }

int64_t Marked::MaksKjop(int I) const
{
	const double K = Instr[I].Kurs;
	if (Kontanter <= 0) return 0;
	if (Instr[I].Fond) return static_cast<int64_t>(Kontanter / K);
	int64_t A = static_cast<int64_t>(std::max(0.0, Kontanter - NivaaInfo(Vansk).Gebyr) / K);
	while (A > 0 && A * K + Kurtasje(A * K) > Kontanter) --A;
	return A;
}

std::string Marked::Kjop(int I, int64_t Antall)
{
	if (Antall <= 0) return "Choose how many to buy.";
	const double K = Instr[I].Kurs;
	if (Antall > MaksKjop(I)) return "You don't have enough cash.";
	if (Instr[I].Fond)
	{
		Kontanter -= Antall * K;
		Fondsordrer.push_back({I, Antall * K, 0, true});
		return "";
	}
	if (!Aapent()) return "The market is closed. It opens at 09:00 on weekdays.";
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
	if (Antall <= 0) return "Choose how many to sell.";
	if (Antall > Ledig) return "You don't own that many.";
	if (Instr[I].Fond)
	{
		Fondsordrer.push_back({I, 0, Antall, false});
		return "";
	}
	if (!Aapent()) return "The market is closed. It opens at 09:00 on weekdays.";
	const double K = Instr[I].Kurs;
	Kontanter += Antall * K - Kurtasje(Antall * K);
	P.Antall -= Antall;
	Handler.push_back({SisteHandelsminutt(), I, -Antall, K, (K - P.Snitt) * Antall});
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
			Beskjeder.push_back({"PriceWatch", Instr[K].Navn + " has reached the price you asked about.", I});
		}
		if (Instr[K].Fond || P.Antall <= 0) continue;
		const bool Stopp = P.Stopp > 0 && Kurs <= P.Stopp;
		const bool Maal = P.Maal > 0 && Kurs >= P.Maal;
		if ((Stopp || Maal) && Selg(I, P.Antall).empty())
			Beskjeder.push_back({Stopp ? "Stop line hit" : "Target reached", "All your shares in " + Instr[K].Navn + " have been sold.", I});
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
const Nyhet* Marked::Aarsak(int I) const
{
	const double E = Endring(I);
	const int Dagen = SisteHandelsminutt() / MinPerDag * MinPerDag;
	const int64_t Fra = Dagen ? KalenderFraHandel(Dagen - 1) : 0;
	if (std::fabs(E) < 0.01) return nullptr;
	const Nyhet* Felles = nullptr;
	for (size_t K = Nyheter.size(); K-- > 0 && Nyheter[K].Tid >= Fra;)
	{
		const Nyhet& N = Nyheter[K];
		if (N.Retning * E <= 0) continue;
		if (N.Selskap == I) return &N;
		if (N.Selskap < 0 && !Felles) Felles = &N;
	}
	return Felles;
}
int Marked::UlesteNyheter() const { return static_cast<int>(std::count_if(Nyheter.begin(), Nyheter.end(), [](const Nyhet& N) { return !N.Lest; })); }
int Marked::UlestEpost() const { return static_cast<int>(std::count_if(Post.begin(), Post.end(), [](const Epost& E) { return !E.Lest; })); }

// ---------------------------------------------------------------- lagring

template <class A> void Marked::Arkiver(A& Ar)
{
	Tall(Ar, Naa); Tall(Ar, Kontanter); Tall(Ar, Rng.S); Tall(Ar, Oppgr);
	if (Ar.Versjon >= 2) { Tall(Ar, Vansk); Tall(Ar, StartBelop); Tall(Ar, Leksjon); Tall(Ar, Laerselskap); Tall(Ar, RoligTil); Tall(Ar, DagFormue); }
	Liste(Ar, Instr, [&](Instrument& I) {
		Tekst(Ar, I.Ticker); Tekst(Ar, I.Navn); Tekst(Ar, I.Bransje); Tekst(Ar, I.Om);
		Tall(Ar, I.Fond); Tall(Ar, I.Kurs); Tall(Ar, I.Verdi); Tall(Ar, I.Vol); Tall(Ar, I.Vekst);
		Tall(Ar, I.Hype); Tall(Ar, I.Vekt); Tall(Ar, I.Basis);
		Liste(Ar, I.Historikk, [&](float& F) { Tall(Ar, F); });
	});
	Liste(Ar, Pos, [&](Posisjon& P) { Tall(Ar, P.Antall); Tall(Ar, P.Snitt); Tall(Ar, P.Stopp); Tall(Ar, P.Maal); Tall(Ar, P.Varsel); Tall(Ar, P.VarselOver); });
	Liste(Ar, Nyheter, [&](Nyhet& N) { ArkNyhet(Ar, N); });
	Liste(Ar, Post, [&](Epost& E) { Tall(Ar, E.Tid); Tekst(Ar, E.Fra); Tekst(Ar, E.Emne); Tekst(Ar, E.Tekst); Tall(Ar, E.Selskap); Tall(Ar, E.Lest); });
	Liste(Ar, Handler, [&](Handel& H) { Tall(Ar, H.Handelsminutt); Tall(Ar, H.Instr); Tall(Ar, H.Antall); Tall(Ar, H.Kurs); if (Ar.Versjon >= 2) Tall(Ar, H.Gevinst); });
	Liste(Ar, Fondsordrer, [&](Fondsordre& O) { Tall(Ar, O.Instr); Tall(Ar, O.Belop); Tall(Ar, O.Antall); Tall(Ar, O.Kjop); });
	Liste(Ar, Ko, [&](Hendelse& H) { Tall(Ar, H.Tid); Tall(Ar, H.Type); Tall(Ar, H.Selskap); Tall(Ar, H.Effekt); ArkNyhet(Ar, H.N); });
}

std::vector<uint8_t> Marked::Lagre() const
{
	FSkriver S;
	uint32_t Merke = 0x32544B4D; // «MKT2», økes når formatet endres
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
	if (Merke != 0x32544B4D && Merke != 0x31544B4D) return false;
	L.Versjon = Merke == 0x32544B4D ? 2 : 1; // spill fra den første utgaven fortsetter på Hard, som de ble startet på
	Marked Ny;
	Ny.Arkiver(L);
	if (L.Versjon == 1) Ny.DagFormue = Ny.Pos.size() == Ny.Instr.size() ? Ny.Formue() : 0;
	if (L.Feil || Ny.Vansk < EVansk::Easy || Ny.Vansk >= EVansk::Antall || Ny.Laerselskap < -1 || Ny.Laerselskap >= AntallSelskaper || Ny.Instr.size() != AntallSelskaper + 1 || Ny.Pos.size() != Ny.Instr.size()) return false;
	for (const Instrument& I : Ny.Instr)
		if (I.Historikk.empty() || I.Historikk.size() != Ny.Instr[0].Historikk.size()) return false;
	*this = Ny;
	return true;
}
}
