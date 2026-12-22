#pragma once
// Pasientene, ordlisten og kildene slik de står i Content/Kasus. Formatet er beskrevet i Dokumenter/OPPSKRIFT.md.
#include <string>
#include <utility>
#include <vector>

#include "News2.h"

namespace kjerne
{

using Tekster = std::vector<std::string>;

struct Medisin { std::string Navn, Hvorfor; };
struct Syn { std::string Id, Sted, Tekst; Tekster Funn; };

struct Sporsmal
{
	std::string Id, Gruppe, Hvem, Tekst, Svar, Anvisning, Uttrykk, Hvorfor;
	Tekster Funn, Krever;
	int Min = 1;
	bool God = true;
};

struct Maaling
{
	std::string Id, Enhet, Slik, Tolkning;
	Verdi Maalt;
	Tekster Funn;
	int Min = 1;
};

struct Funn { std::string Id, Tekst, Abcde, Hvorfor, Kilde; bool Viktig = false; };

/** Et svaralternativ i vurderingen eller i ISBAR. */
struct Valg { std::string Id, Tekst, Hvorfor; bool Riktig = false; };

struct Motfunn { std::string Funn, Hva; };

enum class ETiltak { Viktig, Nyttig, Unodig, Skadelig };

struct Tiltak
{
	std::string Id, Tekst, Hvorfor, Kilde, GirTilstand;
	Tekster KreverMaaling;
	ETiltak Type = ETiltak::Nyttig;
	int Min = 1;
	bool Forst = false;
};

struct Tilstand
{
	std::string Id, Tekst, Replikk, Uttrykk;
	std::vector<std::pair<std::string, Verdi>> Maalinger;
};

struct Hint { std::string Fase, Tekst; Tekster Mangler; };

struct Pasient
{
	std::string Id, Avdeling, Rom, Modell;
	std::string Navn, Kjonn, Vanlig, Allergier;
	int Alder = 0;
	Tekster Diagnoser;
	std::vector<Medisin> Medisiner;
	int StartMinutt = 0;                 // minutter etter midnatt
	std::string Rapport, Apning, Legen;
	std::vector<Syn> Ser;
	std::vector<Sporsmal> Sporsmaal;
	std::vector<Maaling> Maalinger;
	std::vector<Funn> AlleFunn;
	std::vector<Valg> Mistanke, Hast;    // hast: naa, time eller dag
	Tekster TalerFor;
	std::vector<Motfunn> TalerMot;
	std::vector<Tiltak> AlleTiltak;
	std::vector<Tilstand> Tilstander;
	std::vector<std::vector<Valg>> Isbar; // i samme rekkefølge som IsbarBokstaver
	std::string TittelGodt, TittelOk, TittelSvakt, Forklaring;
	Tekster Husk, Kilder;
	std::vector<Hint> AlleHint;

	std::string Fornavn() const { return Navn.substr(0, Navn.find(' ')); }
};

inline const std::string IsbarBokstaver = "ISBAR";

struct Ord { std::string Navn, Forklaring, Normalt, Kilde; Tekster Ogsa; };
struct Kilde { std::string Id, Tittel, Utgiver, Url, Hentet; };

/** Leserne legger alt de finner av feil i Feil, og gir true bare når det ikke var noen. */
bool LesPasient(const std::string& Fil, Pasient& Ut, Tekster& Feil);
bool LesOrdliste(const std::string& Fil, std::vector<Ord>& Ut, Tekster& Feil);
bool LesKilder(const std::string& Fil, std::vector<Kilde>& Ut, Tekster& Feil);

/** Sjekker at alle id-er i pasientfilen peker på noe som finnes, og at alle funn kan oppdages. */
bool Valider(const Pasient& P, const std::vector<Kilde>& Kilder, Tekster& Feil);

template <typename T>
const T* FinnId(const std::vector<T>& Alle, const std::string& Id)
{
	for (const T& E : Alle) if (E.Id == Id) return &E;
	return nullptr;
}

bool Har(const Tekster& Alle, const std::string& Id);

}
