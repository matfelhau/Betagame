#include "Spill.h"

#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
constexpr float BokstaverPerSekund = 38.0f;

std::string LesFil(const FString& Sti)
{
	TArray<uint8> Data;
	if (!FFileHelper::LoadFileToArray(Data, *Sti)) UE_LOG(LogTemp, Error, TEXT("Fant ikke %s"), *Sti);
	return std::string(reinterpret_cast<const char*>(Data.GetData()), static_cast<size_t>(Data.Num()));
}

void SkrivFeil(const FString& Fil, kjerne::Tekster& Feil)
{
	for (const std::string& F : Feil) UE_LOG(LogTemp, Error, TEXT("%s: %s"), *Fil, *Str(F));
	Feil.clear();
}
}

void FSpill::Last(const FString& Fil)
{
	const FString Mappe = FPaths::ProjectContentDir() / TEXT("Kasus");
	kjerne::Tekster Feil;
	kjerne::LesOrdliste(LesFil(Mappe / TEXT("ordliste.json")), Ordliste, Feil);
	SkrivFeil(TEXT("ordliste.json"), Feil);
	kjerne::LesKilder(LesFil(Mappe / TEXT("kilder.json")), Kilder, Feil);
	SkrivFeil(TEXT("kilder.json"), Feil);
	for (const TCHAR* Navn : {TEXT("arvid.json"), TEXT("solveig.json"), TEXT("leif.json")})
	{
		// En pasient med feil i filen blir ikke med, så spilleren aldri møter halve opplysninger
		kjerne::Pasient P;
		if (kjerne::LesPasient(LesFil(Mappe / Navn), P, Feil) && kjerne::Valider(P, Kilder, Feil)) Pasienter.push_back(MoveTemp(P));
		SkrivFeil(Navn, Feil);
	}

	Lagringsfil = Fil;
	if (FPaths::FileExists(Lagringsfil)) Fremgang = kjerne::Fremgang::Last(LesFil(Lagringsfil));
	Endret();
}

void FSpill::Lagre() const
{
	if (!FFileHelper::SaveStringToFile(Str(Fremgang.Lagre()), *Lagringsfil, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogTemp, Error, TEXT("Klarte ikke å lagre til %s"), *Lagringsfil);
	}
}

void FSpill::StartPasient(int32 Nr)
{
	if (Nr < 0 || static_cast<size_t>(Nr) >= Pasienter.size()) return;
	Pasientnr = Nr;
	Okt = MakeUnique<kjerne::Okt>(Pasienter[static_cast<size_t>(Nr)], FPlatformTime::Cycles());
	Skjerm = ESkjerm::Rom;
	Overlegg = EOverlegg::Ingen;
	ValgtSted = ValgtMaaling = INDEX_NONE;
	Replikk.Empty();
	Replikknr = 0;
	Skrevet = 0.0f;
	Beskjed.Empty();
	Endret();
}

void FSpill::GaaTil(ESkjerm Ny)
{
	if (!Okt) return;
	if (Okt->Fase() == kjerne::EFase::Rom) Okt->GaaInn();
	if (Ny == ESkjerm::Isbar)
	{
		if (Okt->KanRinge()) Okt->RingLegen();
		else
		{
			GaaTil(ESkjerm::Vurder);
			Beskjed = TEXT("Velg først hva du mistenker, og hvor raskt det haster. Da er du klar til å ringe.");
			return;
		}
	}
	else if (Okt->Fase() != kjerne::EFase::Hos) return;
	Skjerm = Ny;
	Beskjed.Empty();
	Endret();
}

void FSpill::VisOverlegg(EOverlegg Nytt)
{
	if (Nytt == EOverlegg::Journal && !Okt) return;
	Overlegg = Nytt;
	Endret();
}

void FSpill::VisOrd(int32 Nr)
{
	ValgtOrd = Nr;
	VisOverlegg(EOverlegg::Ordliste);
}

void FSpill::Maal(int32 Nr)
{
	GaaTil(ESkjerm::Maal);
	if (Skjerm != ESkjerm::Maal) return;
	ValgtMaaling = Nr;
	Okt->Maal(Nr);
}

void FSpill::Avslutt()
{
	if (!Okt || Okt->Fase() != kjerne::EFase::Legen) return;
	Okt->Avslutt();
	Resultat = Okt->Oppsummer();
	Fremgang.Fullfort(Okt->P.Id, Resultat.Prosent);
	Lagre();
	Skjerm = ESkjerm::Tilbake;
	Endret();
}

void FSpill::TilValg()
{
	Okt.Reset();
	Pasientnr = INDEX_NONE;
	Skjerm = ESkjerm::Valg;
	Overlegg = EOverlegg::Ingen;
	Endret();
}

void FSpill::Tikk(float Sekunder)
{
	if (!Okt) return;
	const kjerne::Replikk& R = Okt->SisteReplikk();
	if (R.Nr != Replikknr)
	{
		Replikknr = R.Nr;
		Replikk = FString(TEXT("«")) + Str(R.Tekst) + TEXT("»");
		Skrevet = 0.0f;
	}
	// Teksten venter mens et vindu ligger over
	if (Skriver() && Overlegg == EOverlegg::Ingen) Skrevet += Sekunder * BokstaverPerSekund;
}

TCHAR FSpill::Uttales() const
{
	if (!Okt || Okt->SisteReplikk().Hvem != "pasient" || !Skriver() || Overlegg != EOverlegg::Ingen) return 0;
	const int32 Sted = FMath::FloorToInt32(Skrevet);
	return Replikk.IsValidIndex(Sted) ? FChar::ToLower(Replikk[Sted]) : 0;
}
