// Markedet i spillet: kurser, nyheter, tips, handel og klokke.
// Ren C++ uten Unreal, slik at økonomien kan testes og balanseres utenfor motoren.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace kjerne
{
constexpr int AapnerMin = 9 * 60;
constexpr int StengerMin = 16 * 60 + 30;
constexpr int MinPerDag = StengerMin - AapnerMin; // 450 handelsminutter
constexpr int ForhistorieDager = 60;              // ferdig historikk når spillet starter
constexpr double StartKontanter = 20000.0;

struct Tilfeldig
{
	uint64_t S = 1;
	double Tall();                     // [0,1)
	double Normal();                   // snitt 0, avvik 1
	int Heltall(int Antall);           // [0,Antall)
	bool Sjanse(double P) { return Tall() < P; }
};

struct Instrument
{
	std::string Ticker, Navn, Bransje, Om;
	bool Fond = false;
	double Kurs = 100, Verdi = 100;    // Verdi er det markedet er på vei mot
	double Vol = 0.01, Vekst = 0;      // daglig svingning og trend
	double Hype = 0;                   // midlertidig oppblåst kurs (log)
	double Vekt = 0;                   // andel i fondet
	double Basis = 100;                // kurs da fondet ble startet
	std::vector<float> Historikk;      // én kurs per handelsminutt
};

struct Posisjon
{
	int64_t Antall = 0;
	double Snitt = 0;
	double Stopp = 0, Maal = 0, Varsel = 0; // 0 betyr av
	bool VarselOver = true;                 // varsle når kursen går over (ellers under)
};

struct Nyhet
{
	int64_t Tid = 0;          // kalenderminutt da spilleren får den
	int Handelsminutt = 0;    // plass på grafen
	int Selskap = -1;         // -1 gjelder hele markedet
	int Retning = 0;          // bare for etterkontroll, vises aldri
	std::string Tittel, Tekst, Kilde;
	bool Lest = false;
};

struct Epost
{
	int64_t Tid = 0;
	std::string Fra, Emne, Tekst;
	int Selskap = -1;
	bool Lest = false;
};

struct Handel
{
	int Handelsminutt = 0;
	int Instr = 0;
	int64_t Antall = 0;       // negativt er salg
	double Kurs = 0;
};

struct Fondsordre { int Instr = 0; double Belop = 0; int64_t Antall = 0; bool Kjop = true; };

struct Hendelse               // noe som skjer senere
{
	int64_t Tid = 0;
	int Type = 0;             // 0 selskapsnyhet, 1 markedsnyhet, 2 levér nyhet, 3 hype slutter
	int Selskap = -1;
	double Effekt = 0;
	Nyhet N;
};

enum class EOppgradering { Modem, Minne, Varsler, Antall };
struct Oppgradering { const char* Navn; const char* Kort; const char* Tekst; double Pris; };
const Oppgradering& OppgraderingInfo(EOppgradering O);

struct Beskjed { std::string Tittel, Tekst; int Instr = -1; };

class Marked
{
public:
	void NyttSpill(uint64_t Fro);
	void Minutt();                               // flytter klokken ett minutt

	// Klokke
	int64_t Naa = 0;                             // minutter siden epoke (mandag 10. juni 1996 kl. 00.00)
	bool Aapent() const;
	bool Handelsdag() const;
	static std::string Klokkeslett(int64_t T);
	static std::string Dato(int64_t T, bool MedUkedag = true);
	static int64_t KalenderFraHandel(int Handelsminutt);
	int SisteHandelsminutt() const { return static_cast<int>(Instr[0].Historikk.size()) - 1; }

	// Handel. Returnerer tom streng når det gikk bra, ellers en feilmelding.
	std::string Kjop(int I, int64_t Antall);
	std::string Selg(int I, int64_t Antall);
	int64_t MaksKjop(int I) const;
	static double Kurtasje(double Belop);
	bool KjopOppgradering(EOppgradering O);
	bool Har(EOppgradering O) const { return Oppgr[static_cast<int>(O)]; }

	double Formue() const;
	double DagStart(int I) const;                // sluttkurs forrige handelsdag
	double Endring(int I) const;                 // dagens endring i andel
	int UlesteNyheter() const;
	int UlestEpost() const;

	std::vector<Instrument> Instr;
	std::vector<Posisjon> Pos;
	std::vector<Nyhet> Nyheter;                  // nyeste sist
	std::vector<Epost> Post;
	std::vector<Handel> Handler;
	std::vector<Fondsordre> Fondsordrer;
	std::vector<Hendelse> Ko;
	std::vector<Beskjed> Beskjeder;              // hentes og tømmes av grensesnittet
	double Kontanter = 0;
	bool Oppgr[static_cast<int>(EOppgradering::Antall)] = {};
	Tilfeldig Rng;

	std::vector<uint8_t> Lagre() const;
	bool Last(const std::vector<uint8_t>& Data);

private:
	void KursMinutt();
	void Aapning();
	void Stenging();
	void PlanleggDag();
	void Utlos(const Hendelse& H);
	void LagSelskapsnyhet(int I, double Effekt, bool Vis);
	void LagMarkedsnyhet(double Effekt, bool Vis);
	void LagTips();
	void SendEpost(const std::string& Fra, const std::string& Emne, const std::string& Tekst, int Selskap = -1);
	void SjekkGrenser();
	void Leverer(Nyhet N);
	bool Forhistorie = false;
	template <class A> void Arkiver(A& Ar);
};
}
