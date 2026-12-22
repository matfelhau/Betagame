#pragma once
// Én gjennomspilling av én pasient: hva spilleren har sett, spurt om, målt, vurdert og gjort, og tilbakemeldingen til slutt.
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "Pasientfil.h"

namespace kjerne
{

/** Hos er den frie delen: spilleren velger selv rekkefølgen til legen blir ringt. */
enum class EFase { Rom, Hos, Isbar, Legen, Ferdig };

struct Replikk
{
	std::string Hvem = "pasient"; // pasient, parorende, kollega eller lege
	std::string Tekst, Anvisning, Uttrykk = "rolig";
	int Nr = 0;                   // øker for hver ny replikk
};

struct Avlesning { Verdi V; int Minutt = 0; };

struct Punkt { std::string Tittel, Tekst; };

enum class ENivaa { Svakt = 1, Ok, Godt };

struct NewsLinje { std::string Id, Visning; int Poeng = 0; };

struct Tilbakemelding
{
	ENivaa Nivaa = ENivaa::Svakt;
	int Prosent = 0;
	std::string Tittel;
	std::vector<Punkt> Alvorlig; // sikkerhetskritisk, skal alltid vises først
	std::vector<Punkt> Fanget, Glipp, Feil;
	std::vector<NewsLinje> News; // slik pasienten var da spilleren kom
	int Newssum = 0;
	std::string Newsraad;
};

class Okt
{
public:
	static constexpr int Ingen = -1;

	/** Fro styrer rekkefølgen på svaralternativene. Samme frø gir samme rekkefølge. */
	Okt(const Pasient& Fil, uint32_t Fro);
	Okt(const Okt&) = delete;            // holder en referanse til pasienten
	Okt& operator=(const Okt&) = delete;

	const Pasient& P;

	EFase Fase() const { return Naa; }
	int Minutt() const { return Klokke; }
	std::string Klokkeslett() const { return SomKlokke(Klokke); }
	static std::string SomKlokke(int Minutt);
	const Replikk& SisteReplikk() const { return Siste; }
	bool HarFunn(const std::string& Id) const { return Oppdaget.count(Id) > 0; }
	const Tekster& FunnIRekkefolge() const { return Funnliste; }

	// Alle handlingene tar nummeret i pasientfilen, og gjør ingenting hvis fasen er feil.
	void GaaInn();
	void Se(int I);
	bool HarSett(int I) const { return Sett.count(I) > 0; }

	bool KanSporres(int I) const;
	void Spor(int I);
	bool HarSpurt(int I) const { return Spurt.count(I) > 0; }

	void Maal(int I);
	const Avlesning* Avlest(const std::string& Id) const;
	/** Setter spillerens eget poeng på en avlest måling. Gir true hvis det stemmer. */
	bool SettPoeng(const std::string& Id, int Poeng);
	/** Spillerens poeng, eller Ingen. */
	int Poeng(const std::string& Id) const;
	/** Om spillerens poeng ikke stemmer med verdien. */
	bool ErFeil(const std::string& Id) const { return Poengfeil.count(Id) > 0; }
	/** Summen av spillerens poeng, eller Ingen til alle sju er satt og riktige. */
	int Poengsum() const;
	bool HarTreer() const;

	void VelgMistanke(int I);
	void VelgHast(int I);
	int ValgtMistanke() const { return Mistanke; }
	int ValgtHast() const { return Hast; }

	/** Tom tekst hvis tiltaket ble gjort, ellers hva som mangler. */
	std::string Utfor(int I);
	bool HarGjort(int I) const { return Har(Gjort, P.AlleTiltak[static_cast<size_t>(I)].Id); }
	/** Beskrivelsen av den siste endringen hos pasienten. Tom til noe har skjedd. */
	const std::string& SisteEndring() const { return Endring; }

	/** Krever at mistanke og hast er valgt. Etter dette går det ikke an å gjøre mer hos pasienten. */
	bool KanRinge() const { return Naa == EFase::Hos && Mistanke != Ingen && Hast != Ingen; }
	void RingLegen();
	void VelgIsbar(int I);
	int IsbarNr() const { return static_cast<int>(Isbar.size()); }
	const std::vector<int>& IsbarSvar() const { return Isbar; }
	void Avslutt();

	/** Rekkefølgen svarene skal vises i, så det riktige ikke alltid står først. */
	const std::vector<int>& Mistankerekke() const { return RekkeMistanke; }
	const std::vector<int>& Tiltaksrekke() const { return RekkeTiltak; }
	const std::vector<int>& Isbarrekke(int Bokstav) const { return RekkeIsbar[static_cast<size_t>(Bokstav)]; }

	/** Hintet som passer best nå, eller tom tekst. Fase er en av hintfasene i pasientfilen. */
	std::string FinnHint(const std::string& Hintfase) const;
	/** Neste trinn: hva spilleren kan gjøre for å finne det første som mangler. Tom hvis ingenting mangler. */
	std::string FinnMerHjelp(const std::string& Hintfase) const;

	Tilbakemelding Oppsummer() const;

private:
	void Oppdag(const Tekster& Ider);
	void Si(const std::string& Hvem, const std::string& Tekst, const std::string& Uttrykk, const std::string& Anvisning = {});

	EFase Naa = EFase::Rom;
	int Klokke = 0;
	Replikk Siste;
	std::set<int> Sett, Spurt;
	std::set<std::string> Oppdaget;
	Tekster Funnliste, Gjort;
	std::map<std::string, Verdi> Tilstand; // slik pasienten er nå
	std::map<std::string, Avlesning> Avlesninger;
	std::map<std::string, int> Egne;       // poeng for den siste avlesningen
	std::map<std::string, Punkt> Poengfeil; // poeng som ikke er rettet opp
	int Mistanke = Ingen, Hast = Ingen;
	std::vector<int> Isbar;
	std::string Endring;
	std::vector<int> RekkeMistanke, RekkeTiltak;
	std::vector<std::vector<int>> RekkeIsbar;
};

/** Navnet på en måling slik det vises for spilleren. */
std::string Maalingsnavn(const std::string& Id);

}
