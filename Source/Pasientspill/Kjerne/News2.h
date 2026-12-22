#pragma once
// NEWS2, skala 1. Poengene følger tabellen i Dokumenter/OPPSKRIFT.md.
#include <array>
#include <string>

namespace kjerne
{

struct Verdi
{
	std::string Visning;
	double Tall = 0;     // blodtrykk: systolisk
	double Dia = 0;
	std::string Kode;    // bevissthet: A, C, V, P eller U. oksygen: luft eller oksygen
};

/** Én rad i poengtabellen. Grenser[2] er teksten for verdiene som gir 2 poeng, og er tom når ingen verdi gjør det. */
struct NewsRad { const char* Id; std::array<std::string, 4> Grenser; };

/** De sju målingene som gir poeng, i den rekkefølgen de vises. */
const std::array<NewsRad, 7>& NewsRader();

/** Målinger som ikke er med i NEWS2 gir -1. */
int NewsPoeng(const std::string& Id, const Verdi& V);

/** Hva poengene betyr for sykepleieren. EnMedTre: minst én enkeltmåling ga 3 poeng. */
std::string NewsRaad(int Sum, bool EnMedTre);

/** Fargetrinnet 0 til 3 for summen, etter samme grenser som rådet. */
int NewsTrinn(int Sum, bool EnMedTre);

}
