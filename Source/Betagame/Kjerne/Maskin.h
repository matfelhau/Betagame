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
	uint32_t Flate = Farge(0xCFC8B6), Lys = Farge(0xF6F2E6), Skygge = Farge(0x918A77), Mork = Farge(0x2B2822);
	uint32_t Tittel1 = Farge(0x0D3B47), Tittel2 = Farge(0x3A9A96), TittelAv1 = Farge(0x77715F), TittelAv2 = Farge(0xA8A18E);
	uint32_t Papir = Farge(0xFCF8EE), Blekk = Farge(0x1D1B17), Svak = Farge(0x4A4538), Valg = Farge(0x14545F);
	uint32_t Pluss = Farge(0x14783E), Minus = Farge(0xB8321F), Knapp1 = Farge(0x2E9E5B), Knapp2 = Farge(0xCB4A35);
	uint32_t Graf = Farge(0x08141A), Rute = Farge(0x173039), GrafTekst = Farge(0xA9CBD0);
	uint32_t GrafPluss = Farge(0x52D68F), GrafMinus = Farge(0xFF6F5B), Gul = Farge(0xF5BC4B), Blaa = Farge(0x6FC3E8);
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

	void Start(uint64_t Fro, bool HoppOverOppstart = false);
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
	struct Dialog { std::string Tittel, Tekst; int Type = 0, Instr = -1; }; // type 1: bekreft nytt spill
	struct Sprett { std::string Tittel, Tekst; EProgram Program = EProgram::Epost; double Tid = 0; int Indeks = 0; };

	// Mus og lag
	bool Over(const Rekt& R) const;
	bool Trykket(const Rekt& R) const;   // knappen ble trykket ned her nå
	bool Klikket(const Rekt& R) const;   // trykket og sluppet på samme sted
	bool Holdt(const Rekt& R) const;
	int LagUnder(int X, int Y) const;

	// Byggeklosser
	void Hevet(const Rekt& R, uint32_t F, bool Inn = false);
	void Senket(const Rekt& R, uint32_t F);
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

	int Mx = 512, My = 384, Tx = -1, Ty = -1;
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
};

std::string Tall(double V, int Desimaler = 0);      // 1,234.50
std::string Dollar(double V);                       // $1,234
std::string Prosent(double Andel);                  // +1.2%
}
