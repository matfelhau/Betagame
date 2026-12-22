#include "Fagord.h"

#include <set>

namespace kjerne
{
namespace
{
bool ErNorsk(const std::string& S, size_t I) { return static_cast<unsigned char>(S[I]) == 0xC3; } // første byte i æ, ø, å, é og lignende
bool ErEnkel(char C) { return (C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') || (C >= '0' && C <= '9'); }

/** Små bokstaver, også for Æ, Ø og Å. Lengden i byte er den samme. */
std::string Smaa(std::string S)
{
	for (size_t I = 0; I < S.size(); ++I)
	{
		const unsigned char C = static_cast<unsigned char>(S[I]);
		if (C >= 'A' && C <= 'Z') S[I] = static_cast<char>(C + 32);
		else if (I > 0 && ErNorsk(S, I - 1) && C >= 0x80 && C <= 0x9E && C != 0x97) S[I] = static_cast<char>(C + 32);
	}
	return S;
}

bool Bokstavgrense(const std::string& S, size_t I)
{
	const bool For = I > 0 && (ErEnkel(S[I - 1]) || (I > 1 && ErNorsk(S, I - 2)));
	const bool Etter = I < S.size() && (ErEnkel(S[I]) || ErNorsk(S, I));
	return !(For && Etter);
}
}

std::vector<Bit> MerkFagord(const std::string& Tekst, const std::vector<Ord>& Ordliste)
{
	struct Form { std::string Tekst; int Ord; };
	std::vector<Form> Former;
	for (size_t I = 0; I < Ordliste.size(); ++I)
	{
		Former.push_back({Smaa(Ordliste[I].Navn), static_cast<int>(I)});
		for (const std::string& O : Ordliste[I].Ogsa) Former.push_back({Smaa(O), static_cast<int>(I)});
	}

	const std::string Lav = Smaa(Tekst);
	std::vector<Bit> Ut;
	std::set<int> Brukt;
	size_t Start = 0;
	for (size_t P = 0; P < Lav.size();)
	{
		const Form* Best = nullptr;
		if (Bokstavgrense(Lav, P))
		{
			for (const Form& F : Former)
			{
				if (!F.Tekst.empty() && Lav.compare(P, F.Tekst.size(), F.Tekst) == 0 && Bokstavgrense(Lav, P + F.Tekst.size())
					&& (!Best || F.Tekst.size() > Best->Tekst.size())) Best = &F;
			}
		}
		if (!Best) { ++P; continue; }
		const size_t Slutt = P + Best->Tekst.size();
		if (Brukt.insert(Best->Ord).second)
		{
			if (P > Start) Ut.push_back({Tekst.substr(Start, P - Start), -1});
			Ut.push_back({Tekst.substr(P, Slutt - P), Best->Ord});
			Start = Slutt;
		}
		P = Slutt;
	}
	if (Start < Tekst.size()) Ut.push_back({Tekst.substr(Start), -1});
	return Ut;
}

}
