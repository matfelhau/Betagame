// Reglene i kasinospillet. Ren C++ uten Unreal, slik at de kan testes for seg selv.
#pragma once

#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace kasino
{
enum class ETing { Automat, Blackjack, Rulett, Bar };
constexpr int AntallTing = 4;
constexpr int AntallSpill = 3; // de første tingene er spill med odds
constexpr int MinFordel = 2, MaksFordel = 30;
constexpr double Kveldslengde = 75.0; // sekunder i normal fart
constexpr double Barrekkevidde = 3.5; // ruter

struct Tingdata
{
	int Pris, Bredde, Plasser, Innsats, Lonn;
	double Rundetid;
};
const Tingdata& Data(ETing Type);

struct Lokale
{
	int B, H, Husleie, Pris; // Pris er hva det koster å flytte hit
	double Folk;
};
constexpr int AntallLokaler = 3;
const Lokale& Lokaldata(int Niva);
constexpr int Byggpris = 200000; // hele bygget, målet med spillet

struct Rute
{
	int X = 0, Y = 0;
	bool operator==(const Rute& A) const { return X == A.X && Y == A.Y; }
};
constexpr int Dorrad = 1; // døren står alltid i venstre vegg

struct Ting
{
	int Id = 0;
	ETing Type = ETing::Automat;
	Rute Sted;
	std::vector<int> Gjester; // én per plass, 0 er ledig
};

enum class ETilstand { TilSpill, Spiller, Venter, Ut };
struct Gjest
{
	int Id = 0;
	double X = 0, Y = 0;
	std::vector<Rute> Vei; // neste rute ligger sist
	double MaalX = 0, MaalY = 0;
	ETilstand Tilstand = ETilstand::Venter;
	int Ting = 0, Plass = 0;
	int Penger = 0, Netto = 0, Runder = 0, Maksrunder = 0;
	double Humor = 70, Tid = 0;
};

enum class EHendelse { Innsats, Gevinst, Storgevinst, Bar, Sur, Avvist, Stengt, Laan, Konkurs };
struct Hendelse
{
	EHendelse Type;
	double X, Y;
	int Belop, Ting;
};

enum class EFase { Planlegg, Aapent, Oppgjor, Konkurs };

struct Regnskap
{
	std::array<int, AntallTing> Inn{}, Ut{};
	int Lonn = 0, Husleie = 0, Avdrag = 0;
	int Gjester = 0, Fornoyde = 0, Sure = 0, Avviste = 0;
	int KasseFor = 0;
	double OmdommeFor = 0;
	int Resultat() const;
};

enum class EPlassfeil { Ingen, Opptatt, Stenger, Raad, Utenfor };

class Spill
{
public:
	explicit Spill(std::uint32_t Fro = 1);

	int Kasse = 10000, Kveld = 1, Niva = 0, Gjeld = 0, Avdrag = 0;
	double Omdomme = 30, Tid = 0;
	bool Reklame = false, EierBygget = false;
	EFase Fase = EFase::Planlegg;
	std::array<int, AntallSpill> Fordel{12, 12, 12}; // husfordel i prosent
	std::vector<Ting> Tingene;
	std::vector<Gjest> Gjestene;
	std::vector<Hendelse> Hendelser; // tømmes av den som viser spillet
	Regnskap Kvelden;

	// Planlegging
	EPlassfeil KanStaa(ETing Type, Rute Sted, int Flytter = 0) const;
	bool Kjop(ETing Type, Rute Sted);
	bool Flytt(int Id, Rute Sted);
	bool Selg(int Id);
	static int Salgspris(ETing Type) { return Data(Type).Pris * 7 / 10; }
	bool KjopReklame();
	int Reklamepris() const;
	bool Utvid();
	bool KjopBygget();
	bool Aapne();

	void Tikk(double Sekunder);
	void Steng(); // gjestene går, og kvelden gjøres opp
	void NesteKveld();
	bool ProvIgjen(); // tilbake til rett før dørene åpnet

	int AntallPlasser() const;
	int VentetGjester() const;
	int Faste() const; // lønn og husleie
	int StorsteGevinst() const;
	int TryggKasse() const; // så mye bør ligge igjen for å tåle en uheldig kveld
	const Ting* Finn(int Id) const;
	const Ting* PaaRute(Rute R) const;
	bool NarBar(double X, double Y) const;
	static void Plasspunkt(const Ting& T, int Plass, double& X, double& Y);

	std::string Lagre() const;
	bool Last(const std::string& Tekst);

private:
	std::mt19937 Terning;
	double NesteGjest = 0, Barkasse = 0;
	int NesteId = 1;
	std::string ForAapning;

	double Slump() { return std::uniform_real_distribution<double>(0.0, 1.0)(Terning); }
	std::vector<Rute> FinnVei(Rute Fra, Rute Til) const;
	std::vector<bool> Sperret(int Unntatt = 0) const;
	void Steg(double Dt);
	void SlippInn();
	void VelgSpill(Gjest& G);
	void Gaa(Gjest& G, double Dt);
	void SpillRunde(Gjest& G);
	void SendUt(Gjest& G);
	bool Betal(int Belop, double X, double Y);
	void GjorOpp();
};
}
