// Tester NEWS2, JSON-leseren, fagordene, lagringen og en hel gjennomspilling med Tester/testpasient.json.
// Kjør fra prosjektmappen:
//   g++ -std=c++17 -Wall -Wextra -Wshadow -Werror Tester/kjerne_test.cpp Source/Pasientspill/Kjerne/*.cpp -o /tmp/kjerne_test && /tmp/kjerne_test
#include "../Source/Pasientspill/Kjerne/Fagord.h"
#include "../Source/Pasientspill/Kjerne/Fremgang.h"
#include "../Source/Pasientspill/Kjerne/Json.h"
#include "testverktoy.h"

using namespace kjerne;

static const std::vector<Kilde> Kilder = {{"k1", "En", "U", "https://example.no", "2026-12-22"}, {"k2", "To", "U", "https://example.no", "2026-12-22"}};

static void TestNews()
{
	const auto Tall = [](const char* Id, double V) { Verdi T; T.Tall = V; return NewsPoeng(Id, T); };
	struct Grense { const char* Id; double Under; int PoengUnder; double Over; int PoengOver; };
	// Hver rad er de to verdiene på hver side av en grense i tabellen
	const std::vector<Grense> Grenser = {
		{"rf", 8, 3, 9, 1}, {"rf", 11, 1, 12, 0}, {"rf", 20, 0, 21, 2}, {"rf", 24, 2, 25, 3},
		{"spo2", 91, 3, 92, 2}, {"spo2", 93, 2, 94, 1}, {"spo2", 95, 1, 96, 0},
		{"bt", 90, 3, 91, 2}, {"bt", 100, 2, 101, 1}, {"bt", 110, 1, 111, 0}, {"bt", 219, 0, 220, 3},
		{"puls", 40, 3, 41, 1}, {"puls", 50, 1, 51, 0}, {"puls", 90, 0, 91, 1}, {"puls", 110, 1, 111, 2}, {"puls", 130, 2, 131, 3},
		{"temp", 35.0, 3, 35.1, 1}, {"temp", 36.0, 1, 36.1, 0}, {"temp", 38.0, 0, 38.1, 1}, {"temp", 39.0, 1, 39.1, 2}};
	for (const Grense& G : Grenser)
	{
		SJEKK(Tall(G.Id, G.Under) == G.PoengUnder);
		SJEKK(Tall(G.Id, G.Over) == G.PoengOver);
	}
	Verdi K;
	for (const char* Kode : {"C", "V", "P", "U"}) { K.Kode = Kode; SJEKK(NewsPoeng("bevissthet", K) == 3); }
	K.Kode = "A"; SJEKK(NewsPoeng("bevissthet", K) == 0);
	K.Kode = "luft"; SJEKK(NewsPoeng("oksygen", K) == 0);
	K.Kode = "oksygen"; SJEKK(NewsPoeng("oksygen", K) == 2);
	SJEKK(Tall("blodsukker", 3) == -1);
	// Poengtabellen spilleren ser, har tekst for akkurat de poengene målingen kan gi
	for (const NewsRad& R : NewsRader())
	{
		std::set<int> Mulige;
		for (int V = 0; V < 3000; ++V) { Verdi T; T.Tall = V / 10.0; T.Kode = V % 2 ? "A" : R.Id == std::string("oksygen") ? "oksygen" : "C"; Mulige.insert(NewsPoeng(R.Id, T)); }
		for (int I = 0; I < 4; ++I) SJEKK(R.Grenser[static_cast<size_t>(I)].empty() == !Mulige.count(I));
	}
	SJEKK(NewsTrinn(0, false) == 0 && NewsTrinn(4, false) == 1 && NewsTrinn(3, true) == 2 && NewsTrinn(5, false) == 2 && NewsTrinn(6, true) == 2 && NewsTrinn(7, false) == 3);
	SJEKK(NewsRaad(4, false) != NewsRaad(5, false) && NewsRaad(6, false) != NewsRaad(7, false) && NewsRaad(3, false) != NewsRaad(3, true));
}

static void TestJson()
{
	Json J;
	std::string F;
	SJEKK(LesJson("\xEF\xBB\xBF{\"a\": [1, -2.5e1, true, null, \"x\\n\\u00e5\\ud83d\\ude00\"]}", J, F));
	SJEKK(J.Finn("a")->Liste[1].Tall == -25 && J.Finn("a")->Liste[4].Tekst == "x\n\xC3\xA5\xF0\x9F\x98\x80" && !J.Finn("b"));
	SJEKK(LesJson("{\n\"a\":1,\n\"b\":2}", J, F) && J.Finn("b")->Linje == 3);
	const std::vector<std::pair<const char*, const char*>> Gale = {
		{"", "linje 1"}, {"{\n\"a\": 1\n\"b\": 2}", "linje 3"}, {"[1,]", "linje 1"}, {"{\"a\":1,}", "linje 1"}, {"[1, 2", "linje 1"}, {"\"abc", "avsluttet"},
		{"\"a\nb\"", "linjeskift"}, {"{\"a\":1,\"a\":2}", "to ganger"}, {"[01]", "linje 1"}, {"[1.]", "linje 1"}, {"[+1]", "linje 1"}, {"[tru]", "ukjent verdi"},
		{"[1] 2", "slutten"}, {"\"\\x\"", "ukjent tegn"}, {"\"\\u12\"", "ugyldig"}, {"\"\\ud83d\"", "ugyldig"}, {"\"\\", "ukjent tegn"}, {"{a:1}", "feltnavn"}, {"{\"a\" 1}", "kolon"}, {"[1e999]", "for stort"}};
	for (const auto& [Tekst, Ventet] : Gale)
	{
		SJEKK(!LesJson(Tekst, J, F));
		if (F.find(Ventet) == std::string::npos) { std::printf("FEIL: \"%s\" ga \"%s\", ventet \"%s\"\n", Tekst, F.c_str(), Ventet); ++Feil; }
	}
	SJEKK(!LesJson(std::string(100000, '['), J, F));
}

/** Bytter ut litt av testpasienten, og ser at feilen blir funnet. */
static void Odelagt(const std::string& Fil, const std::string& Fra, const std::string& Til, const std::string& Ventet)
{
	const size_t Sted = Fil.find(Fra);
	SJEKK(Sted != std::string::npos);
	if (Sted == std::string::npos) return;
	std::string Ny = Fil;
	Ny.replace(Sted, Fra.size(), Til);
	Pasient P;
	Tekster Meldinger;
	const bool Ok = LesPasient(Ny, P, Meldinger) && Valider(P, Kilder, Meldinger);
	bool Funnet = false;
	for (const std::string& M : Meldinger) Funnet = Funnet || M.find(Ventet) != std::string::npos;
	if (Ok || !Funnet) { std::printf("FEIL: \"%s\" ble ikke meldt\n", Ventet.c_str()); for (const std::string& M : Meldinger) std::printf("   %s\n", M.c_str()); ++Feil; }
}

static void TestValidering(const std::string& Fil)
{
	Odelagt(Fil, "\"apning\"", "\"aapning\"", "mangler \"apning\"");
	Odelagt(Fil, "\"apning\"", "\"aapning\"", "ukjent felt \"aapning\"");
	Odelagt(Fil, "\"alder\": 80", "\"alder\": \"80\"", "et tall");
	Odelagt(Fil, "23:55", "24:00", "08:10");
	Odelagt(Fil, "\"uttrykk\": \"glad\"", "\"uttrykk\": \"sint\"", "sint");
	Odelagt(Fil, "[\"uklar\"]", "[\"uklart\"]", "ukjent funn");
	Odelagt(Fil, "\"funn\": [\"nytt\"], ", "", "kan aldri oppdages");
	Odelagt(Fil, "\"krever\": [\"hvor\"]", "\"krever\": [\"naar\"]", "kan aldri stilles");
	Odelagt(Fil, "\"kilde\": \"k2\"", "\"kilde\": \"k3\"", "ukjent kilde");
	Odelagt(Fil, "\"visning\": \"38,2\"", "\"visning\": \"38,3\"", "ikke samme tall");
	Odelagt(Fil, "\"riktig\": true", "\"riktig\": false", "ett riktig");
	Odelagt(Fil, "\"gir_tilstand\": \"rolig\"", "\"gir_tilstand\": \"sovende\"", "ukjent tilstand");
	Odelagt(Fil, "\"krever_maling\": [\"temp\"]", "\"krever_maling\": [\"vekt\"]", "krever ukjent");
	Odelagt(Fil, "\"id\": \"spo2\"", "\"id\": \"rf\"", "to ganger");
}

static void TestSpill(const Pasient& P)
{
	{
		Okt O(P, 1);
		O.Maal(0); O.Spor(0); O.RingLegen();
		SJEKK(O.Fase() == EFase::Rom && !O.Avlest("rf") && O.Klokkeslett() == "23.55");
		O.GaaInn();
		SJEKK(O.SisteReplikk().Tekst == "Hvor er jeg?" && O.SisteReplikk().Uttrykk == "forvirret");
		SJEKK(!O.KanSporres(1) && O.FinnHint("snakk") == "Hvem kjenner ham?" && O.FinnHint("mal").empty());
		SJEKK(O.FinnMerHjelp("mal").empty() && O.FinnMerHjelp("snakk").find(P.Sporsmaal[1].Tekst) == std::string::npos); // røper ikke et spørsmål som er låst
		O.Spor(1);
		SJEKK(!O.HarFunn("nytt"));
		O.Spor(0); O.Spor(0);                                  // samme spørsmål koster bare tid én gang
		SJEKK(O.Minutt() == 23 * 60 + 57 && O.HarFunn("uklar"));
		O.Spor(1);
		SJEKK(O.HarFunn("nytt") && O.SisteReplikk().Hvem == "parorende" && O.SisteReplikk().Uttrykk == "forvirret" && O.FinnHint("snakk") == "Ta deg tid.");

		const int Puls = Nr(P.Maalinger, "puls");
		SJEKK(!O.SettPoeng("puls", 1));                        // ikke målt ennå
		O.Maal(Puls);
		SJEKK(!O.SettPoeng("puls", 0) && O.Poeng("puls") == 0 && O.SettPoeng("puls", 1) && O.Poengsum() == Okt::Ingen);
		SJEKK(!O.Utfor(Nr(P.AlleTiltak, "prove")).empty() && !O.HarGjort(Nr(P.AlleTiltak, "prove"))); // krever temperatur
		SJEKK(O.Utfor(Nr(P.AlleTiltak, "trygg")).empty() && O.SisteEndring() == "Han slapper av." && O.SisteReplikk().Tekst == "Takk.");
		SJEKK(O.Avlest("puls")->V.Visning == "96");              // gammel avlesning står til man måler igjen
		O.Maal(Puls);
		SJEKK(O.Avlest("puls")->V.Visning == "84" && O.Poeng("puls") == Okt::Ingen && O.SettPoeng("puls", 0));
		SJEKK(O.Klokkeslett() == "00.03");
		O.RingLegen();
		SJEKK(O.Fase() == EFase::Hos);                         // må vurdere først
	}
	{
		Okt O(P, 1);
		SpillRiktig(O);
		const Tilbakemelding T = O.Oppsummer();
		SJEKK(O.Fase() == EFase::Ferdig && T.Nivaa == ENivaa::Godt && T.Prosent == 100 && T.Tittel == "Godt");
		SJEKK(T.Alvorlig.empty() && T.Glipp.empty() && T.Feil.empty() && T.Newssum == 5 && T.News.size() == 7);
	}
	{
		// Summen vises først når alle sju poengene er riktige
		Okt O(P, 1);
		O.GaaInn();
		for (size_t I = 0; I < P.Maalinger.size(); ++I)
		{
			O.Maal(static_cast<int>(I));
			O.SettPoeng(P.Maalinger[I].Id, 3);
		}
		SJEKK(O.Poengsum() == Okt::Ingen && O.ErFeil("rf") && !O.ErFeil("bevissthet"));
		for (const Maaling& M : P.Maalinger) O.SettPoeng(M.Id, NewsPoeng(M.Id, M.Maalt));
		SJEKK(O.Poengsum() == 5 && O.HarTreer());
	}
	{
		Okt O(P, 1);
		SpillGalt(O);
		const Tilbakemelding T = O.Oppsummer();
		SJEKK(T.Nivaa == ENivaa::Svakt && T.Prosent == 0 && T.Alvorlig.size() == 2); // skadelig tiltak, og «trygg» ble ikke gjort
		SJEKK(T.Alvorlig[0].Tittel == "Gi sovemedisin");
		SJEKK(T.Feil.size() == 1 + 1 + 1 + 5 + 1);              // hast, mistanke, unødvendig, ISBAR og ledende spørsmål
	}
	{
		// For lav hast er alvorlig, og ett skadelig tiltak kan aldri gi beste tittel
		Okt O(P, 1);
		O.GaaInn();
		O.VelgMistanke(0);
		O.VelgHast(Nr(P.Hast, "dag"));
		O.Maal(Nr(P.Maalinger, "temp"));
		SJEKK(!O.SettPoeng("temp", 2));
		O.Utfor(Nr(P.AlleTiltak, "prove"));
		O.Utfor(Nr(P.AlleTiltak, "trygg"));
		O.RingLegen();
		O.Maal(0);
		SJEKK(O.Fase() == EFase::Isbar && !O.Avlest("rf"));     // samtalen med legen stenger resten
		const Tilbakemelding T = O.Oppsummer();
		SJEKK(T.Alvorlig.size() == 1 && T.Alvorlig[0].Tittel.find("Vent til i morgen") != std::string::npos);
		SJEKK(!T.Feil.empty() && T.Feil[0].Tittel.find("kommet") != std::string::npos);
		bool Poengfeil = false;
		for (const Punkt& F : T.Feil) Poengfeil = Poengfeil || F.Tittel == "Temperatur 38,2";
		SJEKK(Poengfeil);
	}
	// Rekkefølgen varierer med frøet, men er alltid en omstokking
	bool Ulik = false;
	for (uint32_t F = 0; F < 20; ++F)
	{
		const Okt A(P, F), B(P, F);
		SJEKK(A.Mistankerekke() == B.Mistankerekke());
		Ulik = Ulik || A.Mistankerekke()[0] != 0;
		int Sum = 0;
		for (const int I : A.Tiltaksrekke()) Sum += I;
		SJEKK(Sum == 6 && A.Isbarrekke(4).size() == 3);
	}
	SJEKK(Ulik);
}

static void TestFagord()
{
	const std::vector<Ord> Ordliste = {{"delir", "f", "", "k1", {"akutt forvirring"}}, {"NEWS2", "f", "", "k1", {}}, {"ødem", "f", "", "k1", {}}, {"akutt", "f", "", "k1", {}}};
	const std::string Tekst = U8(u8"Delir er akutt forvirring. NEWS2-poeng, «ØDEM», delirium og såødem.");
	const std::vector<Bit> B = MerkFagord(Tekst, Ordliste);
	std::string Samlet;
	Tekster Treff;
	for (const Bit& E : B) { Samlet += E.Tekst; if (E.Ord >= 0) Treff.push_back(E.Tekst); }
	SJEKK(Samlet == Tekst);
	SJEKK((Treff == Tekster{"Delir", "NEWS2", U8(u8"ØDEM")}));
	SJEKK(MerkFagord("", Ordliste).empty());
}

static void TestFremgang()
{
	Fremgang F;
	F.Fullfort("arvid", 70);
	F.Fullfort("arvid", 40);
	F.Tekststorrelse = 2;
	F.Hint = false;
	const Fremgang G = Fremgang::Last(F.Lagre() + "tull\npasient\npasient x y\npasient x 1 2\n");
	SJEKK(G.Lagre() == F.Lagre() && G.Beste.size() == 1 && G.Beste.at("arvid") == 70);
	SJEKK(Fremgang::Last("").Hint && Fremgang::Last("tekst 99").Tekststorrelse == 2);
}

int main()
{
	TestNews();
	TestJson();
	TestFagord();
	TestFremgang();
	const std::string Fil = LesTekst("Tester/testpasient.json");
	Pasient P;
	Tekster Meldinger;
	SJEKK(LesPasient(Fil, P, Meldinger) && Valider(P, Kilder, Meldinger));
	for (const std::string& M : Meldinger) std::printf("   %s\n", M.c_str());
	if (Meldinger.empty())
	{
		TestValidering(Fil);
		TestSpill(P);
	}
	std::printf("%s: %d feil\n", Feil ? "FEIL" : "ALT OK", Feil);
	return Feil != 0;
}
