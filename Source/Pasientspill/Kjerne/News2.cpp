#include "News2.h"

#include "Json.h"

#include <cmath>
#include <utility>
#include <vector>

namespace kjerne
{
namespace
{
/** Går oppover i tabellen: første rad der verdien er mindre enn eller lik grensen gir poengene. */
int Trapp(double V, const std::vector<std::pair<double, int>>& Trinn, int Over)
{
	for (const auto& [Grense, Poeng] : Trinn) if (V <= Grense) return Poeng;
	return Over;
}
}

const std::array<NewsRad, 7>& NewsRader()
{
	static const std::array<NewsRad, 7> Rader{{
		{"rf", {U8(u8"12–20"), U8(u8"9–11"), U8(u8"21–24"), U8(u8"8 eller mindre, 25 eller mer")}},
		{"spo2", {"96 eller mer", U8(u8"94–95"), U8(u8"92–93"), "91 eller mindre"}},
		{"oksygen", {"luft", "", U8(u8"får oksygen"), ""}},
		{"bt", {U8(u8"111–219 systolisk"), U8(u8"101–110"), U8(u8"91–100"), "90 eller mindre, 220 eller mer"}},
		{"puls", {U8(u8"51–90"), U8(u8"41–50, 91–110"), U8(u8"111–130"), "40 eller mindre, 131 eller mer"}},
		{"bevissthet", {U8(u8"våken og klar"), "", "", U8(u8"ny forvirring, eller reagerer bare på tale, smerte eller ikke i det hele tatt")}},
		{"temp", {U8(u8"36,1–38,0"), U8(u8"35,1–36,0, 38,1–39,0"), "39,1 eller mer", "35,0 eller mindre"}},
	}};
	return Rader;
}

int NewsPoeng(const std::string& Id, const Verdi& V)
{
	const double Hel = std::round(V.Tall);
	if (Id == "rf") return Trapp(Hel, {{8, 3}, {11, 1}, {20, 0}, {24, 2}}, 3);
	if (Id == "spo2") return Trapp(Hel, {{91, 3}, {93, 2}, {95, 1}}, 0);
	if (Id == "oksygen") return V.Kode == "oksygen" ? 2 : 0;
	if (Id == "bt") return Trapp(Hel, {{90, 3}, {100, 2}, {110, 1}, {219, 0}}, 3);
	if (Id == "puls") return Trapp(Hel, {{40, 3}, {50, 1}, {90, 0}, {110, 1}, {130, 2}}, 3);
	if (Id == "bevissthet") return V.Kode == "A" ? 0 : 3;
	// Temperaturen regnes i tideler, så 38,0 og 38,1 alltid havner på hver sin side
	if (Id == "temp") return Trapp(std::round(V.Tall * 10), {{350, 3}, {360, 1}, {380, 0}, {390, 1}}, 2);
	return -1;
}

int NewsTrinn(int Sum, bool EnMedTre)
{
	return Sum >= 7 ? 3 : Sum >= 5 || EnMedTre ? 2 : Sum >= 1 ? 1 : 0;
}

std::string NewsRaad(int Sum, bool EnMedTre)
{
	// Etter Dokumenter/FAG.md, «Respons i kommunen»
	if (Sum >= 7) return U8(u8"Kontakt lege umiddelbart, eventuelt 113. Bli hos pasienten, og mål hele tiden.");
	if (Sum >= 5) return U8(u8"Kontakt lege umiddelbart, eventuelt 113. Mål minst hver time, og tenk på sepsis.");
	if (EnMedTre) return U8(u8"Én måling gir 3 poeng alene. Kontakt lege for vurdering, og mål minst hver time.");
	if (Sum >= 1) return U8(u8"Mål minst hver 4. til 6. time. Vurder om lege skal kontaktes.");
	return U8(u8"Mål minst hver 12. time. Ring ved bekymring.");
}

}
