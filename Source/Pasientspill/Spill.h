#pragma once

#include "CoreMinimal.h"

#include "Kjerne/Fremgang.h"
#include "Kjerne/Okt.h"

/** Samtale, Se, Maal, Vurder og Tiltak er fanene man går fritt mellom hos pasienten. */
enum class ESkjerm : uint8 { Valg, Rom, Se, Samtale, Maal, Vurder, Tiltak, Isbar, Legen, Tilbake };

/** Vinduer som legger seg over skjermen. */
enum class EOverlegg : uint8 { Ingen, Journal, Ordliste, Pause };

/** Gjør om tekst fra kjernen til Unreal. */
inline FString Str(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }

/**
 * Tilstanden til spillet: hvilken skjerm som vises, økten som pågår og det som er lagret.
 * Grensesnittet leser herfra og kaller funksjonene. Spilleren leser hva kameraet og pasienten skal gjøre.
 */
class FSpill
{
public:
	void Last(const FString& Fil);

	void StartPasient(int32 Nr);
	void GaaTil(ESkjerm Ny);
	void VisOverlegg(EOverlegg Nytt);
	void VisOrd(int32 Nr);
	void Maal(int32 Nr);
	void Avslutt();        // fra legens svar til tilbakemeldingen, og lagrer resultatet
	void TilValg();
	void Lagre() const;

	/** Sier fra at noe som vises er endret. */
	void Endret() { ++Versjon; }

	const kjerne::Pasient* Pasient() const { return Okt ? &Okt->P : nullptr; }

	// Replikken skrives fram bokstav for bokstav
	void Tikk(float Sekunder);
	FString SynligReplikk() const { return Replikk.Left(FMath::FloorToInt32(Skrevet)); }
	bool Skriver() const { return Skrevet < static_cast<float>(Replikk.Len()); }
	/** Bokstaven pasienten uttaler nå, eller 0 når pasienten tier. */
	TCHAR Uttales() const;
	void VisHeleReplikken() { Skrevet = static_cast<float>(Replikk.Len()); }

	std::vector<kjerne::Pasient> Pasienter;
	std::vector<kjerne::Ord> Ordliste;
	std::vector<kjerne::Kilde> Kilder;
	TUniquePtr<kjerne::Okt> Okt;
	kjerne::Fremgang Fremgang;
	kjerne::Tilbakemelding Resultat;

	ESkjerm Skjerm = ESkjerm::Valg;
	EOverlegg Overlegg = EOverlegg::Ingen;
	int32 Pasientnr = INDEX_NONE, ValgtSted = INDEX_NONE, ValgtMaaling = INDEX_NONE, ValgtOrd = INDEX_NONE;
	FString Beskjed;
	int32 Versjon = 0;
	bool bAvslutt = false;

private:
	FString Lagringsfil;
	FString Replikk;
	int32 Replikknr = 0;
	float Skrevet = 0.0f;
};
