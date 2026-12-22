// Spiller gjennom skrivebordet uten Unreal og lagrer skjermbilder.
//   g++ -std=c++20 -O2 Tester/maskin_test.cpp Source/Betagame/Kjerne/*.cpp -o /tmp/ms && /tmp/ms Content/Maskin/maskin.dat /tmp
#include "../Source/Betagame/Kjerne/Maskin.h"
#include "skjermbilde.h"
#include <chrono>
#include <cmath>
using namespace kjerne;
static int Feil = 0;
#define SJEKK(X) do { if (!(X)) { std::printf("FEIL linje %d: %s\n", __LINE__, #X); ++Feil; } } while (0)

int main(int, char** A)
{
	static Maskin S;
	SJEKK(!S.L.LastData({1, 2, 3}));
	SJEKK(S.L.LastData(LesFil(A[1])));
	const std::string Ut = A[2];
	auto Gaa = [&](double Sek) { for (double T = 0; T < Sek; T += 1 / 30.0) S.Oppdater(1 / 30.0); };
	auto Klikk = [&](int X, int Y) { S.MusFlytt(X, Y); S.Oppdater(1 / 30.0); S.MusVenstre(true); S.MusVenstre(false); Gaa(0.15); };
	auto Dra = [&](int X, int Y, int X1, int Y1) { S.MusFlytt(X, Y); S.MusVenstre(true); Gaa(0.1); for (int I = 1; I <= 8; ++I) { S.MusFlytt(X + (X1 - X) * I / 8, Y + (Y1 - Y) * I / 8); S.Oppdater(1 / 30.0); } S.MusVenstre(false); Gaa(0.1); };

	S.Start(7);
	Gaa(0.9); SkrivPpm(S.L, Ut + "/0-oppstart.ppm");
	Gaa(1.0); SkrivPpm(S.L, Ut + "/1-oppstart2.ppm");
	Gaa(2.0);
	SJEKK(S.ErAapen(EProgram::Megler));
	SkrivPpm(S.L, Ut + "/2-megler.ppm");
	Klikk(1400, 800);                                   // boblen åpner e-posten
	SJEKK(S.ErAapen(EProgram::Epost) && S.M.Post[0].Lest == false);
	SkrivPpm(S.L, Ut + "/3-epost.ppm");
	Klikk(64, 170);                                    // tredje program: ikke nok minne
	SJEKK(!S.ErAapen(EProgram::Nyheter));
	SkrivPpm(S.L, Ut + "/4-minne.ppm");
	S.Tast(ETast::Enter); Gaa(0.1);
	Klikk(1273, 111);                                  // lukk e-posten
	SJEKK(!S.ErAapen(EProgram::Epost));
	Gaa(6);
	SJEKK(S.M.Aapent());
	S.Tast(ETast::Mellomrom); Gaa(0.1);
	const int64_t Naa = S.M.Naa; Gaa(2); SJEKK(S.M.Naa == Naa); // pause
	S.Siffer(5); S.Siffer(0); Gaa(0.1);
	Klikk(1330, 397);                                   // Kjøp
	SJEKK(S.M.Pos[0].Antall == 50);
	S.MusFlytt(850, 450); S.MusHjul(3); Gaa(0.5);
	Dra(700, 400, 950, 400);                           // bakover i tid
	SkrivPpm(S.L, Ut + "/5-dratt.ppm");
	Klikk(700, 560); SkrivPpm(S.L, Ut + "/6-meny.ppm");
	S.Tast(ETast::Escape); Gaa(0.1);
	Klikk(1061, 154);                                   // Uke
	S.M.Pos[0].Stopp = S.M.Instr[0].Kurs * 0.98; S.M.Pos[0].Maal = S.M.Instr[0].Kurs * 1.02;
	S.MusFlytt(800, 480); Gaa(0.5);
	SkrivPpm(S.L, Ut + "/7-uke.ppm");
	S.Tast(ETast::Mellomrom);
	S.M.Kontanter += 60000;
	for (int I = 0; I < 3; ++I) SJEKK(S.M.KjopOppgradering(static_cast<EOppgradering>(I)));
	SJEKK(!S.M.KjopOppgradering(EOppgradering::Fiber));
	for (int I = 0; I < 4000; ++I) S.M.Minutt();
	S.M.Beskjeder.clear();
	S.Aapne(EProgram::Nyheter); Gaa(0.2); SkrivPpm(S.L, Ut + "/8-nyheter.ppm");
	S.Aapne(EProgram::Butikk); Gaa(0.2); SkrivPpm(S.L, Ut + "/9-butikk.ppm");
	const auto Lagret = S.M.Lagre();
	SJEKK(S.Fortsett(Lagret));
	SJEKK(S.M.Har(EOppgradering::Minne));
	Gaa(5.2);
	// Første spill: velg Easy og gå gjennom hele opplæringen
	S.StartMedValg(11, true); Gaa(0.3); SkrivPpm(S.L, Ut + "/a-valg.ppm");
	Klikk(800, 330);
	SJEKK(S.M.Vansk == EVansk::Easy && S.M.Leksjon == 0);
	const int64_t Foer = S.M.Naa; Gaa(3); SJEKK(S.M.Naa == Foer); // klokken venter mens man leser
	SkrivPpm(S.L, Ut + "/b-laer0.ppm");
	Klikk(935, 816); SJEKK(S.M.Leksjon == 1); SkrivPpm(S.L, Ut + "/b-laer1.ppm");
	Klikk(1406, 874); Gaa(3); SJEKK(S.M.Leksjon == 2);
	Gaa(12); SkrivPpm(S.L, Ut + "/b-laer2.ppm");
	Klikk(64, 171); Gaa(0.2);
	for (int I = 0; I < 5 && S.M.Leksjon == 2; ++I) Klikk(390, 140 + 66 * I);
	SJEKK(S.M.Leksjon == 3); SkrivPpm(S.L, Ut + "/b-laer3.ppm");
	const int Ls = S.M.Laerselskap;
	Klikk(1541, 41 + 0); S.Aapne(EProgram::Megler); Gaa(0.2);
	Klikk(250, 180 + 96 * Ls); SkrivPpm(S.L, Ut + "/b-laer3b.ppm");
	Klikk(1443, 272); Klikk(1344, 384); Gaa(0.2);
	SJEKK(S.M.Leksjon == 4 && S.M.Pos[static_cast<size_t>(Ls)].Antall > 0);
	Klikk(1312, 874); Gaa(4); SkrivPpm(S.L, Ut + "/b-laer4.ppm");
	Klikk(1410, 617); Klikk(1477, 384); Gaa(0.2);
	SJEKK(S.M.Leksjon == 5); SkrivPpm(S.L, Ut + "/b-laer5.ppm");
	std::printf("opplaeringen ga %.0f\n", S.M.Formue() - S.M.StartBelop);
	Klikk(935, 816); SJEKK(S.M.Leksjon == -1);
	while (S.M.Aapent()) S.M.Minutt();
	S.M.Minutt(); SJEKK(S.M.Post.back().Fra == "Your broker");
	S.Aapne(EProgram::Epost); Gaa(0.2); Klikk(420, 170); SkrivPpm(S.L, Ut + "/c-rapport.ppm");
	// Tilfeldig klikking skal aldri krasje
	Tilfeldig R; R.S = 3;
	for (int I = 0; I < 6000; ++I)
	{
		S.MusFlytt(R.Heltall(1600), R.Heltall(900));
		if (R.Sjanse(0.3)) S.MusVenstre(R.Sjanse(0.5));
		if (R.Sjanse(0.05)) S.MusHoyre(false);
		if (R.Sjanse(0.1)) S.MusHjul(R.Heltall(7) - 3);
		if (R.Sjanse(0.05)) S.Tast(static_cast<ETast>(R.Heltall(4)));
		if (R.Sjanse(0.05)) S.Siffer(R.Heltall(10));
		S.Oppdater(0.02);
		SJEKK(std::isfinite(S.M.Kontanter));
	}
	const auto T0 = std::chrono::steady_clock::now();
	Gaa(3);
	std::printf("%.2f ms per bilde\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count() / 90);
	std::printf(Feil ? "%d feil\n" : "Alt i orden\n", Feil);
	return Feil != 0;
}
