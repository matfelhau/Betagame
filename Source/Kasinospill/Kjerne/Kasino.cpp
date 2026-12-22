#include "Kasino.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace kasino
{
namespace
{
constexpr double Gangfart = 3.2; // ruter i sekundet
constexpr double Tidssteg = 0.05;

struct Utfall { double Gange, Sjanse; };

// Den siste linjen fylles ut slik at gjestene i snitt får tilbake alt unntatt husfordelen
std::array<Utfall, 3> Utfallene(ETing Type, int Fordel)
{
	std::array<Utfall, 3> U{};
	if (Type == ETing::Automat) U = {{{20.0, 0.003}, {4.0, 0.05}, {1.5, 0.0}}};
	else if (Type == ETing::Blackjack) U = {{{2.5, 0.04}, {2.0, 0.10}, {2.0, 0.0}}};
	else U = {{{8.0, 0.02}, {3.0, 0.08}, {2.0, 0.0}}};
	const double Tilbake = 1.0 - Fordel / 100.0;
	U[2].Sjanse = (Tilbake - U[0].Gange * U[0].Sjanse - U[1].Gange * U[1].Sjanse) / U[2].Gange;
	return U;
}

double Varians(ETing Type, int Fordel)
{
	double M = 0, K = 0;
	for (const Utfall& U : Utfallene(Type, Fordel)) { M += U.Gange * U.Sjanse; K += U.Gange * U.Gange * U.Sjanse; }
	return K - M * M;
}
}

const Tingdata& Data(ETing Type)
{
	static const Tingdata Alle[AntallTing] = {
		{1000, 1, 1, 50, 30, 2.0},
		{4000, 2, 3, 120, 200, 3.0},
		{9000, 2, 4, 200, 350, 3.0},
		{3000, 2, 0, 0, 150, 0.0},
	};
	return Alle[static_cast<int>(Type)];
}

const Lokale& Lokaldata(int Niva)
{
	static const Lokale Alle[AntallLokaler] = {{10, 7, 400, 0, 1.0}, {14, 9, 1500, 14000, 2.0}, {18, 11, 4500, 50000, 3.6}};
	return Alle[std::clamp(Niva, 0, AntallLokaler - 1)];
}

int Regnskap::Resultat() const
{
	int Sum = -Lonn - Husleie - Avdrag;
	for (size_t I = 0; I < Inn.size(); ++I) Sum += Inn[I] - Ut[I];
	return Sum;
}

Spill::Spill(std::uint32_t Fro) : Terning(Fro) {}

// ---------------------------------------------------------------- lokalet

const Ting* Spill::Finn(int Id) const
{
	for (const Ting& T : Tingene) if (T.Id == Id) return &T;
	return nullptr;
}

const Ting* Spill::PaaRute(Rute R) const
{
	for (const Ting& T : Tingene) if (R.Y == T.Sted.Y && R.X >= T.Sted.X && R.X < T.Sted.X + Data(T.Type).Bredde) return &T;
	return nullptr;
}

std::vector<bool> Spill::Sperret(int Unntatt) const
{
	const Lokale& L = Lokaldata(Niva);
	std::vector<bool> S(static_cast<size_t>(L.B * L.H), false);
	for (const Ting& T : Tingene)
	{
		if (T.Id == Unntatt) continue;
		for (int I = 0; I < Data(T.Type).Bredde; ++I) S[static_cast<size_t>(T.Sted.Y * L.B + T.Sted.X + I)] = true;
	}
	return S;
}

std::vector<Rute> Spill::FinnVei(Rute Fra, Rute Til) const
{
	// Bredde først fra målet, slik at veien kan leses rett ut fra starten
	const Lokale& L = Lokaldata(Niva);
	const std::vector<bool> S = Sperret();
	std::vector<int> Neste(S.size(), -1);
	const auto Nr = [&L](Rute R) { return R.Y * L.B + R.X; };
	std::vector<int> Ko{Nr(Til)};
	Neste[static_cast<size_t>(Nr(Til))] = Nr(Til);
	for (size_t I = 0; I < Ko.size() && Neste[static_cast<size_t>(Nr(Fra))] < 0; ++I)
	{
		const Rute R{Ko[I] % L.B, Ko[I] / L.B};
		for (const Rute D : {Rute{1, 0}, Rute{0, 1}, Rute{-1, 0}, Rute{0, -1}})
		{
			const Rute N{R.X + D.X, R.Y + D.Y};
			if (N.X < 0 || N.Y < 0 || N.X >= L.B || N.Y >= L.H) continue;
			const size_t K = static_cast<size_t>(Nr(N));
			if (S[K] || Neste[K] >= 0) continue;
			Neste[K] = Ko[I];
			Ko.push_back(static_cast<int>(K));
		}
	}
	std::vector<Rute> Vei;
	int Naa = Nr(Fra);
	if (Neste[static_cast<size_t>(Naa)] < 0) return Vei;
	while (true)
	{
		Vei.push_back({Naa % L.B, Naa / L.B});
		if (Naa == Nr(Til)) break;
		Naa = Neste[static_cast<size_t>(Naa)];
	}
	std::reverse(Vei.begin(), Vei.end());
	return Vei;
}

EPlassfeil Spill::KanStaa(ETing Type, Rute Sted, int Flytter) const
{
	const Lokale& L = Lokaldata(Niva);
	const int B = Data(Type).Bredde;
	// Gjestene står på raden foran, så den må være inne i lokalet
	if (Sted.X < 0 || Sted.Y < 0 || Sted.X + B > L.B || Sted.Y + 1 >= L.H) return EPlassfeil::Utenfor;
	std::vector<bool> S = Sperret(Flytter);
	const auto Nr = [&L](int X, int Y) { return static_cast<size_t>(Y * L.B + X); };
	for (int I = 0; I < B; ++I)
	{
		if (S[Nr(Sted.X + I, Sted.Y)] || S[Nr(Sted.X + I, Sted.Y + 1)]) return EPlassfeil::Opptatt;
		if (Sted.X + I == 0 && Sted.Y == Dorrad) return EPlassfeil::Stenger;
	}
	for (int I = 0; I < B; ++I) S[Nr(Sted.X + I, Sted.Y)] = true;

	// Alle ting må kunne nås fra døren
	std::vector<bool> Naadd(S.size(), false);
	std::vector<Rute> Ko{{0, Dorrad}};
	Naadd[Nr(0, Dorrad)] = true;
	for (size_t I = 0; I < Ko.size(); ++I)
	{
		for (const Rute D : {Rute{1, 0}, Rute{0, 1}, Rute{-1, 0}, Rute{0, -1}})
		{
			const Rute N{Ko[I].X + D.X, Ko[I].Y + D.Y};
			if (N.X < 0 || N.Y < 0 || N.X >= L.B || N.Y >= L.H || S[Nr(N.X, N.Y)] || Naadd[Nr(N.X, N.Y)]) continue;
			Naadd[Nr(N.X, N.Y)] = true;
			Ko.push_back(N);
		}
	}
	const auto Apen = [&](ETing Hva, Rute R)
	{
		for (int I = 0; I < Data(Hva).Bredde; ++I) if (!Naadd[Nr(R.X + I, R.Y + 1)]) return false;
		return true;
	};
	if (!Apen(Type, Sted)) return EPlassfeil::Stenger;
	for (const Ting& T : Tingene) if (T.Id != Flytter && !Apen(T.Type, T.Sted)) return EPlassfeil::Stenger;
	if (!Flytter && Kasse < Data(Type).Pris) return EPlassfeil::Raad;
	return EPlassfeil::Ingen;
}

bool Spill::Kjop(ETing Type, Rute Sted)
{
	if (Fase != EFase::Planlegg || KanStaa(Type, Sted) != EPlassfeil::Ingen) return false;
	Kasse -= Data(Type).Pris;
	Ting T;
	T.Id = NesteId++;
	T.Type = Type;
	T.Sted = Sted;
	T.Gjester.assign(static_cast<size_t>(Data(Type).Plasser), 0);
	Tingene.push_back(T);
	return true;
}

bool Spill::Flytt(int Id, Rute Sted)
{
	if (Fase != EFase::Planlegg) return false;
	for (Ting& T : Tingene)
	{
		if (T.Id != Id) continue;
		if (KanStaa(T.Type, Sted, Id) != EPlassfeil::Ingen) return false;
		T.Sted = Sted;
		return true;
	}
	return false;
}

bool Spill::Selg(int Id)
{
	const Ting* T = Finn(Id);
	if (Fase != EFase::Planlegg || !T) return false;
	Kasse += Salgspris(T->Type);
	Tingene.erase(Tingene.begin() + (T - Tingene.data()));
	return true;
}

int Spill::Reklamepris() const { return 600 * (1 + Niva * 2); }

bool Spill::KjopReklame()
{
	if (Fase != EFase::Planlegg || Reklame || Kasse < Reklamepris()) return false;
	Kasse -= Reklamepris();
	Reklame = true;
	return true;
}

bool Spill::Utvid()
{
	if (Fase != EFase::Planlegg || Niva + 1 >= AntallLokaler || Kasse < Lokaldata(Niva + 1).Pris) return false;
	Kasse -= Lokaldata(++Niva).Pris;
	return true;
}

bool Spill::KjopBygget()
{
	if (Fase != EFase::Planlegg || EierBygget || Niva + 1 < AntallLokaler || Kasse < Byggpris) return false;
	Kasse -= Byggpris;
	EierBygget = true;
	return true;
}

// ---------------------------------------------------------------- tall til spilleren

int Spill::AntallPlasser() const
{
	int N = 0;
	for (const Ting& T : Tingene) N += Data(T.Type).Plasser;
	return N;
}

int Spill::VentetGjester() const
{
	// Snittet av oddsen på spillene som faktisk står der, og litt ekstra for variasjon
	double Sum = 0;
	int N = 0;
	std::array<bool, AntallTing> Har{};
	for (const Ting& T : Tingene)
	{
		Har[static_cast<size_t>(T.Type)] = true;
		const int P = Data(T.Type).Plasser;
		if (!P) continue;
		Sum += Fordel[static_cast<size_t>(T.Type)] * P;
		N += P;
	}
	if (!N) return 0;
	const double Odds = std::clamp(1.4 - Sum / N / 30.0, 0.35, 1.35);
	const double Utvalg = 0.85 + 0.1 * static_cast<double>(std::count(Har.begin(), Har.end(), true));
	return static_cast<int>(std::lround((14 + 0.45 * Omdomme) * Lokaldata(Niva).Folk * Odds * Utvalg * (Reklame ? 1.4 : 1.0)));
}

int Spill::Faste() const
{
	int Sum = EierBygget ? 0 : Lokaldata(Niva).Husleie;
	for (const Ting& T : Tingene) Sum += Data(T.Type).Lonn;
	return Sum;
}

int Spill::StorsteGevinst() const
{
	double Mest = 0;
	for (const Ting& T : Tingene)
	{
		if (static_cast<int>(T.Type) >= AntallSpill) continue;
		Mest = std::max(Mest, Utfallene(T.Type, 10)[0].Gange * Data(T.Type).Innsats);
	}
	return static_cast<int>(Mest);
}

int Spill::TryggKasse() const
{
	const int Plasser = AntallPlasser();
	if (!Plasser) return 0;
	// Hver gjest spiller rundt 20 sekunder, så det er ikke alltid nok folk til alle plassene
	const double Belegg = std::min(0.8, VentetGjester() * 20.0 / Kveldslengde / Plasser);
	double Var = 0, Snitt = 0;
	for (const Ting& T : Tingene)
	{
		if (static_cast<int>(T.Type) >= AntallSpill) continue;
		const Tingdata& D = Data(T.Type);
		const int F = Fordel[static_cast<size_t>(T.Type)];
		const double Runder = Belegg * D.Plasser * Kveldslengde / D.Rundetid;
		Var += Runder * D.Innsats * D.Innsats * Varians(T.Type, F);
		Snitt += Runder * D.Innsats * F / 100.0;
	}
	const double Trengs = std::max(2.3 * std::sqrt(Var) - Snitt * 0.6, static_cast<double>(StorsteGevinst()));
	return static_cast<int>(std::ceil((Trengs + Faste()) / 100.0)) * 100;
}

bool Spill::NarBar(double X, double Y) const
{
	for (const Ting& T : Tingene)
	{
		if (T.Type == ETing::Bar && std::hypot(T.Sted.X + 0.5 - X, T.Sted.Y - Y) <= Barrekkevidde) return true;
	}
	return false;
}

void Spill::Plasspunkt(const Ting& T, int Plass, double& X, double& Y)
{
	const Tingdata& D = Data(T.Type);
	X = T.Sted.X - 0.5 + D.Bredde * (Plass + 0.5) / std::max(1, D.Plasser);
	Y = T.Sted.Y + 0.72;
}

// ---------------------------------------------------------------- kvelden

bool Spill::Aapne()
{
	if (Fase != EFase::Planlegg || !AntallPlasser()) return false;
	ForAapning = Lagre();
	Fase = EFase::Aapent;
	Tid = NesteGjest = Barkasse = 0;
	Kvelden = Regnskap();
	Kvelden.KasseFor = Kasse;
	Kvelden.OmdommeFor = Omdomme;
	return true;
}

void Spill::Tikk(double Sekunder)
{
	// Små, faste steg gir samme spill uansett fart og bildefrekvens
	for (double Igjen = Sekunder; Igjen > 1e-9 && Fase == EFase::Aapent; Igjen -= Tidssteg) Steg(std::min(Igjen, Tidssteg));
}

void Spill::Steg(double Dt)
{
	Tid += Dt;
	if (Tid < Kveldslengde - 8)
	{
		NesteGjest -= Dt;
		if (NesteGjest <= 0)
		{
			SlippInn();
			NesteGjest = (Kveldslengde - 8) / std::max(1, VentetGjester()) * (0.5 + Slump());
		}
	}
	for (size_t I = 0; I < Gjestene.size() && Fase == EFase::Aapent; ++I)
	{
		Gjest& G = Gjestene[I];
		if (Tid >= Kveldslengde && G.Tilstand != ETilstand::Ut) SendUt(G);
		G.Tid -= Dt;
		switch (G.Tilstand)
		{
		case ETilstand::TilSpill:
			Gaa(G, Dt);
			if (G.Vei.empty() && G.X == G.MaalX && G.Y == G.MaalY)
			{
				G.Tilstand = ETilstand::Spiller;
				G.Tid = Data(Finn(G.Ting)->Type).Rundetid * (0.6 + 0.4 * Slump());
			}
			break;
		case ETilstand::Spiller:
			if (G.Tid <= 0) SpillRunde(G);
			break;
		case ETilstand::Venter:
			Gaa(G, Dt);
			if (G.Tid <= 0) VelgSpill(G);
			break;
		case ETilstand::Ut:
			Gaa(G, Dt);
			break;
		}
	}
	if (Fase != EFase::Aapent) return;
	Gjestene.erase(std::remove_if(Gjestene.begin(), Gjestene.end(), [](const Gjest& G) { return G.Tilstand == ETilstand::Ut && G.Vei.empty() && G.X == G.MaalX && G.Y == G.MaalY; }), Gjestene.end());
	if (Tid >= Kveldslengde && Gjestene.empty()) GjorOpp();
}

void Spill::SlippInn()
{
	Gjest G;
	G.Id = NesteId++;
	G.X = G.MaalX = -1;
	G.Y = G.MaalY = Dorrad;
	G.Penger = static_cast<int>(500 + 2500 * Slump() * Slump()) * (1 + Niva);
	G.Maksrunder = 8 + static_cast<int>(12 * Slump());
	++Kvelden.Gjester;
	Gjestene.push_back(G);
	VelgSpill(Gjestene.back());
}

void Spill::VelgSpill(Gjest& G)
{
	// Alle ledige plasser er med i trekningen, og bord med god odds trekker flest
	struct Valg { Ting* T; int Plass; double Vekt; };
	std::vector<Valg> Alle;
	double Sum = 0;
	for (Ting& T : Tingene)
	{
		if (static_cast<int>(T.Type) >= AntallSpill || G.Penger < Data(T.Type).Innsats * 3) continue;
		for (size_t P = 0; P < T.Gjester.size(); ++P)
		{
			if (T.Gjester[P]) continue;
			const double V = 40.0 - Fordel[static_cast<size_t>(T.Type)];
			Alle.push_back({&T, static_cast<int>(P), V});
			Sum += V;
		}
	}
	if (Alle.empty())
	{
		if (G.Tilstand == ETilstand::Venter && G.Vei.empty() && G.X >= 0)
		{
			++Kvelden.Avviste;
			Hendelser.push_back({EHendelse::Avvist, G.X, G.Y, 0, 0});
			Omdomme = std::max(0.0, Omdomme - 0.25);
			SendUt(G);
			return;
		}
		// Går inn og ser etter en ledig plass litt til
		G.Tilstand = ETilstand::Venter;
		G.Tid = 5;
		G.Vei = {{0, Dorrad}};
		G.MaalX = 0.3 * Slump() - 0.15;
		G.MaalY = Dorrad + 0.6 * Slump() - 0.3;
		return;
	}
	double Trekk = Slump() * Sum;
	const Valg* V = &Alle.back();
	for (const Valg& K : Alle) if ((Trekk -= K.Vekt) <= 0) { V = &K; break; }
	V->T->Gjester[static_cast<size_t>(V->Plass)] = G.Id;
	G.Ting = V->T->Id;
	G.Plass = V->Plass;
	Plasspunkt(*V->T, V->Plass, G.MaalX, G.MaalY);
	const Lokale& L = Lokaldata(Niva);
	const Rute Fra{std::clamp(static_cast<int>(std::lround(G.X)), 0, L.B - 1), std::clamp(static_cast<int>(std::lround(G.Y)), 0, L.H - 1)};
	const int X = std::clamp(static_cast<int>(std::lround(G.MaalX)), V->T->Sted.X, V->T->Sted.X + Data(V->T->Type).Bredde - 1);
	G.Vei = FinnVei(Fra, {X, V->T->Sted.Y + 1});
	G.Tilstand = ETilstand::TilSpill;
}

void Spill::Gaa(Gjest& G, double Dt)
{
	double Igjen = Gangfart * Dt;
	while (Igjen > 0)
	{
		const double Tx = G.Vei.empty() ? G.MaalX : G.Vei.back().X;
		const double Ty = G.Vei.empty() ? G.MaalY : G.Vei.back().Y;
		const double Avstand = std::hypot(Tx - G.X, Ty - G.Y);
		if (Avstand > Igjen)
		{
			G.X += (Tx - G.X) / Avstand * Igjen;
			G.Y += (Ty - G.Y) / Avstand * Igjen;
			return;
		}
		G.X = Tx;
		G.Y = Ty;
		Igjen -= Avstand;
		if (G.Vei.empty()) return;
		G.Vei.pop_back();
	}
}

void Spill::SendUt(Gjest& G)
{
	const bool bInne = G.X >= 0;
	for (Ting& T : Tingene) for (int& P : T.Gjester) if (P == G.Id) P = 0;
	if (G.Runder > 0)
	{
		if (G.Humor >= 45) { ++Kvelden.Fornoyde; Omdomme = std::min(100.0, Omdomme + 0.30); }
		else if (G.Humor < 25)
		{
			++Kvelden.Sure;
			Omdomme = std::max(0.0, Omdomme - 0.20);
			Hendelser.push_back({EHendelse::Sur, G.X, G.Y, 0, 0});
		}
	}
	const Lokale& L = Lokaldata(Niva);
	const Rute Fra{std::clamp(static_cast<int>(std::lround(G.X)), 0, L.B - 1), std::clamp(static_cast<int>(std::lround(G.Y)), 0, L.H - 1)};
	G.Vei = bInne ? FinnVei(Fra, {0, Dorrad}) : std::vector<Rute>();
	G.MaalX = -1.0;
	G.MaalY = Dorrad;
	G.Tilstand = ETilstand::Ut;
}

bool Spill::Betal(int Belop, double X, double Y)
{
	if (Kasse >= Belop) { Kasse -= Belop; return true; }
	if (Gjeld == 0)
	{
		// Banken redder deg én gang om gangen
		const int Laan = std::max(5000, ((Belop - Kasse) / 1000 + 3) * 1000);
		Kasse += Laan;
		Gjeld = Laan + Laan / 5;
		Avdrag = (Gjeld + 4) / 5;
		Hendelser.push_back({EHendelse::Laan, X, Y, Laan, 0});
		Kasse -= Belop;
		return true;
	}
	Hendelser.push_back({EHendelse::Konkurs, X, Y, Belop, 0});
	Fase = EFase::Konkurs;
	return false;
}

void Spill::SpillRunde(Gjest& G)
{
	const Ting& T = *Finn(G.Ting);
	const Tingdata& D = Data(T.Type);
	const size_t Nr = static_cast<size_t>(T.Type);
	const int F = Fordel[Nr];
	double Gange = 0, Trekk = Slump();
	for (const Utfall& U : Utfallene(T.Type, F))
	{
		if (Trekk < U.Sjanse) { Gange = U.Gange; break; }
		Trekk -= U.Sjanse;
	}
	const int Gevinst = static_cast<int>(std::lround(D.Innsats * Gange));
	const bool bBar = NarBar(G.X, G.Y);

	Kasse += D.Innsats;
	Kvelden.Inn[Nr] += D.Innsats;
	G.Penger += Gevinst - D.Innsats;
	G.Netto += Gevinst - D.Innsats;
	++G.Runder;
	if (Gevinst > 0)
	{
		Kvelden.Ut[Nr] += Gevinst;
		if (!Betal(Gevinst, G.X, G.Y)) return;
	}
	if (Gange >= 8) Hendelser.push_back({EHendelse::Storgevinst, G.X, G.Y, Gevinst - D.Innsats, T.Id});
	else Hendelser.push_back({Gevinst > D.Innsats ? EHendelse::Gevinst : EHendelse::Innsats, G.X, G.Y, std::abs(Gevinst - D.Innsats), T.Id});

	// Å tape svir mer når oddsen er dårlig
	if (Gange >= 3) G.Humor += 25;
	else if (Gange > 0) G.Humor += 3;
	else G.Humor -= (2.0 + 0.45 * F) * (bBar ? 0.6 : 1.0);
	G.Humor = std::clamp(G.Humor, 0.0, 100.0);

	if (bBar && Slump() < 0.25)
	{
		const int Drikke = 40 + 10 * static_cast<int>(4 * Slump());
		Kasse += Drikke;
		Kvelden.Inn[static_cast<size_t>(ETing::Bar)] += Drikke;
		Hendelser.push_back({EHendelse::Bar, G.X, G.Y, Drikke, 0});
	}
	if (G.Humor < 15 || G.Penger < D.Innsats || G.Runder >= G.Maksrunder) SendUt(G);
	else G.Tid = D.Rundetid * (0.9 + 0.2 * Slump());
}

void Spill::Steng()
{
	if (Fase == EFase::Aapent) Tid = std::max(Tid, Kveldslengde);
}

void Spill::GjorOpp()
{
	Kvelden.Lonn = 0;
	for (const Ting& T : Tingene) Kvelden.Lonn += Data(T.Type).Lonn;
	Kvelden.Husleie = EierBygget ? 0 : Lokaldata(Niva).Husleie;
	// Avdraget først, så et lån som tas opp for å betale regningene ikke forfaller samme kveld
	Kvelden.Avdrag = std::clamp(Avdrag, 0, std::min(Gjeld, std::max(0, Kasse - Kvelden.Lonn - Kvelden.Husleie)));
	Gjeld -= Kvelden.Avdrag;
	Kasse -= Kvelden.Avdrag;
	if (!Betal(Kvelden.Lonn + Kvelden.Husleie, 0, 0)) return;
	Fase = EFase::Oppgjor;
	Hendelser.push_back({EHendelse::Stengt, 0, 0, 0, 0});
}

void Spill::NesteKveld()
{
	if (Fase != EFase::Oppgjor) return;
	++Kveld;
	Tid = 0;
	Reklame = false;
	Fase = EFase::Planlegg;
}

bool Spill::ProvIgjen()
{
	const std::string For = ForAapning;
	return !For.empty() && Last(For);
}

// ---------------------------------------------------------------- lagring

std::string Spill::Lagre() const
{
	std::ostringstream S;
	S << "kasino 1\n" << Kasse << ' ' << Kveld << ' ' << Niva << ' ' << Gjeld << ' ' << Avdrag << ' ' << Omdomme << ' ' << Reklame << ' ' << EierBygget << '\n';
	for (const int F : Fordel) S << F << ' ';
	S << '\n' << Tingene.size() << '\n';
	for (const Ting& T : Tingene) S << static_cast<int>(T.Type) << ' ' << T.Sted.X << ' ' << T.Sted.Y << '\n';
	return S.str();
}

bool Spill::Last(const std::string& Tekst)
{
	std::istringstream S(Tekst);
	std::string Merke;
	int Versjon = 0;
	size_t Antall = 0;
	Spill Ny(static_cast<std::uint32_t>(Terning()));
	S >> Merke >> Versjon >> Ny.Kasse >> Ny.Kveld >> Ny.Niva >> Ny.Gjeld >> Ny.Avdrag >> Ny.Omdomme >> Ny.Reklame >> Ny.EierBygget;
	for (int& F : Ny.Fordel) { S >> F; F = std::clamp(F, MinFordel, MaksFordel); }
	S >> Antall;
	if (!S || Merke != "kasino" || Versjon != 1 || Ny.Niva < 0 || Ny.Niva >= AntallLokaler || Ny.Kasse < 0 || Antall > 500) return false;
	const int Riktig = Ny.Kasse;
	Ny.Kasse = 1000000000;
	for (size_t I = 0; I < Antall; ++I)
	{
		int Type = -1;
		Rute R;
		S >> Type >> R.X >> R.Y;
		if (!S || Type < 0 || Type >= AntallTing || !Ny.Kjop(static_cast<ETing>(Type), R)) return false;
	}
	Ny.Kasse = Riktig;
	*this = Ny;
	return true;
}
}
