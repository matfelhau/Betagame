#include "Pasientfil.h"

#include "Json.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <set>

namespace kjerne
{
namespace
{
const Tekster Uttrykkene = {"rolig", "urolig", "smerte", "sliten", "forvirret", "glad"};
const Tekster Stedene = {"ansikt", "hud", "pust", "hender", "nattbord", "rom"};
const Tekster Gruppene = {"orientering", "plager", "smerte", "vaeske", "vannlating", "mat", "medisiner", "annet"};
const Tekster Personene = {"pasient", "parorende", "kollega"};
const Tekster Maaleslag = {"rf", "spo2", "oksygen", "bt", "puls", "bevissthet", "temp", "blodsukker", "vekt", "urinstiks", "kapillaerfylling", "hudturgor", "bladder"};
const Tekster Hintfaser = {"se", "snakk", "mal", "vurder", "tiltak", "isbar"};
const Tekster Hastene = {"naa", "time", "dag"};
const Tekster Tiltakstyper = {"viktig", "nyttig", "unodig", "skadelig"}; // samme rekkefølge som ETiltak

/** Leser feltene i ett objekt, og melder fra om felt som mangler, har feil type eller er ukjente. */
class Leser
{
public:
	Leser(const Json& Objekt, std::string Navn, Tekster& Feilliste) : J(Objekt), Sted(std::move(Navn)), Feil(Feilliste)
	{
		if (J.Type != EJson::Objekt) Meld(J, U8(u8"skal være et objekt {}"));
	}
	Leser(const Leser&) = delete;
	Leser& operator=(const Leser&) = delete;
	~Leser()
	{
		for (size_t I = 0; I < J.Navn.size(); ++I) if (!Brukt.count(J.Navn[I])) Meld(J.Liste[I], "ukjent felt \"" + J.Navn[I] + "\"");
	}

	const Json* Felt(const char* Navn, EJson Type, bool Paakrevd = true)
	{
		Brukt.insert(Navn);
		const Json* F = J.Finn(Navn);
		if (!F)
		{
			if (Paakrevd) Meld(J, std::string("mangler \"") + Navn + "\"");
			return nullptr;
		}
		if (F->Type != Type)
		{
			static const char* Typer[] = {"null", "true eller false", "et tall", "tekst", "en liste", "et objekt"};
			Meld(*F, std::string("\"") + Navn + U8(u8"\" skal være ") + Typer[static_cast<int>(Type)]);
			return nullptr;
		}
		return F;
	}
	std::string Tekst(const char* Navn, bool Paakrevd = true)
	{
		const Json* F = Felt(Navn, EJson::Tekst, Paakrevd);
		if (F && Paakrevd && F->Tekst.empty()) Meld(*F, std::string("\"") + Navn + "\" er tom");
		return F ? F->Tekst : std::string();
	}
	std::string En(const char* Navn, const Tekster& Lovlige, bool Paakrevd = true)
	{
		const std::string V = Tekst(Navn, Paakrevd);
		if (!V.empty() && !Har(Lovlige, V)) Meld(*J.Finn(Navn), std::string("\"") + Navn + U8(u8"\" kan ikke være \"") + V + "\"");
		return V;
	}
	std::string Id()
	{
		const std::string V = Tekst("id");
		if (V.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string::npos) Meld(J, "id \"" + V + U8(u8"\" skal bare ha små bokstaver, tall og understrek"));
		return V;
	}
	int Heltall(const char* Navn, int Ellers, bool Paakrevd = false)
	{
		const Json* F = Felt(Navn, EJson::Tall, Paakrevd);
		if (!F) return Ellers;
		if (F->Tall < 0 || F->Tall > 10000 || std::floor(F->Tall) != F->Tall) { Meld(*F, std::string("\"") + Navn + U8(u8"\" skal være et helt tall fra 0")); return Ellers; }
		return static_cast<int>(F->Tall);
	}
	bool Sann(const char* Navn, bool Ellers, bool Paakrevd = false)
	{
		const Json* F = Felt(Navn, EJson::Bool, Paakrevd);
		return F ? F->Sann : Ellers;
	}
	Tekster Liste(const char* Navn, bool Paakrevd = true)
	{
		Tekster Ut;
		if (const Json* F = Felt(Navn, EJson::Liste, Paakrevd))
		{
			for (const Json& V : F->Liste)
			{
				if (V.Type == EJson::Tekst) Ut.push_back(V.Tekst);
				else Meld(V, std::string("\"") + Navn + "\" skal bare ha tekster");
			}
		}
		return Ut;
	}
	/** Leser en liste av objekter. Les får en Leser og elementet som skal fylles ut. */
	template <typename T, typename F>
	std::vector<T> Objekter(const char* Navn, F Les, bool Paakrevd = true)
	{
		std::vector<T> Ut;
		if (const Json* L = Felt(Navn, EJson::Liste, Paakrevd))
		{
			for (const Json& V : L->Liste)
			{
				const Json* I = V.Finn("id");
				Leser Del(V, Sted + Navn + (I ? " " + I->Tekst : "") + ": ", Feil);
				Ut.emplace_back();
				Les(Del, Ut.back());
			}
		}
		return Ut;
	}
	/** For felt der alle verdier er lov. */
	void Hopp(const char* Navn) { Brukt.insert(Navn); }
	void Meld(const Json& Hvor, const std::string& Hva) { Feil.push_back("linje " + std::to_string(Hvor.Linje) + ": " + Sted + Hva); }

private:
	const Json& J;
	std::string Sted;
	Tekster& Feil;
	std::set<std::string> Brukt;
};

/** verdi, visning og dia. Hvilken type verdi har, avhenger av hva som måles. */
Verdi LesVerdi(Leser& L, const std::string& Slag)
{
	Verdi V;
	V.Visning = L.Tekst("visning");
	if (Slag == "bevissthet") V.Kode = L.En("verdi", {"A", "C", "V", "P", "U"});
	else if (Slag == "oksygen") V.Kode = L.En("verdi", {"luft", "oksygen"});
	else if (Slag == "urinstiks" || Slag == "kapillaerfylling" || Slag == "hudturgor" || Slag == "bladder")
	{
		// Disse gir ikke poeng, så verdien kan være hva som helst. Spillet viser bare visningen.
		L.Hopp("verdi");
	}
	else if (const Json* F = L.Felt("verdi", EJson::Tall)) V.Tall = F->Tall;
	if (Slag == "bt") { if (const Json* F = L.Felt("dia", EJson::Tall)) V.Dia = F->Tall; }
	return V;
}

void LesValg(Leser& L, Valg& V, bool MedId)
{
	if (MedId) V.Id = L.Id();
	V.Tekst = L.Tekst("tekst");
	V.Riktig = L.Sann("riktig", false, true);
	V.Hvorfor = L.Tekst("hvorfor");
}

bool LesFil(const std::string& Fil, EJson Type, Json& Ut, Tekster& Feil)
{
	std::string Melding;
	if (!LesJson(Fil, Ut, Melding)) Feil.push_back(Melding);
	else if (Ut.Type != Type) Feil.push_back(Type == EJson::Liste ? U8(u8"filen skal være en liste []") : U8(u8"filen skal være et objekt {}"));
	else return true;
	return false;
}

int LesKlokke(const std::string& S)
{
	const auto Siffer = [&S](size_t I) { return S[I] >= '0' && S[I] <= '9' ? S[I] - '0' : 100; };
	if (S.size() != 5 || (S[2] != ':' && S[2] != '.')) return -1;
	const int Time = Siffer(0) * 10 + Siffer(1), Min = Siffer(3) * 10 + Siffer(4);
	return Time < 24 && Min < 60 ? Time * 60 + Min : -1;
}

void LesRot(const Json& Rot, Pasient& Ut, Tekster& Feil)
{
	Leser L(Rot, "", Feil);
	Ut.Id = L.Id();
	Ut.Avdeling = L.Tekst("avdeling");
	Ut.Rom = L.Tekst("rom");
	Ut.Modell = L.Tekst("modell");
	if (const Json* F = L.Felt("pasient", EJson::Objekt))
	{
		Leser P(*F, "pasient: ", Feil);
		Ut.Navn = P.Tekst("navn");
		Ut.Alder = P.Heltall("alder", 0, true);
		Ut.Kjonn = P.En("kjonn", {"mann", "kvinne"});
		Ut.Vanlig = P.Tekst("vanlig");
		Ut.Diagnoser = P.Liste("diagnoser");
		Ut.Medisiner = P.Objekter<Medisin>("medisiner", [](Leser& M, Medisin& V) { V.Navn = M.Tekst("navn"); V.Hvorfor = M.Tekst("hvorfor"); });
		Ut.Allergier = P.Tekst("allergier");
	}
	if (const Json* F = L.Felt("start", EJson::Objekt))
	{
		Leser S(*F, "start: ", Feil);
		Ut.StartMinutt = LesKlokke(S.Tekst("kl"));
		if (Ut.StartMinutt < 0) { S.Meld(*F, "\"kl\" skal se ut som 08:10"); Ut.StartMinutt = 0; }
		Ut.Rapport = S.Tekst("rapport");
	}
	Ut.Ser = L.Objekter<Syn>("ser", [](Leser& M, Syn& V)
	{
		V.Id = M.Id();
		V.Sted = M.En("sted", Stedene);
		V.Tekst = M.Tekst("tekst");
		V.Funn = M.Liste("funn", false);
	});
	Ut.Apning = L.Tekst("apning");
	Ut.Sporsmaal = L.Objekter<Sporsmal>("sporsmal", [](Leser& M, Sporsmal& V)
	{
		V.Id = M.Id();
		V.Gruppe = M.En("gruppe", Gruppene);
		V.Hvem = M.En("hvem", Personene);
		V.Tekst = M.Tekst("tekst");
		V.Svar = M.Tekst("svar");
		V.Anvisning = M.Tekst("sceneanvisning", false);
		V.Uttrykk = M.En("uttrykk", Uttrykkene);
		V.Funn = M.Liste("funn", false);
		V.Krever = M.Liste("krever", false);
		V.Min = M.Heltall("min", 1);
		V.God = M.Sann("god", true);
		V.Hvorfor = M.Tekst("hvorfor", false);
	});
	Ut.Maalinger = L.Objekter<Maaling>("malinger", [](Leser& M, Maaling& V)
	{
		V.Id = M.En("id", Maaleslag);
		V.Enhet = M.Tekst("enhet", false);
		V.Maalt = LesVerdi(M, V.Id);
		V.Slik = M.Tekst("slik");
		V.Tolkning = M.Tekst("tolkning");
		V.Funn = M.Liste("funn", false);
		V.Min = M.Heltall("min", 1);
	});
	Ut.AlleFunn = L.Objekter<Funn>("funn", [](Leser& M, Funn& V)
	{
		V.Id = M.Id();
		V.Tekst = M.Tekst("tekst");
		V.Viktig = M.Sann("viktig", false, true);
		V.Abcde = M.En("abcde", {"A", "B", "C", "D", "E"});
		V.Hvorfor = M.Tekst("hvorfor");
		V.Kilde = M.Tekst("kilde");
	});
	if (const Json* F = L.Felt("vurdering", EJson::Objekt))
	{
		Leser V(*F, "vurdering: ", Feil);
		const auto MedId = [](Leser& M, Valg& U) { LesValg(M, U, true); };
		Ut.Mistanke = V.Objekter<Valg>("mistanke", MedId);
		Ut.Hast = V.Objekter<Valg>("hast", MedId);
		Ut.TalerFor = V.Liste("taler_for");
		Ut.TalerMot = V.Objekter<Motfunn>("taler_mot", [](Leser& M, Motfunn& U) { U.Funn = M.Tekst("funn"); U.Hva = M.Tekst("hva"); }, false);
	}
	Ut.AlleTiltak = L.Objekter<Tiltak>("tiltak", [](Leser& M, Tiltak& V)
	{
		V.Id = M.Id();
		V.Tekst = M.Tekst("tekst");
		const std::string Type = M.En("type", Tiltakstyper);
		const auto Sted = std::find(Tiltakstyper.begin(), Tiltakstyper.end(), Type);
		if (Sted != Tiltakstyper.end()) V.Type = static_cast<ETiltak>(Sted - Tiltakstyper.begin());
		V.Hvorfor = M.Tekst("hvorfor");
		V.Kilde = M.Tekst("kilde");
		V.Min = M.Heltall("min", 1);
		V.KreverMaaling = M.Liste("krever_maling", false);
		V.Forst = M.Sann("forst", false);
		V.GirTilstand = M.Tekst("gir_tilstand", false);
	});
	Ut.Tilstander = L.Objekter<Tilstand>("tilstander", [&Feil](Leser& M, Tilstand& V)
	{
		V.Id = M.Id();
		V.Tekst = M.Tekst("tekst");
		V.Replikk = M.Tekst("replikk", false);
		V.Uttrykk = M.En("uttrykk", Uttrykkene, false);
		if (const Json* F = M.Felt("malinger", EJson::Objekt, false))
		{
			for (size_t I = 0; I < F->Navn.size(); ++I)
			{
				const std::string& Navn = F->Navn[I];
				const Json& Innhold = F->Liste[I];
				Leser Del(Innhold, "tilstander " + V.Id + ", " + Navn + ": ", Feil);
				if (!Har(Maaleslag, Navn)) Del.Meld(Innhold, U8(u8"ukjent måling"));
				V.Maalinger.emplace_back(Navn, LesVerdi(Del, Navn));
			}
		}
	}, false);
	if (const Json* F = L.Felt("isbar", EJson::Objekt))
	{
		Leser I(*F, "isbar: ", Feil);
		for (const char B : IsbarBokstaver)
		{
			const char Navn[] = {B, '\0'};
			Ut.Isbar.push_back(I.Objekter<Valg>(Navn, [](Leser& M, Valg& V) { LesValg(M, V, false); }));
		}
	}
	Ut.Legen = L.Tekst("legen");
	if (const Json* F = L.Felt("tilbakemelding", EJson::Objekt))
	{
		Leser T(*F, "tilbakemelding: ", Feil);
		Ut.TittelGodt = T.Tekst("tittel_godt");
		Ut.TittelOk = T.Tekst("tittel_ok");
		Ut.TittelSvakt = T.Tekst("tittel_svakt");
		Ut.Forklaring = T.Tekst("forklaring");
		Ut.Husk = T.Liste("husk");
		Ut.Kilder = T.Liste("kilder");
	}
	Ut.AlleHint = L.Objekter<Hint>("hint", [](Leser& M, Hint& V)
	{
		V.Fase = M.En("fase", Hintfaser);
		V.Tekst = M.Tekst("tekst");
		V.Mangler = M.Liste("mangler", false);
	}, false);
}
}

bool Har(const Tekster& Alle, const std::string& Id) { return std::find(Alle.begin(), Alle.end(), Id) != Alle.end(); }

bool LesPasient(const std::string& Fil, Pasient& Ut, Tekster& Feil)
{
	const size_t For = Feil.size();
	Json Rot;
	Ut = Pasient();
	if (!LesFil(Fil, EJson::Objekt, Rot, Feil)) return false;
	LesRot(Rot, Ut, Feil);
	return Feil.size() == For;
}

bool LesOrdliste(const std::string& Fil, std::vector<Ord>& Ut, Tekster& Feil)
{
	const size_t For = Feil.size();
	Json Rot;
	Ut.clear();
	if (!LesFil(Fil, EJson::Liste, Rot, Feil)) return false;
	for (const Json& J : Rot.Liste)
	{
		Leser L(J, "ord: ", Feil);
		Ord O;
		O.Navn = L.Tekst("ord");
		O.Ogsa = L.Liste("ogsa", false);
		O.Forklaring = L.Tekst("forklaring");
		O.Normalt = L.Tekst("normalt", false);
		O.Kilde = L.Tekst("kilde");
		Ut.push_back(std::move(O));
	}
	return Feil.size() == For;
}

bool LesKilder(const std::string& Fil, std::vector<Kilde>& Ut, Tekster& Feil)
{
	const size_t For = Feil.size();
	Json Rot;
	Ut.clear();
	if (!LesFil(Fil, EJson::Liste, Rot, Feil)) return false;
	for (const Json& J : Rot.Liste)
	{
		Leser L(J, "kilde: ", Feil);
		Ut.push_back({L.Id(), L.Tekst("tittel"), L.Tekst("utgiver"), L.Tekst("url"), L.Tekst("hentet")});
	}
	return Feil.size() == For;
}
namespace
{
template <typename T>
void SjekkUnike(const char* Hva, const std::vector<T>& Alle, Tekster& Feil)
{
	std::set<std::string> Sett;
	for (const T& E : Alle) if (!Sett.insert(E.Id).second) Feil.push_back(std::string(Hva) + ": id \"" + E.Id + "\" finnes to ganger");
}

/** Tallet spilleren ser, må være det samme som poengene regnes ut fra. */
bool VisningStemmer(const std::string& Id, const Verdi& V)
{
	if (!V.Kode.empty() || !Har({"rf", "spo2", "bt", "puls", "temp", "blodsukker", "vekt"}, Id)) return true;
	std::string S = V.Visning;
	std::replace(S.begin(), S.end(), ',', '.');
	double Tall = 0;
	const auto R = std::from_chars(S.data(), S.data() + S.size(), Tall);
	return R.ec == std::errc() && std::abs(Tall - V.Tall) < 0.001;
}
}

bool Valider(const Pasient& P, const std::vector<Kilde>& Kilder, Tekster& Feil)
{
	const size_t For = Feil.size();
	const auto Meld = [&Feil](const std::string& Hva) { Feil.push_back(Hva); };
	std::set<std::string> Oppdages;
	const auto Funnliste = [&](const std::string& Hvor, const Tekster& Ider, bool KanOppdages)
	{
		for (const std::string& Id : Ider)
		{
			if (!FinnId(P.AlleFunn, Id)) Meld(Hvor + ": ukjent funn \"" + Id + "\"");
			if (KanOppdages) Oppdages.insert(Id);
		}
	};
	const auto Kildesjekk = [&](const std::string& Hvor, const std::string& Id) { if (!FinnId(Kilder, Id)) Meld(Hvor + ": ukjent kilde \"" + Id + "\""); };
	const auto EnRiktig = [&](const std::string& Hvor, const std::vector<Valg>& Alle, size_t Antall)
	{
		if (Alle.size() != Antall) Meld(Hvor + ": skal ha " + std::to_string(Antall) + " valg, men har " + std::to_string(Alle.size()));
		if (std::count_if(Alle.begin(), Alle.end(), [](const Valg& V) { return V.Riktig; }) != 1) Meld(Hvor + U8(u8": skal ha nøyaktig ett riktig valg"));
	};

	SjekkUnike("ser", P.Ser, Feil);
	SjekkUnike("sporsmal", P.Sporsmaal, Feil);
	SjekkUnike("malinger", P.Maalinger, Feil);
	SjekkUnike("funn", P.AlleFunn, Feil);
	SjekkUnike("mistanke", P.Mistanke, Feil);
	SjekkUnike("hast", P.Hast, Feil);
	SjekkUnike("tiltak", P.AlleTiltak, Feil);
	SjekkUnike("tilstander", P.Tilstander, Feil);

	for (const Syn& S : P.Ser) Funnliste("ser " + S.Id, S.Funn, true);
	for (const Maaling& M : P.Maalinger)
	{
		Funnliste("malinger " + M.Id, M.Funn, true);
		if (!VisningStemmer(M.Id, M.Maalt)) Meld("malinger " + M.Id + ": visning og verdi er ikke samme tall");
	}
	for (const NewsRad& R : NewsRader()) if (!FinnId(P.Maalinger, R.Id)) Meld(std::string("malinger: mangler ") + R.Id + ", som trengs i NEWS2");

	// Et spørsmål kan bare stilles når alt det krever kan stilles først
	std::set<std::string> Kan;
	for (bool Endret = true; Endret;)
	{
		Endret = false;
		for (const Sporsmal& S : P.Sporsmaal)
		{
			const bool Klar = std::all_of(S.Krever.begin(), S.Krever.end(), [&Kan](const std::string& K) { return Kan.count(K) > 0; });
			if (Klar && Kan.insert(S.Id).second) Endret = true;
		}
	}
	for (const Sporsmal& S : P.Sporsmaal)
	{
		Funnliste("sporsmal " + S.Id, S.Funn, Kan.count(S.Id) > 0);
		if (!Kan.count(S.Id)) Meld("sporsmal " + S.Id + U8(u8": kan aldri stilles, sjekk \"krever\""));
		if (!S.God && S.Hvorfor.empty()) Meld("sporsmal " + S.Id + U8(u8": trenger \"hvorfor\" når god er false"));
	}

	for (const Funn& F : P.AlleFunn)
	{
		Kildesjekk("funn " + F.Id, F.Kilde);
		if (!Oppdages.count(F.Id)) Meld("funn " + F.Id + ": kan aldri oppdages");
	}
	EnRiktig("mistanke", P.Mistanke, 4);
	EnRiktig("hast", P.Hast, 3);
	for (const Valg& V : P.Hast) if (!Har(Hastene, V.Id)) Meld(U8(u8"hast: id skal være naa, time eller dag, ikke \"") + V.Id + "\"");
	Funnliste("taler_for", P.TalerFor, false);
	for (const Motfunn& M : P.TalerMot) Funnliste("taler_mot", {M.Funn}, false);

	for (const Tiltak& T : P.AlleTiltak)
	{
		Kildesjekk("tiltak " + T.Id, T.Kilde);
		for (const std::string& M : T.KreverMaaling) if (!FinnId(P.Maalinger, M)) Meld("tiltak " + T.Id + U8(u8": krever ukjent måling \"") + M + "\"");
		if (!T.GirTilstand.empty() && !FinnId(P.Tilstander, T.GirTilstand)) Meld("tiltak " + T.Id + ": ukjent tilstand \"" + T.GirTilstand + "\"");
		if (T.Forst && T.Type != ETiltak::Viktig) Meld("tiltak " + T.Id + ": \"forst\" er bare for viktige tiltak");
	}
	for (const Tilstand& T : P.Tilstander)
	{
		for (const auto& [Id, V] : T.Maalinger)
		{
			if (!FinnId(P.Maalinger, Id)) Meld("tilstander " + T.Id + U8(u8": pasienten har ikke målingen \"") + Id + "\"");
			if (!VisningStemmer(Id, V)) Meld("tilstander " + T.Id + ", " + Id + ": visning og verdi er ikke samme tall");
		}
	}
	for (size_t I = 0; I < P.Isbar.size(); ++I) EnRiktig(std::string("isbar ") + IsbarBokstaver[I], P.Isbar[I], 3);
	for (const std::string& K : P.Kilder) Kildesjekk("tilbakemelding", K);
	if (P.Husk.size() != 3) Meld("tilbakemelding: \"husk\" skal ha 3 punkter");
	for (const Hint& H : P.AlleHint) Funnliste("hint i " + H.Fase, H.Mangler, false);
	return Feil.size() == For;
}

}
