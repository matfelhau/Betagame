// Tester markedet uten Unreal:  g++ -std=c++20 -O2 Tester/marked_test.cpp Source/Betagame/Kjerne/Marked.cpp -o /tmp/mt && /tmp/mt
#include "../Source/Betagame/Kjerne/Marked.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace kjerne;
static int Feil = 0;
#define SJEKK(X) do { if (!(X)) { std::printf("FEIL linje %d: %s\n", __LINE__, #X); ++Feil; } } while (0)

// Spiller n dager. Type 0: gjør ingenting, 1: fondet, 2: leser nyheter, 3: tilfeldig, 4: følger Rolf og Klara
// 5: en nybegynner som leser i 20 minutter, kjøper for halvparten på gode nyheter, selger på dårlige og ellers etter to timer
static double Spill(int Type, int Fro, int Dager, EVansk V = EVansk::Hard)
{
	Marked M; M.NyttSpill(Fro, V);
	Tilfeldig R; R.S = Fro;
	size_t Sett = M.Nyheter.size(), SettPost = 0;
	int64_t Ut[8] = {}; 
	if (Type == 1) M.Kjop(6, M.MaksKjop(6));
	const int64_t Slutt = M.Naa + Dager * 1440LL;
	while (M.Naa < Slutt)
	{
		M.Minutt();
		if (Type == 2)
		{
			// Bruker 8 minutter på å lese, handler bare på gode nyheter og holder i 60 minutter.
			for (; Sett < M.Nyheter.size() && M.Nyheter[Sett].Tid + 8 <= M.Naa; ++Sett)
			{
				const Nyhet& N = M.Nyheter[Sett];
				if (!M.Aapent() || N.Selskap < 0) continue;
				if (N.Retning > 0 && M.Kjop(N.Selskap, M.MaksKjop(N.Selskap)).empty()) Ut[N.Selskap] = M.Naa + 60;
				if (N.Retning < 0) M.Selg(N.Selskap, M.Pos[N.Selskap].Antall);
			}
		}
		if (Type == 5)
			for (; Sett < M.Nyheter.size() && M.Nyheter[Sett].Tid + 20 <= M.Naa; ++Sett)
			{
				const Nyhet& N = M.Nyheter[Sett];
				if (!M.Aapent() || N.Selskap < 0) continue;
				if (N.Retning > 0 && M.Kjop(N.Selskap, M.MaksKjop(N.Selskap) / 2).empty()) Ut[N.Selskap] = M.Naa + 120;
				if (N.Retning < 0) M.Selg(N.Selskap, M.Pos[N.Selskap].Antall);
			}
		if (Type == 3 && M.Aapent() && R.Sjanse(0.005)) { int I = R.Heltall(6); if (M.Kjop(I, M.MaksKjop(I) / 2).empty()) Ut[I] = M.Naa + 90; }
		if (Type == 4 && M.Aapent())
			for (; SettPost < M.Post.size(); ++SettPost)
			{
				const Epost& E = M.Post[SettPost];
				if ((E.Fra == "Ralph Emerson" || E.Fra == "Clara Moss") && E.Emne[0] == 'N' && M.Kjop(E.Selskap, M.MaksKjop(E.Selskap)).empty()) Ut[E.Selskap] = M.Naa + 2 * 1440 + 400;
			}
		for (int I = 0; I < 6; ++I)
			if (M.Pos[I].Antall && M.Naa >= Ut[I] && M.Aapent()) M.Selg(I, M.Pos[I].Antall);
	}
	return M.Formue() - M.StartBelop;
}

int main()
{
	Marked M; M.NyttSpill(1);
	SJEKK(Marked::Dato(M.Naa) == "Mon 2 Sep");
	SJEKK(Marked::Klokkeslett(M.Naa) == "08:55");
	SJEKK(M.SisteHandelsminutt() == ForhistorieDager * MinPerDag - 1);
	SJEKK(!M.Kjop(0, 1).empty());                       // stengt
	for (int K = 0; K < 6; ++K) M.Minutt();
	SJEKK(M.Aapent());
	SJEKK(Marked::KalenderFraHandel(M.SisteHandelsminutt()) == M.Naa);
	const double F = M.Formue();
	SJEKK(M.Kjop(0, M.MaksKjop(0)).empty());
	SJEKK(M.Kontanter >= 0 && std::fabs(M.Formue() - (F - 29)) < 3);
	SJEKK(!M.Kjop(0, 100).empty());
	SJEKK(!M.Selg(0, M.Pos[0].Antall + 1).empty());
	M.Pos[0].Stopp = M.Instr[0].Kurs * 2;               // utløses straks
	M.Minutt();
	SJEKK(M.Pos[0].Antall == 0 && M.Beskjeder.size() == 1 && M.Pos[0].Stopp == 0);
	SJEKK(M.Kjop(6, 50).empty() && M.Pos[6].Antall == 0); // fondet venter til stengetid
	SJEKK(std::fabs(M.Formue() - F) < 100);
	while (M.Aapent()) M.Minutt();
	SJEKK(M.Pos[6].Antall > 0);
	const int64_t FA = M.Pos[6].Antall;
	SJEKK(M.Selg(6, FA).empty() && !M.Selg(6, 1).empty());
	// Lagring gir nøyaktig samme fremtid
	auto D = M.Lagre();
	Marked N; SJEKK(N.Last(D));
	for (int K = 0; K < 5000; ++K) { M.Minutt(); N.Minutt(); }
	SJEKK(M.Formue() == N.Formue() && M.Instr[3].Kurs == N.Instr[3].Kurs && M.Nyheter.size() == N.Nyheter.size());
	D.resize(D.size() / 2); SJEKK(!N.Last(D));
	D.clear(); SJEKK(!N.Last(D));

	const char* Navn[] = {"passiv", "fond", "nyheter", "tilfeldig", "tips"};
	for (int T = 0; T < 5; ++T)
	{
		std::vector<double> R;
		for (int S = 1; S <= 60; ++S) R.push_back(20000 + Spill(T, S, 28));
		std::sort(R.begin(), R.end());
		std::printf("%-10s 28 dager: 10%%=%7.0f  median=%7.0f  90%%=%7.0f\n", Navn[T], R[6], R[30], R[54]);
	}
	for (int V = 0; V < 3; ++V)
		for (int Type : {5, 3})
			for (int Dager : {1, 3, 5, 28})
			{
				std::vector<double> R;
				for (int S = 1; S <= 60; ++S) R.push_back(Spill(Type, S, Dager, static_cast<EVansk>(V)));
				std::sort(R.begin(), R.end());
				const int Pluss = static_cast<int>(std::count_if(R.begin(), R.end(), [](double X) { return X > 0; })) * 100 / 60;
				std::printf("%-6s %-10s %2d dager: i pluss %3d%%, 10%%=%6.0f median=%6.0f 90%%=%6.0f\n", NivaaInfo(static_cast<EVansk>(V)).Navn, Type == 5 ? "nybegynner" : "tilfeldig", Dager, Pluss, R[6], R[30], R[54]);
				if (Type == 5 && Dager < 28) SJEKK(Pluss >= (V == 0 ? 85 : V == 1 ? 70 : 0)); // en nybegynner skal vanligvis tjene penger i starten
			}
	Marked K; K.NyttSpill(5);
	size_t N0 = K.Nyheter.size(); for (int I = 0; I < 28 * 1440; ++I) K.Minutt();
	std::printf("nyheter/uke %.1f, e-post/uke %.1f\n", (K.Nyheter.size() - N0) / 4.0, K.Post.size() / 4.0);
	std::printf(Feil ? "%d feil\n" : "Alt i orden\n", Feil);
	return Feil != 0;
}
