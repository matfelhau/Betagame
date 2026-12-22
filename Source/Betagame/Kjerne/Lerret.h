// Tegneflaten til skjermen i spillet: 1600 x 900 punkter, glatte skrifter, runde former og bilder.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace kjerne
{
constexpr int SkjermB = 1600, SkjermH = 900;

struct Rekt
{
	int X = 0, Y = 0, B = 0, H = 0;
	bool Inni(int Mx, int My) const { return Mx >= X && My >= Y && Mx < X + B && My < Y + H; }
	Rekt Krymp(int D) const { return {X + D, Y + D, B - 2 * D, H - 2 * D}; }
	Rekt Snitt(const Rekt& R) const;
};

enum class ESkrift { Liten, LitenFet, Normal, Fet, Stor, Svaer, AvisSvaer, AvisTittel, AvisTekst, Antall };
// Rekkefølgen er den samme som i Verktoy/pakk.py. Programikonene ligger som stor og liten annenhver gang.
enum class EBilde { Bakgrunn, BakgrunnUskarp, Megler, MeglerS, Nyheter, NyheterS, Epost, EpostS, Butikk, ButikkS, Maskin, MaskinS, Disk, DiskS, Fiber, Minne, Kursvakt, Logo, Antall = Logo + 7 };

constexpr uint32_t Farge(uint32_t Rgb) { return 0xFF000000u | Rgb; }
uint32_t Bland(uint32_t A, uint32_t B, double T);

class Lerret
{
public:
	Lerret() : P(SkjermB * SkjermH, 0xFF000000u) {}
	bool LastData(const std::vector<uint8_t>& Data);

	void Klipp(const Rekt& R) { K = R.Snitt({0, 0, SkjermB, SkjermH}); }
	void IngenKlipp() { K = {0, 0, SkjermB, SkjermH}; }
	const Rekt& Klippet() const { return K; }

	void Fyll(const Rekt& R, uint32_t F);
	void FyllAlfa(const Rekt& R, uint32_t F, double A);
	void Rund(const Rekt& R, int Radius, uint32_t F, double A = 1);              // glatte hjørner
	void RundKant(const Rekt& R, int Radius, uint32_t F, double A = 1);          // én punkts kant
	void RundOvergang(const Rekt& R, int Radius, uint32_t Topp, uint32_t Bunn);
	void RundBilde(const Rekt& R, int Radius, EBilde B, uint32_t Tone, double A); // utsnitt av et fullskjermsbilde, farget
	void Skygge(const Rekt& R, int Radius, int Myk, double A);                   // bare utenfor R
	void Prikk(double X, double Y, double Radius, uint32_t F, double A = 1);
	void Ramme(const Rekt& R, uint32_t F);
	void Vannrett(int X0, int X1, int Y, uint32_t F, int Prikk = 0);
	void Loddrett(int X, int Y0, int Y1, uint32_t F, int Prikk = 0);
	void Linje(double X0, double Y0, double X1, double Y1, uint32_t F, double Bredde = 1.0);
	void Trekant(int X, int Y, int Str, bool Opp, uint32_t F);
	void Bilde(EBilde B, int X, int Y, double A = 1);
	void BildeStr(EBilde B, int& Bredde, int& Hoyde) const;

	void Tekst(ESkrift S, int X, int Y, const std::string& T, uint32_t F);       // Y er toppen av linjen
	void TekstH(ESkrift S, int XHoyre, int Y, const std::string& T, uint32_t F); // høyrejustert
	void TekstM(ESkrift S, const Rekt& R, const std::string& T, uint32_t F);     // midtstilt
	void TekstKutt(ESkrift S, int X, int Y, int MaksB, const std::string& T, uint32_t F);
	int TekstAvsnitt(ESkrift S, const Rekt& R, const std::string& T, uint32_t F, int Ekstra = 2, bool Mal = false); // gir høyden
	int Bredde(ESkrift S, const std::string& T) const;
	int LinjeH(ESkrift S) const;

	const std::vector<uint32_t>& Punkter() const { return P; } // BGRA

private:
	struct Glyf { int16_t B = 0, H = 0, Venstre = 0, Opp = 0; std::vector<uint8_t> A; };
	struct Tegn { int16_t Frem = 0; Glyf G[4]; }; // Frem i 1/64 punkt, og én glyf per kvart punkt
	static double Dekning(const Rekt& R, int Radius, int X, int Y);
	struct Skrift { int Opp = 0, Ned = 0; Tegn T[256]; };
	struct Bildedata { int B = 0, H = 0; std::vector<uint32_t> P; };
	void Punkt(int X, int Y, uint32_t F, double A);
	std::vector<uint32_t> P;
	std::vector<Skrift> Skrifter;
	std::vector<Bildedata> Bilder;
	Rekt K{0, 0, SkjermB, SkjermH};
};
}
