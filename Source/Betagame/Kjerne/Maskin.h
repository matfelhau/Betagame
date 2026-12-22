// Datamaskinen spilleren sitter ved: skrivebord, vinduer og programmer.
// Får mus og taster inn, og tegner et ferdig skjermbilde hver gang Oppdater kalles.
#pragma once
#include "Lerret.h"
#include "Marked.h"
#include <deque>

namespace kjerne
{
// Alle fargene på skrivebordet. Bytt disse for å gi maskinen et annet utseende.
struct Tema
{
	uint32_t Flate = Farge(0x161922), Panel = Farge(0x1D212C), Felt = Farge(0x282D3B), Strek = Farge(0x2D3342), Lys = Farge(0xFFFFFF);
	uint32_t Blekk = Farge(0xE8EBF3), Svak = Farge(0x98A1B5), Avslaatt = Farge(0x5B6377), Valg = Farge(0x8EA2FF), ValgFlate = Farge(0x2A3150);
	uint32_t Pluss = Farge(0x3FD68F), Minus = Farge(0xFF7272), Knapp1 = Farge(0x178A54), Knapp2 = Farge(0xC93E45), Mork = Farge(0x0B0D13);
	uint32_t Graf = Farge(0x11141C), Rute = Farge(0x1E2330), Gul = Farge(0xF5BE52), Blaa = Farge(0x7FB4FF);
};

enum class EProgram { Megler, Nyheter, Epost, Butikk, Antall };
enum class ELyd { Klikk, Kjop, Salg, Beskjed, Feil, Epost, Oppstart };
enum class ETast { Mellomrom, Slett, Escape, Enter };

class Maskin
{
public:
	Marked M;
	Lerret L;
	Tema T;

	void Start(uint64_t Fro, bool HoppOverOppstart = false, EVansk V = EVansk::Hard);
	void StartMedValg(uint64_t Fro, bool HoppOverOppstart = false); // spør om vanskelighetsgrad først
	bool Fortsett(const std::vector<uint8_t>& Lagret);
	void Oppdater(double Dt); // sekunder

	void MusFlytt(int X, int Y) { Hendelser.push_back({0, X, Y}); }
	void MusVenstre(bool bNede) { Hendelser.push_back({1, bNede, 0}); }
	void MusHoyre(bool bNede) { Hendelser.push_back({2, bNede, 0}); }
	void MusHjul(int Steg) { Hendelser.push_back({3, Steg, 0}); }
	void Tast(ETast Ta) { Hendelser.push_back({4, static_cast<int>(Ta), 0}); }
	void Siffer(int S) { Hendelser.push_back({5, S, 0}); }

	void Aapne(EProgram P);
	bool ErAapen(EProgram P) const { return Vinduer[static_cast<int>(P)].Aapen; }

	bool StarterOpp() const { return OppstartTid > 0; }

	// Spillmotoren tømmer disse hver gang skjermen er tegnet.
	std::vector<ELyd> Lyder;
	bool OnskerLagring = false, OnskerAvslutning = false;

private:
	struct Hendelse { int Type, A, B; };
	struct Vindu { std::string Tittel; EBilde Ikon = EBilde::MeglerS; Rekt R, Foer; int MinB = 300, MinH = 200; bool Aapen = false, Nede = false, Full = false; };
	struct Menyvalg { std::string Tekst; int Id = 0; bool Paa = true; };
	struct Meny { bool Aapen = false; int X = 0, Y = 0, B = 0; double Kurs = 0; std::vector<Menyvalg> Valg; };
	struct Dialog { std::string Tittel, Tekst; int Type = 0, Instr = -1; }; // type 1: nytt spill, 2: første spill (kan ikke avbrytes)
	struct Sprett { std::string Tittel, Tekst; EProgram Program = EProgram::Epost; double Tid = 0; int Indeks = 0; };

	// Mus og lag
	bool Over(const Rekt& R) const;
	bool Trykket(const Rekt& R) const;   // knappen ble trykket ned her nå
	bool Klikket(const Rekt& R) const;   // trykket og sluppet på samme sted
	bool Holdt(const Rekt& R) const;
	int LagUnder(int X, int Y) const;

	// Byggeklosser
	void Kort(const Rekt& R, uint32_t F);                    // avrundet flate
	void Flytende(const Rekt& R);                            // meny, boble eller dialog med skygge
	bool Knapp(const Rekt& R, const std::string& Tk, bool Valgt = false, bool Paa = true, uint32_t F = 0, uint32_t Tf = 0, ESkrift S = ESkrift::Normal);
	void Rullefelt(const Rekt& R, int& Rull, int Totalt);

	void Oppstart();
	void Skrivebord();
	void Oppgavelinje();
	void Startmeny();
	void TegnVindu(int I);
	void TegnMegler(const Rekt& R);
	void TegnGraf(const Rekt& R);
	void TegnHandel(const Rekt& R);
	void TegnNyheter(const Rekt& R);
	void TegnEpost(const Rekt& R);
	void TegnButikk(const Rekt& R);
	void TegnMeny();
	void MenyValgt(int Id);
	void TegnDialog();
	void TegnNivaavalg();
	void TegnOpplaering();
	Rekt Opplaeringskort() const;
	void TegnSprett();
	void Peker();
	void Handle(bool Kjop, int64_t Antall);
	void VisGraf(int I);
	void SettUtsnitt(int Dager);
	void Si(const std::string& Tittel, const std::string& Tekst, int Type = 0, int Instr = -1);
	void Nullstill();

	Vindu Vinduer[static_cast<int>(EProgram::Antall)];
	std::vector<int> Rekke;               // bakerst først
	std::deque<Hendelse> Hendelser;
	std::deque<Dialog> Dialoger;
	Meny Hoyreklikk;
	bool StartAapen = false;
	Sprett Ballong;

	int Mx = 800, My = 450, Tx = -1, Ty = -1;
	bool Ned = false, NyNed = false, NyOpp = false, HNyOpp = false, Dobbel = false;
	int Hjul = 0, Lag = 0, VarmtLag = 0, TrykkLag = -1;
	double Klokke = 0, SisteKlikk = -1;
	int SisteX = 0, SisteY = 0;
	int DraVindu = -1, StrekkVindu = -1, DraX = 0, DraY = 0;

	double OppstartTid = 0;
	int Fart = 1, FartFoer = 1;
	bool Spoler = false;
	double Rest = 0;

	// Megleren
	int Valgt = 0;
	int64_t Antall = 10;
	bool NyttTall = true;
	double Hoyre = 0, MinPerPx = 1, YMin = 0, YMaks = 0;
	int YInstr = -1;
	bool Folg = true, DraGraf = false, FlyttetGraf = false, Stolper = true;
	int DraLinje = 0;                     // 1 stopp, 2 mål, 3 varsel
	int Utsnitt = 1;
	std::string Status;
	double StatusTid = 0;
	bool StatusFeil = false;

	int NyValgt = -1, NyRull = 0, PostValgt = -1, PostRull = 0, ButikkRull = 0;
	size_t SettNyheter = 0, SettPost = 0;
	double Laergevinst = 0;
};

std::string Tall(double V, int Desimaler = 0);      // 1,234.50
std::string Dollar(double V);                       // $1,234
std::string Prosent(double Andel);                  // +1.2%
}
