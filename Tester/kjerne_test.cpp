// g++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Wconversion Tester/kjerne_test.cpp Source/Kasinospill/Kjerne/Kasino.cpp -o /tmp/kasinotest && /tmp/kasinotest
#include "../Source/Kasinospill/Kjerne/Kasino.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>

using namespace kasino;

static int Feil = 0;
static void Sjekk(bool bOk, const char* Hva)
{
	if (!bOk) ++Feil;
	std::printf("%s %s\n", bOk ? "OK  " : "FEIL", Hva);
}

static bool KjopEtSted(Spill& S, ETing Type)
{
	const Lokale& L = Lokaldata(S.Niva);
	// Annenhver rad, slik at det alltid er plass til gjestene
	for (int Y = 0; Y + 1 < L.H; Y += 2) for (int X = 1; X < L.B; ++X) if (S.Kjop(Type, {X, Y})) return true;
	return false;
}

static void SpillKveld(Spill& S)
{
	S.Aapne();
	while (S.Fase == EFase::Aapent) S.Tikk(1.0);
}

struct Utfall { double Kasse = 0, Lan = 0, Konkurs = 0, Verdi = 0, Niva = 0, Bygg = 0; };
// Reserve er hvor mange ganger den trygge kassen spilleren holder igjen
static Utfall Kjor(int Kvelder, int Fordel, double Reserve, int Forsok = 200)
{
	Utfall U;
	for (int I = 0; I < Forsok; ++I)
	{
		Spill S(static_cast<unsigned>(I + 1));
		S.Fordel.fill(Fordel);
		bool bLan = false;
		for (int K = 0; K < Kvelder && S.Fase == EFase::Planlegg; ++K)
		{
			const auto Raad = [&](int Pris) { return S.Kasse - Pris >= Reserve * S.TryggKasse(); };
			if (Raad(Byggpris)) S.KjopBygget();
			if (S.Niva + 1 < AntallLokaler && Raad(Lokaldata(S.Niva + 1).Pris)) S.Utvid();
			for (int N = 0; N < 40; ++N)
			{
				const int Nr = static_cast<int>(S.Tingene.size());
				if (S.AntallPlasser() * 2.2 > S.VentetGjester() && Nr > 4) break;
				const ETing T = Nr < 5 ? ETing::Automat : Nr % 5 == 0 ? ETing::Blackjack : Nr % 5 == 1 ? ETing::Bar : Nr % 5 == 2 ? ETing::Rulett : ETing::Automat;
				if (!Raad(Data(T).Pris) || !KjopEtSted(S, T)) break;
			}
			SpillKveld(S);
			bLan |= S.Gjeld > 0;
			S.NesteKveld();
		}
		U.Kasse += S.Kasse; U.Lan += bLan; U.Konkurs += S.Fase == EFase::Konkurs; U.Niva += S.Niva; U.Bygg += S.EierBygget;
		U.Verdi += S.Kasse - S.Gjeld;
		for (const Ting& T : S.Tingene) U.Verdi += Data(T.Type).Pris;
	}
	for (double* D : {&U.Kasse, &U.Lan, &U.Konkurs, &U.Verdi, &U.Niva, &U.Bygg}) *D /= Forsok;
	return U;
}

int main()
{
	{
		Spill S;
		Sjekk(!S.Aapne(), "kan ikke åpne uten spill");
		Sjekk(S.Kjop(ETing::Automat, {3, 0}) && S.Kasse == 9000, "kjøp trekker pengene");
		Sjekk(!S.Kjop(ETing::Automat, {3, 0}), "to ting får ikke stå på samme rute");
		Sjekk(S.KanStaa(ETing::Automat, {3, 1}) != EPlassfeil::Ingen, "plassen foran må være fri");
		Sjekk(S.KanStaa(ETing::Automat, {0, Dorrad}) != EPlassfeil::Ingen, "døren må være fri");
		Sjekk(S.KanStaa(ETing::Blackjack, {9, 2}) == EPlassfeil::Utenfor, "bordet må få plass");
		Sjekk(S.Kjop(ETing::Blackjack, {5, 2}) && S.Flytt(S.Tingene[1].Id, {6, 2}) && S.Tingene[1].Sted.X == 6, "flytting er gratis og kan overlappe seg selv");
		const int For = S.Kasse;
		Sjekk(S.Selg(S.Tingene[1].Id) && S.Kasse == For + 2800, "salg gir 70 prosent");
		const std::string L = S.Lagre();
		Spill T;
		Sjekk(T.Last(L) && T.Lagre() == L, "lagring og lasting gir samme spill");
		Sjekk(!T.Last("tull") && T.Lagre() == L, "ødelagt lagring endrer ingenting");
		S.Kjop(ETing::Bar, {4, 4});
		const int Kasse0 = S.Kasse;
		SpillKveld(S);
		Sjekk(S.Fase == EFase::Oppgjor && S.Kvelden.Gjester > 5 && S.Gjestene.empty(), "kvelden slutter med oppgjør");
		Sjekk(S.Gjeld > 0 || S.Kasse - Kasse0 == S.Kvelden.Resultat(), "regnskapet stemmer med kassen");
		bool bLedig = true;
		for (const Ting& A : S.Tingene) for (const int G : A.Gjester) bLedig &= G == 0;
		Sjekk(bLedig, "alle plasser er ledige etterpå");
		S.NesteKveld();
		Sjekk(S.Fase == EFase::Planlegg && S.Kveld == 2, "neste kveld");
	}
	{
		// Husfordelen skal stemme over tid
		double Inn = 0, Ut = 0;
		for (unsigned I = 1; I < 400; ++I)
		{
			Spill S(I);
			S.Kasse = 1000000;
			for (int K = 0; K < 6; ++K) KjopEtSted(S, ETing::Automat);
			SpillKveld(S);
			Inn += S.Kvelden.Inn[0]; Ut += S.Kvelden.Ut[0];
		}
		std::printf("     målt husfordel %.1f %%\n", 100 * (1 - Ut / Inn));
		Sjekk(std::abs(1 - Ut / Inn - 0.12) < 0.02, "husfordelen er den som vises");
	}
	{
		int Lan = 0, Konkurs = 0;
		for (unsigned I = 1; I < 300; ++I)
		{
			Spill S(I);
			S.Kasse = 40000;
			KjopEtSted(S, ETing::Rulett); KjopEtSted(S, ETing::Rulett); KjopEtSted(S, ETing::Blackjack);
			S.Kasse = 300;
			for (int K = 0; K < 3 && S.Fase == EFase::Planlegg; ++K) { S.Kasse = std::min(S.Kasse, 300); SpillKveld(S); Lan += S.Gjeld > 0; S.NesteKveld(); }
			if (S.Fase == EFase::Konkurs) { ++Konkurs; if (!S.ProvIgjen() || S.Fase != EFase::Planlegg) ++Feil; }
		}
		std::printf("     tom kasse: lån %d, konkurs %d\n", Lan, Konkurs);
		Sjekk(Lan > 0 && Konkurs > 0, "tom kasse gir først lån, så konkurs, og kvelden kan prøves igjen");
	}
	std::printf("\nkvelder fordel reserve |  kasse   verdi  lån  konkurs  lokale  bygg\n");
	for (const int K : {5, 12, 25, 40}) for (const int F : {3, 8, 12, 16, 22, 30}) for (const double R : {0.0, 1.0})
	{
		const Utfall U = Kjor(K, F, R, 100);
		std::printf("%5d %6d %7.1f  | %7.0f %7.0f %4.0f%% %5.0f%% %6.1f %5.0f%%\n", K, F, R, U.Kasse, U.Verdi, 100 * U.Lan, 100 * U.Konkurs, U.Niva, 100 * U.Bygg);
	}
	const Utfall Trygg = Kjor(8, 12, 1.0), Vaagal = Kjor(8, 12, 0.0), Gjerrig = Kjor(12, 30, 1.0), Snill = Kjor(12, 2, 1.0), Middels = Kjor(12, 14, 1.0);
	Sjekk(Trygg.Konkurs < 0.01 && Trygg.Lan < 0.10, "en forsiktig nybegynner går nesten aldri tom");
	Sjekk(Trygg.Verdi > 13000, "en forsiktig nybegynner tjener penger");
	Sjekk(Vaagal.Lan > Trygg.Lan * 2, "å bruke hele kassen er merkbart farligere");
	Sjekk(Middels.Verdi > Gjerrig.Verdi && Middels.Verdi > Snill.Verdi, "middels odds lønner seg best");
	std::printf("\n%d feil\n", Feil);
	return Feil != 0;
}
