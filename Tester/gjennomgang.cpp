// Laster alle pasientene i Content/Kasus, sjekker alle henvisninger, og spiller hver av dem «alt riktig» og «alt feil».
// Kjør fra prosjektmappen:
//   g++ -std=c++17 -Wall -Wextra -Wshadow -Werror Tester/gjennomgang.cpp Source/Pasientspill/Kjerne/*.cpp -o /tmp/gjennomgang && /tmp/gjennomgang Content/Kasus
#include "../Source/Pasientspill/Kjerne/Fagord.h"
#include "testverktoy.h"

#include <algorithm>
#include <filesystem>

using namespace kjerne;

static void Skriv(const std::string& Hvor, Tekster& Meldinger)
{
	for (const std::string& M : Meldinger) std::printf("  FEIL %s: %s\n", Hvor.c_str(), M.c_str());
	Feil += static_cast<int>(Meldinger.size());
	Meldinger.clear();
}

static void Rapport(const char* Navn, const Okt& O)
{
	const Tilbakemelding T = O.Oppsummer();
	std::printf("  %s: %d %%, \"%s\", kl. %s. Alvorlig %zu, fanget opp %zu, glipp %zu, feil %zu. NEWS2 %d\n",
		Navn, T.Prosent, T.Tittel.c_str(), O.Klokkeslett().c_str(), T.Alvorlig.size(), T.Fanget.size(), T.Glipp.size(), T.Feil.size(), T.Newssum);
}

int main(int Antall, char** Argumenter)
{
	const std::filesystem::path Mappe = Antall > 1 ? Argumenter[1] : "Content/Kasus";
	Tekster Meldinger;
	std::vector<Ord> Ordliste;
	std::vector<Kilde> Kilder;
	LesOrdliste(LesTekst((Mappe / "ordliste.json").string()), Ordliste, Meldinger);
	Skriv("ordliste.json", Meldinger);
	LesKilder(LesTekst((Mappe / "kilder.json").string()), Kilder, Meldinger);
	Skriv("kilder.json", Meldinger);
	for (const Ord& O : Ordliste) if (!FinnId(Kilder, O.Kilde)) Meldinger.push_back("\"" + O.Navn + "\" har ukjent kilde \"" + O.Kilde + "\"");
	Skriv("ordliste.json", Meldinger);
	std::printf("%zu fagord, %zu kilder\n", Ordliste.size(), Kilder.size());

	std::vector<std::filesystem::path> Filer;
	for (const auto& F : std::filesystem::directory_iterator(Mappe))
	{
		const std::string Navn = F.path().filename().string();
		if (F.path().extension() == ".json" && Navn != "ordliste.json" && Navn != "kilder.json") Filer.push_back(F.path());
	}
	std::sort(Filer.begin(), Filer.end());
	int Pasienter = 0;
	for (const auto& Sti : Filer)
	{
		const std::string Navn = Sti.filename().string();
		const std::string Tekst = LesTekst(Sti.string());
		std::printf("\n%s\n", Navn.c_str());
		// Skrivereglene i oppskriften: ingen tankestrek og ingen piler
		for (const char* Tegn : {" \xE2\x80\x93 ", "\xE2\x80\x94", "\xE2\x86\x92"}) if (Tekst.find(Tegn) != std::string::npos) std::printf("  ADVARSEL: teksten har \"%s\"\n", Tegn);
		Pasient P;
		const bool Lest = LesPasient(Tekst, P, Meldinger);
		if (Lest) Valider(P, Kilder, Meldinger);
		if (P.Id + ".json" != Navn) Meldinger.push_back("id og filnavn er ulike");
		Skriv(Navn, Meldinger);
		if (!Lest) continue;
		++Pasienter;

		std::set<int> Fagord;
		for (const Sporsmal& S : P.Sporsmaal) for (const Bit& B : MerkFagord(S.Hvorfor, Ordliste)) Fagord.insert(B.Ord);
		for (const Maaling& M : P.Maalinger) for (const Bit& B : MerkFagord(M.Tolkning + " " + M.Slik, Ordliste)) Fagord.insert(B.Ord);
		for (const Funn& F : P.AlleFunn) for (const Bit& B : MerkFagord(F.Tekst + " " + F.Hvorfor, Ordliste)) Fagord.insert(B.Ord);
		std::printf("  %zu spørsmål, %zu målinger, %zu funn, %zu tiltak, %zu fagord fra ordlisten\n", P.Sporsmaal.size(), P.Maalinger.size(), P.AlleFunn.size(), P.AlleTiltak.size(), Fagord.size() - Fagord.count(-1));

		Okt Riktig(P, 7);
		SpillRiktig(Riktig);
		Rapport("alt riktig", Riktig);
		const Tilbakemelding God = Riktig.Oppsummer();
		SJEKK(Riktig.Fase() == EFase::Ferdig && God.Nivaa == ENivaa::Godt && God.Prosent == 100 && God.Alvorlig.empty() && God.Glipp.empty() && God.Feil.empty());

		Okt Galt(P, 7);
		SpillGalt(Galt);
		Rapport("alt feil", Galt);
		const Tilbakemelding Svak = Galt.Oppsummer();
		SJEKK(Galt.Fase() == EFase::Ferdig && Svak.Nivaa == ENivaa::Svakt && Svak.Prosent <= 15 && !Svak.Alvorlig.empty());
	}
	std::printf("\n%d pasienter, %d feil\n", Pasienter, Feil);
	return Feil != 0 || Pasienter == 0;
}
