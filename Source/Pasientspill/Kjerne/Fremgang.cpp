#include "Fremgang.h"

#include <algorithm>
#include <charconv>
#include <system_error>

namespace kjerne
{

void Fremgang::Fullfort(const std::string& Pasient, int Prosent)
{
	int& B = Beste[Pasient];
	B = std::max(B, Prosent);
}

std::string Fremgang::Lagre() const
{
	std::string Ut = "tekst " + std::to_string(Tekststorrelse) + "\nhint " + (Hint ? "1" : "0") + "\n";
	for (const auto& [Id, Prosent] : Beste) Ut += "pasient " + Id + " " + std::to_string(Prosent) + "\n";
	return Ut;
}

Fremgang Fremgang::Last(const std::string& Fil)
{
	Fremgang F;
	std::vector<std::string> Ord(1);
	for (const char C : Fil + "\n")
	{
		if (C == ' ') Ord.emplace_back();
		else if (C != '\n') { if (C != '\r') Ord.back() += C; }
		else
		{
			F.LesLinje(Ord);
			Ord.assign(1, {});
		}
	}
	return F;
}

void Fremgang::LesLinje(const std::vector<std::string>& Ord)
{
	std::vector<int> Tall;
	const size_t Forste = Ord[0] == "pasient" ? 2 : 1;
	for (size_t I = Forste; I < Ord.size(); ++I)
	{
		int V = 0;
		const auto R = std::from_chars(Ord[I].data(), Ord[I].data() + Ord[I].size(), V);
		if (R.ec != std::errc() || R.ptr != Ord[I].data() + Ord[I].size()) return;
		Tall.push_back(V);
	}
	if (Ord[0] == "tekst" && Tall.size() == 1) Tekststorrelse = std::clamp(Tall[0], 0, 2);
	else if (Ord[0] == "hint" && Tall.size() == 1) Hint = Tall[0] != 0;
	else if (Ord[0] == "pasient" && Tall.size() == 1) Beste[Ord[1]] = std::clamp(Tall[0], 0, 100);
}

}
