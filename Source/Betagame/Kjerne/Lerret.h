// Tegneflaten til skjermen i spillet: 1024 x 768 punkter, punktskrifter og bilder.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace kjerne
{
constexpr int SkjermB = 1024, SkjermH = 768;

struct Rekt
{
	int X = 0, Y = 0, B = 0, H = 0;
	bool Inni(int Mx, int My) const { return Mx >= X && My >= Y && Mx < X + B && My < Y + H; }
	Rekt Krymp(int D) const { return {X + D, Y + D, B - 2 * D, H - 2 * D}; }
	Rekt Snitt(const Rekt& R) const;
};

enum class ESkrift { Liten, LitenFet, Normal, Fet, Stor, Svaer, AvisSvaer, AvisStor, AvisIngress, AvisTekst, Kode, Antall };
// Rekkefølgen er den samme som i Verktoy/pakk.py. Programikonene ligger som stor og liten annenhver gang.
enum class EBilde { Bakgrunn, Megler, MeglerS, Nyheter, NyheterS, Epost, EpostS, Butikk, ButikkS, Maskin, MaskinS, Disk, DiskS, Modem, Minne, Kursvakt, Antall };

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
	void Overgang(const Rekt& R, uint32_t Fra, uint32_t Til, bool Loddrett = false); // rutet, som på 256 farger
	void Ramme(const Rekt& R, uint32_t F);
	void Vannrett(int X0, int X1, int Y, uint32_t F, int Prikk = 0);
	void Loddrett(int X, int Y0, int Y1, uint32_t F, int Prikk = 0);
	void Linje(double X0, double Y0, double X1, double Y1, uint32_t F, double Bredde = 1.0);
	void Trekant(int X, int Y, int Str, bool Opp, uint32_t F);
	void Bilde(EBilde B, int X, int Y, bool Skygge = false);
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
	struct Tegn { int16_t Frem = 0, B = 0, H = 0, Venstre = 0, Opp = 0; std::vector<uint8_t> Bit; };
	struct Skrift { int Opp = 0, Ned = 0; Tegn T[256]; };
	struct Bildedata { int B = 0, H = 0; std::vector<uint32_t> P; };
	void Punkt(int X, int Y, uint32_t F, double A);
	std::vector<uint32_t> P;
	std::vector<Skrift> Skrifter;
	std::vector<Bildedata> Bilder;
	Rekt K{0, 0, SkjermB, SkjermH};
};
}
