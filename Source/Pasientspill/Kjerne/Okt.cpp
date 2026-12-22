#include "Okt.h"

#include "Json.h"

#include <algorithm>
#include <numeric>

namespace kjerne
{
namespace
{
/** Egen stokking, så rekkefølgen er lik i alle kompilatorer. */
std::vector<int> Stokk(size_t Antall, uint32_t& Fro)
{
	std::vector<int> Ut(Antall);
	std::iota(Ut.begin(), Ut.end(), 0);
	for (size_t I = Antall; I > 1; --I)
	{
		Fro = Fro * 1664525u + 1013904223u;
		std::swap(Ut[I - 1], Ut[(Fro >> 16) % I]);
	}
	return Ut;
}

const Valg* DetRiktige(const std::vector<Valg>& Alle)
{
	const auto Sted = std::find_if(Alle.begin(), Alle.end(), [](const Valg& V) { return V.Riktig; });
	return Sted == Alle.end() ? nullptr : &*Sted;
}

int Hastegrad(const std::string& Id) { return Id == "naa" ? 2 : Id == "time" ? 1 : 0; }

template <typename T>
bool Gyldig(int I, const std::vector<T>& Alle) { return I >= 0 && static_cast<size_t>(I) < Alle.size(); }

/** Samler poeng mot det høyeste som var mulig. */
struct Regnskap
{
	int Fikk = 0, Maks = 0;
	void Post(bool Ok, int Vekt) { Maks += Vekt; if (Ok) Fikk += Vekt; }
	int Prosent() const { return Maks > 0 ? Fikk * 100 / Maks : 0; }
};
}

std::string Maalingsnavn(const std::string& Id)
{
	static const std::map<std::string, std::string> Navn = {
		{"rf", "Pust"}, {"spo2", "Oksygenmetning"}, {"oksygen", "Luft eller oksygen"}, {"bt", "Blodtrykk"}, {"puls", "Puls"},
		{"bevissthet", "Bevissthet"}, {"temp", "Temperatur"}, {"blodsukker", "Blodsukker"}, {"vekt", "Vekt"}, {"urinstiks", "Urinstiks"},
		{"kapillaerfylling", U8(u8"Kapillærfylling")}, {"hudturgor", "Hudturgor"}, {"bladder", U8(u8"Blæreskanning")}};
	const auto Sted = Navn.find(Id);
	return Sted == Navn.end() ? Id : Sted->second;
}

Okt::Okt(const Pasient& Fil, uint32_t Fro) : P(Fil), Klokke(Fil.StartMinutt)
{
	for (const Maaling& M : P.Maalinger) Tilstand[M.Id] = M.Maalt;
	RekkeMistanke = Stokk(P.Mistanke.size(), Fro);
	RekkeTiltak = Stokk(P.AlleTiltak.size(), Fro);
	for (const auto& B : P.Isbar) RekkeIsbar.push_back(Stokk(B.size(), Fro));
}

std::string Okt::SomKlokke(int Minutt)
{
	const auto To = [](int T) { return (T < 10 ? "0" : "") + std::to_string(T); };
	return To(Minutt / 60 % 24) + "." + To(Minutt % 60);
}

void Okt::Oppdag(const Tekster& Ider)
{
	for (const std::string& Id : Ider) if (Oppdaget.insert(Id).second) Funnliste.push_back(Id);
}

void Okt::Si(const std::string& Hvem, const std::string& Tekst, const std::string& Uttrykk, const std::string& Anvisning)
{
	// Uttrykket gjelder pasienten. Når andre snakker, beholder pasienten sitt.
	Siste = {Hvem, Tekst, Anvisning, Hvem == "pasient" && !Uttrykk.empty() ? Uttrykk : Siste.Uttrykk, Siste.Nr + 1};
}

void Okt::GaaInn()
{
	if (Naa != EFase::Rom) return;
	Naa = EFase::Hos;
	// Pasienten hilser med samme ansikt som i det første svaret sitt
	const auto Forste = std::find_if(P.Sporsmaal.begin(), P.Sporsmaal.end(), [](const Sporsmal& S) { return S.Hvem == "pasient"; });
	Si("pasient", P.Apning, Forste == P.Sporsmaal.end() ? "rolig" : Forste->Uttrykk);
}

void Okt::Se(int I)
{
	if (Naa != EFase::Hos || !Gyldig(I, P.Ser)) return;
	Sett.insert(I);
	Oppdag(P.Ser[static_cast<size_t>(I)].Funn);
}

bool Okt::KanSporres(int I) const
{
	if (Naa != EFase::Hos || !Gyldig(I, P.Sporsmaal)) return false;
	const Tekster& Krever = P.Sporsmaal[static_cast<size_t>(I)].Krever;
	return std::all_of(Krever.begin(), Krever.end(), [this](const std::string& K)
	{
		return std::any_of(Spurt.begin(), Spurt.end(), [this, &K](int S) { return P.Sporsmaal[static_cast<size_t>(S)].Id == K; });
	});
}

void Okt::Spor(int I)
{
	if (!KanSporres(I)) return;
	const Sporsmal& S = P.Sporsmaal[static_cast<size_t>(I)];
	if (Spurt.insert(I).second) Klokke += S.Min;
	Oppdag(S.Funn);
	Si(S.Hvem, S.Svar, S.Uttrykk, S.Anvisning);
}

void Okt::Maal(int I)
{
	if (Naa != EFase::Hos || !Gyldig(I, P.Maalinger)) return;
	const Maaling& M = P.Maalinger[static_cast<size_t>(I)];
	Klokke += M.Min;
	const Verdi& V = Tilstand[M.Id];
	const auto For = Avlesninger.find(M.Id);
	if (For != Avlesninger.end() && NewsPoeng(M.Id, For->second.V) != NewsPoeng(M.Id, V)) Egne.erase(M.Id);
	Avlesninger[M.Id] = {V, Klokke};
	Oppdag(M.Funn);
}

const Avlesning* Okt::Avlest(const std::string& Id) const
{
	const auto Sted = Avlesninger.find(Id);
	return Sted == Avlesninger.end() ? nullptr : &Sted->second;
}

bool Okt::SettPoeng(const std::string& Id, int Valgt)
{
	const Avlesning* A = Avlest(Id);
	const int Fasit = A ? NewsPoeng(Id, A->V) : Ingen;
	if (Naa != EFase::Hos || Fasit == Ingen || Valgt < 0 || Valgt > 3) return false;
	Egne[Id] = Valgt;
	if (Valgt == Fasit) Poengfeil.erase(Id);
	else Poengfeil[Id] = {Maalingsnavn(Id) + " " + A->V.Visning, "Du ga " + std::to_string(Valgt) + " poeng. Riktig er " + std::to_string(Fasit) + "."};
	return Valgt == Fasit;
}

int Okt::Poeng(const std::string& Id) const
{
	const auto Sted = Egne.find(Id);
	return Sted == Egne.end() ? Ingen : Sted->second;
}

int Okt::Poengsum() const
{
	int Sum = 0;
	for (const NewsRad& R : NewsRader())
	{
		const int Rad = Poeng(R.Id);
		if (Rad == Ingen || ErFeil(R.Id)) return Ingen;
		Sum += Rad;
	}
	return Sum;
}

bool Okt::HarTreer() const
{
	return std::any_of(Egne.begin(), Egne.end(), [](const auto& E) { return E.second == 3; });
}

void Okt::VelgMistanke(int I) { if (Naa == EFase::Hos && Gyldig(I, P.Mistanke)) Mistanke = I; }
void Okt::VelgHast(int I) { if (Naa == EFase::Hos && Gyldig(I, P.Hast)) Hast = I; }

std::string Okt::Utfor(int I)
{
	if (Naa != EFase::Hos || !Gyldig(I, P.AlleTiltak) || HarGjort(I)) return {};
	const Tiltak& T = P.AlleTiltak[static_cast<size_t>(I)];
	std::string Mangler;
	for (const std::string& M : T.KreverMaaling) if (!Avlest(M)) Mangler += (Mangler.empty() ? "" : ", ") + Maalingsnavn(M);
	if (!Mangler.empty()) return U8(u8"Du må måle dette først: ") + Mangler + ".";

	Klokke += T.Min;
	Gjort.push_back(T.Id);
	if (const kjerne::Tilstand* Ny = FinnId(P.Tilstander, T.GirTilstand))
	{
		for (const auto& [Id, V] : Ny->Maalinger) Tilstand[Id] = V;
		Endring = Ny->Tekst;
		if (!Ny->Replikk.empty()) Si("pasient", Ny->Replikk, Ny->Uttrykk);
		else if (!Ny->Uttrykk.empty()) Siste.Uttrykk = Ny->Uttrykk;
	}
	return {};
}

void Okt::RingLegen() { if (KanRinge()) Naa = EFase::Isbar; }

void Okt::VelgIsbar(int I)
{
	if (Naa != EFase::Isbar || !Gyldig(I, P.Isbar[Isbar.size()])) return;
	Isbar.push_back(I);
	if (Isbar.size() < P.Isbar.size()) return;
	Naa = EFase::Legen;
	Si("lege", P.Legen, {});
}

void Okt::Avslutt() { if (Naa == EFase::Legen) Naa = EFase::Ferdig; }

std::string Okt::FinnHint(const std::string& Hintfase) const
{
	std::string Generelt;
	for (const Hint& H : P.AlleHint)
	{
		if (H.Fase != Hintfase) continue;
		if (H.Mangler.empty()) { if (Generelt.empty()) Generelt = H.Tekst; }
		else if (std::any_of(H.Mangler.begin(), H.Mangler.end(), [this](const std::string& F) { return !HarFunn(F); })) return H.Tekst;
	}
	return Generelt;
}

std::string Okt::FinnMerHjelp(const std::string& Hintfase) const
{
	const auto Gir = [](const Tekster& Funn, const std::string& Id) { return Har(Funn, Id); };
	for (const Hint& H : P.AlleHint)
	{
		if (H.Fase != Hintfase) continue;
		for (const std::string& Id : H.Mangler)
		{
			if (HarFunn(Id)) continue;
			for (const Syn& S : P.Ser) if (Gir(S.Funn, Id)) return U8(u8"Se nærmere på dette: ") + S.Sted + ".";
			for (size_t I = 0; I < P.Sporsmaal.size(); ++I)
			{
				if (Gir(P.Sporsmaal[I].Funn, Id) && KanSporres(static_cast<int>(I))) return U8(u8"Prøv å spørre: «") + P.Sporsmaal[I].Tekst + U8(u8"»");
			}
			for (const Maaling& M : P.Maalinger) if (Gir(M.Funn, Id)) return U8(u8"Mål dette: ") + Maalingsnavn(M.Id) + ".";
		}
	}
	return {};
}

Tilbakemelding Okt::Oppsummer() const
{
	Tilbakemelding T;
	Regnskap R;

	// Alvorlig: det som kunne skadet pasienten
	for (const std::string& Id : Gjort)
	{
		const Tiltak* G = FinnId(P.AlleTiltak, Id);
		if (G->Type == ETiltak::Skadelig) T.Alvorlig.push_back({G->Tekst, G->Hvorfor});
	}
	for (const Tiltak& M : P.AlleTiltak)
	{
		if (M.Forst && !Har(Gjort, M.Id)) T.Alvorlig.push_back({U8(u8"Du gjorde ikke dette: ") + M.Tekst, M.Hvorfor});
	}
	const Valg* RiktigHast = DetRiktige(P.Hast);
	const Valg* MinHast = Gyldig(Hast, P.Hast) ? &P.Hast[static_cast<size_t>(Hast)] : nullptr;
	const bool HastOk = MinHast && MinHast->Riktig;
	if (!HastOk && RiktigHast)
	{
		Punkt Pkt{MinHast ? U8(u8"Du valgte: ") + MinHast->Tekst : U8(u8"Du vurderte ikke hvor raskt det hastet"),
			(MinHast ? MinHast->Hvorfor + " " : "") + "Bedre: " + RiktigHast->Tekst + ". " + RiktigHast->Hvorfor};
		const bool ForSent = !MinHast || Hastegrad(MinHast->Id) < Hastegrad(RiktigHast->Id);
		(ForSent ? T.Alvorlig : T.Feil).push_back(std::move(Pkt));
	}
	R.Post(HastOk, 2);

	// Et tiltak som skulle vært først, men kom etter noe annet
	for (const Tiltak& M : P.AlleTiltak)
	{
		const auto Sted = std::find(Gjort.begin(), Gjort.end(), M.Id);
		if (!M.Forst || Sted == Gjort.end()) continue;
		if (std::any_of(Gjort.begin(), Sted, [this](const std::string& Id) { return !FinnId(P.AlleTiltak, Id)->Forst; }))
		{
			T.Feil.push_back({U8(u8"Dette burde kommet først: ") + M.Tekst, M.Hvorfor});
		}
	}

	const Valg* RiktigMistanke = DetRiktige(P.Mistanke);
	const Valg* MinMistanke = Gyldig(Mistanke, P.Mistanke) ? &P.Mistanke[static_cast<size_t>(Mistanke)] : nullptr;
	const bool MistankeOk = MinMistanke && MinMistanke->Riktig;
	if (MistankeOk) T.Fanget.push_back({"Du mistenkte: " + MinMistanke->Tekst, MinMistanke->Hvorfor});
	else if (RiktigMistanke)
	{
		T.Feil.push_back({MinMistanke ? "Du mistenkte: " + MinMistanke->Tekst : "Du valgte ingen mistanke",
			(MinMistanke ? MinMistanke->Hvorfor + " " : "") + "Mer sannsynlig: " + RiktigMistanke->Tekst + ". " + RiktigMistanke->Hvorfor});
	}
	R.Post(MistankeOk, 2);

	for (const Funn& F : P.AlleFunn)
	{
		const bool Funnet = HarFunn(F.Id);
		if (F.Viktig) R.Post(Funnet, 1);
		if (Funnet) T.Fanget.push_back({F.Tekst, F.Hvorfor});
		else if (F.Viktig) T.Glipp.push_back({F.Tekst, F.Hvorfor});
	}
	for (const Tiltak& M : P.AlleTiltak)
	{
		const bool Gjorde = Har(Gjort, M.Id);
		if (M.Type == ETiltak::Viktig) R.Post(Gjorde, 2);
		const Punkt Pkt{M.Tekst, M.Hvorfor};
		if (Gjorde && (M.Type == ETiltak::Viktig || M.Type == ETiltak::Nyttig)) T.Fanget.push_back(Pkt);
		else if (Gjorde && M.Type == ETiltak::Unodig) T.Feil.push_back({U8(u8"Unødvendig: ") + M.Tekst, M.Hvorfor});
		else if (!Gjorde && M.Type == ETiltak::Viktig && !M.Forst) T.Glipp.push_back(Pkt);
	}

	for (size_t I = 0; I < P.Isbar.size(); ++I)
	{
		const std::vector<Valg>& Alle = P.Isbar[I];
		const Valg* Mitt = I < Isbar.size() ? &Alle[static_cast<size_t>(Isbar[I])] : nullptr;
		R.Post(Mitt && Mitt->Riktig, 1);
		const Valg* Riktig = DetRiktige(Alle);
		if (Mitt && !Mitt->Riktig && Riktig)
		{
			T.Feil.push_back({std::string("ISBAR, ") + IsbarBokstaver[I], Mitt->Hvorfor + " Bedre: " + Riktig->Tekst});
		}
	}

	// NEWS2 slik pasienten var ved ankomst
	bool Treer = false;
	std::string Manglet;
	for (const NewsRad& Rad : NewsRader())
	{
		const Maaling* M = FinnId(P.Maalinger, Rad.Id);
		if (!M) continue;
		const int Fasit = NewsPoeng(Rad.Id, M->Maalt);
		T.News.push_back({Rad.Id, M->Maalt.Visning, Fasit});
		T.Newssum += Fasit;
		Treer = Treer || Fasit == 3;
		const int Mitt = Poeng(Rad.Id);
		R.Post(Mitt != Ingen && !Poengfeil.count(Rad.Id), 1);
		if (Mitt == Ingen) Manglet += (Manglet.empty() ? "" : ", ") + Maalingsnavn(Rad.Id);
	}
	T.Newsraad = NewsRaad(T.Newssum, Treer);
	for (const auto& Feilen : Poengfeil) T.Feil.push_back(Feilen.second);
	if (!Manglet.empty()) T.Glipp.push_back({"NEWS2 ble ikke fullstendig", U8(u8"Du manglet poeng for: ") + Manglet + "."});

	for (const int I : Spurt)
	{
		const Sporsmal& S = P.Sporsmaal[static_cast<size_t>(I)];
		if (!S.God) T.Feil.push_back({U8(u8"Du spurte: ") + S.Tekst, S.Hvorfor});
	}

	T.Prosent = R.Prosent();
	if (T.Alvorlig.empty() && T.Prosent >= 80) T.Nivaa = ENivaa::Godt;
	else if (T.Alvorlig.size() <= 1 && T.Prosent >= 50) T.Nivaa = ENivaa::Ok;
	T.Tittel = T.Nivaa == ENivaa::Godt ? P.TittelGodt : T.Nivaa == ENivaa::Ok ? P.TittelOk : P.TittelSvakt;
	return T;
}

}
