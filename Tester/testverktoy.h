#pragma once
#include "../Source/Pasientspill/Kjerne/Okt.h"
#include <cstdio>
#include <fstream>
#include <sstream>

inline int Feil = 0;
#define SJEKK(X) do { if (!(X)) { std::printf("FEIL %s:%d: %s\n", __FILE__, __LINE__, #X); ++Feil; } } while (0)

inline std::string LesTekst(const std::string& Sti)
{
	std::ifstream F(Sti, std::ios::binary);
	std::stringstream S;
	S << F.rdbuf();
	return S.str();
}

/** Nummeret på det første riktige (eller gale) valget. */
inline int FinnValg(const std::vector<kjerne::Valg>& Alle, bool Riktig)
{
	for (size_t I = 0; I < Alle.size(); ++I) if (Alle[I].Riktig == Riktig) return static_cast<int>(I);
	return kjerne::Okt::Ingen;
}

template <typename T>
int Nr(const std::vector<T>& Alle, const std::string& Id)
{
	for (size_t I = 0; I < Alle.size(); ++I) if (Alle[I].Id == Id) return static_cast<int>(I);
	return kjerne::Okt::Ingen;
}

/** Gjør alt slik det bør gjøres. */
inline void SpillRiktig(kjerne::Okt& O)
{
	using namespace kjerne;
	const Pasient& P = O.P;
	O.GaaInn();
	for (size_t I = 0; I < P.Ser.size(); ++I) O.Se(static_cast<int>(I));
	for (size_t Runde = 0; Runde < P.Sporsmaal.size(); ++Runde) // spørsmål kan låse opp andre spørsmål
	{
		for (size_t I = 0; I < P.Sporsmaal.size(); ++I) if (P.Sporsmaal[I].God && !O.HarSpurt(static_cast<int>(I))) O.Spor(static_cast<int>(I));
	}
	for (size_t I = 0; I < P.Maalinger.size(); ++I)
	{
		O.Maal(static_cast<int>(I));
		const int Poeng = NewsPoeng(P.Maalinger[I].Id, O.Avlest(P.Maalinger[I].Id)->V);
		if (Poeng >= 0) SJEKK(O.SettPoeng(P.Maalinger[I].Id, Poeng));
	}
	O.VelgMistanke(FinnValg(P.Mistanke, true));
	O.VelgHast(FinnValg(P.Hast, true));
	for (const bool Forst : {true, false})
	{
		for (size_t I = 0; I < P.AlleTiltak.size(); ++I)
		{
			const Tiltak& T = P.AlleTiltak[I];
			if (T.Forst == Forst && (T.Type == ETiltak::Viktig || T.Type == ETiltak::Nyttig)) SJEKK(O.Utfor(static_cast<int>(I)).empty());
		}
	}
	O.RingLegen();
	for (const auto& B : P.Isbar) O.VelgIsbar(FinnValg(B, true));
	O.Avslutt();
}

/** Ser og måler ingenting, og velger galt der det går. */
inline void SpillGalt(kjerne::Okt& O)
{
	using namespace kjerne;
	const Pasient& P = O.P;
	O.GaaInn();
	for (size_t I = 0; I < P.Sporsmaal.size(); ++I) if (!P.Sporsmaal[I].God) O.Spor(static_cast<int>(I));
	for (size_t I = 0; I < P.AlleTiltak.size(); ++I)
	{
		const ETiltak T = P.AlleTiltak[I].Type;
		if (T == ETiltak::Unodig || T == ETiltak::Skadelig) O.Utfor(static_cast<int>(I));
	}
	O.VelgMistanke(FinnValg(P.Mistanke, false));
	O.VelgHast(FinnValg(P.Hast, false));
	O.RingLegen();
	for (const auto& B : P.Isbar) O.VelgIsbar(FinnValg(B, false));
	O.Avslutt();
}
