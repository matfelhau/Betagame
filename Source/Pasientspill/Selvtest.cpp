// Automatisk prøve av spillet, startet fra kommandolinjen. Prøvene bruker sin egen lagringsfil, Saved/Selvtest.txt.
//   -Selvtest                    spiller gjennom den første pasienten med mus og taster, og avslutter
//   -Bildemappe=<mappe>          lagrer skjermbilder underveis i selvtesten
//   -Bilde=<fil> -Skjerm=<navn>  ett skjermbilde uten test, og avslutter. Navn: valg, rom, journal, se, samtale, maal,
//                                vurder, tiltak, isbar, legen, tilbake, ordliste eller pause
//   -Pasient=<id> -Etter=<sek>   hvilken pasient og hvor lenge det ventes før bildet
//   -Tekst=<0, 1 eller 2>        tekststørrelsen på bildet
#include "Spiller.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

#include "Grensesnitt.h"
#include "Pasientaktor.h"
#include "Spill.h"

using kjerne::EFase;

namespace
{
int32 FinnValg(const std::vector<kjerne::Valg>& Alle, bool bRiktig)
{
	for (size_t I = 0; I < Alle.size(); ++I) if (Alle[I].Riktig == bRiktig) return static_cast<int32>(I);
	return 0;
}
}

void ASpiller::TestTast(const FKey& Tast)
{
	// Samme vei som ekte taster går: fra vinduet, gjennom visningen og hit
	UGameViewportClient* V = GetWorld()->GetGameViewport();
	if (!V) return;
	for (const EInputEvent Hva : {IE_Pressed, IE_Released})
	{
		V->InputKey(FInputKeyEventArgs(V->Viewport, FInputDeviceId::CreateFromInternalId(0), Tast, Hva, FPlatformTime::Cycles64()));
	}
}

bool ASpiller::TestKlikk(const FString& Navn)
{
	UGameViewportClient* V = GetWorld()->GetGameViewport();
	FVector2D Punkt = FVector2D::ZeroVector;
	if (!V || !V->GetWindow() || !Grensesnitt || !Grensesnitt->FinnMidten(Navn, Punkt)) return false;
	FSlateApplication& Slate = FSlateApplication::Get();
	Slate.OnMouseDown(V->GetWindow()->GetNativeWindow(), EMouseButtons::Left, Punkt);
	Slate.OnMouseUp(EMouseButtons::Left, Punkt);
	return true;
}

void ASpiller::Sjekk(const FString& Navn, bool bOk)
{
	if (!bOk) ++Testfeil;
	UE_LOG(LogTemp, Display, TEXT("SELVTEST %s: %s"), bOk ? TEXT("OK") : TEXT("FEIL"), *Navn);
}

void ASpiller::LagTest()
{
	const TCHAR* Linje = FCommandLine::Get();
	FString Bildefil, Navn = TEXT("valg"), Id;
	float Etter = 8.0f;
	FParse::Value(Linje, TEXT("Bilde="), Bildefil);
	FParse::Value(Linje, TEXT("Skjerm="), Navn);
	FParse::Value(Linje, TEXT("Pasient="), Id);
	FParse::Value(Linje, TEXT("Etter="), Etter);
	FParse::Value(Linje, TEXT("Bildemappe="), Bildemappe);
	if (FParse::Param(Linje, TEXT("Selvtest"))) LagGjennomspilling();
	else if (!Bildefil.IsEmpty())
	{
		int32 Nr = 0;
		for (size_t I = 0; I < Spill->Pasienter.size(); ++I) if (Str(Spill->Pasienter[I].Id) == Id) Nr = static_cast<int32>(I);
		FParse::Value(Linje, TEXT("Tekst="), Spill->Fremgang.Tekststorrelse);
		Spill->Fremgang.Tekststorrelse = FMath::Clamp(Spill->Fremgang.Tekststorrelse, 0, 2);
		if (!VisSkjerm(Navn, Nr)) UE_LOG(LogTemp, Error, TEXT("Kan ikke vise skjermen %s"), *Navn);
		Teststeg.Add([this, Etter] { return Alder > Etter; });
		Teststeg.Add([this, Bildefil] { FScreenshotRequest::RequestScreenshot(Bildefil, true, false); Testpause = 1.5f; return true; });
		Teststeg.Add([this] { ConsoleCommand(TEXT("quit")); return true; });
	}
}

bool ASpiller::VisSkjerm(const FString& Navn, int32 Pasientnr)
{
	if (Navn == TEXT("valg")) { Spill->Endret(); return true; }
	if (Navn == TEXT("ordliste")) { Spill->VisOverlegg(EOverlegg::Ordliste); return true; }
	Spill->StartPasient(Pasientnr);
	if (!Spill->Okt) return false;
	if (Navn == TEXT("rom")) return true;
	if (Navn == TEXT("journal")) { Spill->VisOverlegg(EOverlegg::Journal); return true; }

	// En halvveis utfylt samtale, slik at bildet viser alle delene
	kjerne::Okt& O = *Spill->Okt;
	const kjerne::Pasient& P = O.P;
	Spill->GaaTil(ESkjerm::Samtale);
	O.Spor(0);
	const bool bAlt = Navn != TEXT("samtale") && Navn != TEXT("se");
	for (size_t I = 0; I < P.Maalinger.size(); ++I)
	{
		const std::string& Id = P.Maalinger[I].Id;
		if (!bAlt && Id == "bevissthet") continue;
		O.Maal(static_cast<int32>(I));
		O.SettPoeng(Id, kjerne::NewsPoeng(Id, P.Maalinger[I].Maalt));
	}
	if (Navn == TEXT("samtale")) return true;
	if (Navn == TEXT("se")) { Spill->GaaTil(ESkjerm::Se); O.Se(0); Spill->ValgtSted = 0; return true; }
	if (Navn == TEXT("maal")) { Spill->Maal(0); return true; }
	if (Navn == TEXT("tiltak")) { Spill->GaaTil(ESkjerm::Tiltak); return true; }
	if (Navn == TEXT("pause")) { Spill->VisOverlegg(EOverlegg::Pause); return true; }
	O.Se(0);
	O.VelgMistanke(FinnValg(P.Mistanke, true));
	O.VelgHast(FinnValg(P.Hast, true));
	if (Navn == TEXT("vurder")) { Spill->GaaTil(ESkjerm::Vurder); return true; }
	Spill->GaaTil(ESkjerm::Isbar);
	if (Navn == TEXT("isbar")) return true;
	for (const std::vector<kjerne::Valg>& B : P.Isbar) O.VelgIsbar(FinnValg(B, true));
	Spill->Skjerm = ESkjerm::Legen;
	Spill->Endret();
	if (Navn == TEXT("legen")) return true;
	Spill->Avslutt();
	return Navn == TEXT("tilbake");
}

void ASpiller::LagGjennomspilling()
{
	auto Gjor = [this](TFunction<void()> F, float Pause = 0.15f) { Teststeg.Add([this, F, Pause] { F(); Testpause = Pause; return true; }); };
	auto Trykk = [this, Gjor](FKey T) { Gjor([this, T] { TestTast(T); }); };
	auto Klikk = [this, Gjor](const FString& Navn)
	{
		Gjor([this, Navn] { if (!Grensesnitt || !Grensesnitt->RullTil(Navn)) Sjekk(TEXT("finner knappen ") + Navn, false); });
		Gjor([this, Navn] { if (!TestKlikk(Navn)) Sjekk(TEXT("klikker på ") + Navn, false); });
	};
	auto Foto = [this, Gjor](const TCHAR* Navn)
	{
		const FString Fil = Bildemappe / FString(Navn) + TEXT(".png");
		if (!Bildemappe.IsEmpty()) Gjor([Fil] { FScreenshotRequest::RequestScreenshot(Fil, true, false); }, 0.8f);
	};
	auto Test = [this, Gjor](const TCHAR* Navn, TFunction<bool()> F) { Gjor([this, Tekst = FString(Navn), F] { Sjekk(Tekst, F()); }, 0.0f); };

	Teststeg.Add([this] { return Alder > 4.0f; });
	Test(TEXT("alle tre pasientene er lastet"), [this] { return Spill->Pasienter.size() == 3; });
	Test(TEXT("ordlisten og kildene er lastet"), [this] { return !Spill->Ordliste.empty() && !Spill->Kilder.empty(); });
	if (Spill->Pasienter.empty())
	{
		Gjor([this] { ConsoleCommand(TEXT("quit")); });
		return;
	}
	const kjerne::Pasient& P = Spill->Pasienter[0];

	Foto(TEXT("01-valg"));
	Trykk(EKeys::One);
	Test(TEXT("tasten 1 åpner den første pasienten"), [this] { return Spill->Skjerm == ESkjerm::Rom && Spill->Pasientnr == 0; });
	Test(TEXT("pasienten har en modell"), [this] { return Pasient && Pasient->HarModell(); });
	Gjor([] {}, 2.0f);
	Foto(TEXT("02-rom"));
	Klikk(TEXT("les_journal"));
	Test(TEXT("journalen åpnes med mus"), [this] { return Spill->Overlegg == EOverlegg::Journal; });
	Foto(TEXT("03-journal"));
	Trykk(EKeys::Escape);
	Test(TEXT("Esc lukker journalen"), [this] { return Spill->Overlegg == EOverlegg::Ingen; });
	Trykk(EKeys::Enter);
	Test(TEXT("Enter går bort til pasienten"), [this] { return Spill->Skjerm == ESkjerm::Samtale && Spill->Okt->Fase() == EFase::Hos; });
	Gjor([] {}, 0.3f);
	Test(TEXT("munnen beveger seg mens pasienten snakker"), [this]
	{
		float Storst = 0.0f;
		for (int32 I = 1; I <= 14; ++I) Storst = FMath::Max(Storst, Pasient->Styrke(FString::Printf(TEXT("AA_VI_%02d"), I)));
		return Spill->Skriver() && Storst > 0.02f;
	});
	Trykk(EKeys::SpaceBar);
	Test(TEXT("mellomrom viser hele replikken"), [this] { return !Spill->Skriver(); });

	// Ordlisten
	Trykk(EKeys::O);
	Klikk(TEXT("ord:3"));
	Test(TEXT("ordlisten viser ordet man trykker på"), [this] { return Spill->Overlegg == EOverlegg::Ordliste && Spill->ValgtOrd == 3; });
	Foto(TEXT("04-ordliste"));
	Trykk(EKeys::O);

	// Se
	Trykk(EKeys::S);
	for (size_t I = 0; I < P.Ser.size(); ++I) Klikk(FString::Printf(TEXT("sted:%d"), static_cast<int32>(I)));
	Test(TEXT("alle stedene er sett"), [this, &P] { for (size_t I = 0; I < P.Ser.size(); ++I) if (!Spill->Okt->HarSett(static_cast<int32>(I))) return false; return true; });
	Trykk(EKeys::One);
	Gjor([] {}, 2.2f);
	Foto(TEXT("05-se"));

	// Spørsmålene. Det første med tast, resten med mus, også de som må rulles fram.
	Trykk(EKeys::P);
	Trykk(EKeys::One);
	Test(TEXT("tasten 1 stiller det første spørsmålet"), [this] { return Spill->Okt->HarSpurt(0); });
	Gjor([] {}, 2.0f);
	Foto(TEXT("06-samtale"));
	TSet<int32> Stilt = {0};
	for (bool bNoeNytt = true; bNoeNytt;)
	{
		bNoeNytt = false;
		for (size_t I = 0; I < P.Sporsmaal.size(); ++I)
		{
			const kjerne::Sporsmal& Q = P.Sporsmaal[I];
			bool bKan = Q.God && !Stilt.Contains(static_cast<int32>(I));
			for (const std::string& K : Q.Krever) for (size_t J = 0; J < P.Sporsmaal.size(); ++J) if (P.Sporsmaal[J].Id == K && !Stilt.Contains(static_cast<int32>(J))) bKan = false;
			if (!bKan) continue;
			Stilt.Add(static_cast<int32>(I));
			bNoeNytt = true;
			Klikk(FString::Printf(TEXT("sporsmal:%d"), static_cast<int32>(I)));
		}
	}
	Test(TEXT("alle de gode spørsmålene er stilt"), [this, &P]
	{
		for (size_t I = 0; I < P.Sporsmaal.size(); ++I) if (P.Sporsmaal[I].God && !Spill->Okt->HarSpurt(static_cast<int32>(I))) return false;
		return true;
	});

	// Målingene. Enter tar neste, og poengene settes med talltastene. Den første får feil poeng først.
	const FKey Poengtast[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three};
	Trykk(EKeys::M);
	bool bForste = true;
	for (const kjerne::Maaling& M : P.Maalinger)
	{
		Trykk(EKeys::Enter);
		const int32 Poeng = kjerne::NewsPoeng(M.Id, M.Maalt);
		if (Poeng < 0) continue;
		if (bForste)
		{
			Trykk(Poengtast[Poeng == 0 ? 3 : 0]);
			Test(TEXT("feil NEWS2-poeng blir ikke godtatt"), [this, Id = M.Id, Poeng] { return Spill->Okt->Poeng(Id) != kjerne::Okt::Ingen && Spill->Okt->Poeng(Id) != Poeng; });
			Foto(TEXT("07-maal-feil"));
			bForste = false;
		}
		Trykk(Poengtast[Poeng]);
	}
	Test(TEXT("NEWS2 er regnet ut"), [this, &P]
	{
		int32 Sum = 0;
		for (const kjerne::Maaling& M : P.Maalinger) Sum += FMath::Max(0, kjerne::NewsPoeng(M.Id, M.Maalt));
		return Spill->Okt->Poengsum() == Sum;
	});
	Foto(TEXT("08-maal"));

	// Vurdering og tiltak
	Trykk(EKeys::R);
	Test(TEXT("legen kan ikke ringes før vurderingen"), [this] { return Spill->Skjerm == ESkjerm::Vurder && !Spill->Beskjed.IsEmpty(); });
	Klikk(FString::Printf(TEXT("mistanke:%d"), FinnValg(P.Mistanke, true)));
	Klikk(FString::Printf(TEXT("hast:%d"), FinnValg(P.Hast, true)));
	Test(TEXT("vurderingen er klar"), [this] { return Spill->Okt->KanRinge(); });
	Foto(TEXT("09-vurder"));
	Trykk(EKeys::T);
	for (const bool bForst : {true, false})
	{
		for (size_t I = 0; I < P.AlleTiltak.size(); ++I)
		{
			const kjerne::Tiltak& T = P.AlleTiltak[I];
			if (T.Forst == bForst && T.Type == kjerne::ETiltak::Viktig) Klikk(FString::Printf(TEXT("tiltak:%d"), static_cast<int32>(I)));
		}
	}
	Test(TEXT("de viktige tiltakene er gjort"), [this, &P]
	{
		for (size_t I = 0; I < P.AlleTiltak.size(); ++I) if (P.AlleTiltak[I].Type == kjerne::ETiltak::Viktig && !Spill->Okt->HarGjort(static_cast<int32>(I))) return false;
		return true;
	});
	Gjor([] {}, 2.0f);
	Foto(TEXT("10-tiltak"));

	// Legen og tilbakemeldingen
	Trykk(EKeys::R);
	Foto(TEXT("11-isbar"));
	for (const std::vector<kjerne::Valg>& B : P.Isbar) Klikk(FString::Printf(TEXT("isbar:%d"), FinnValg(B, true)));
	Test(TEXT("legen svarer"), [this] { return Spill->Skjerm == ESkjerm::Legen; });
	Trykk(EKeys::SpaceBar);
	Foto(TEXT("12-legen"));
	Trykk(EKeys::Enter);
	Test(TEXT("tilbakemeldingen er god og uten alvorlige feil"), [this]
	{
		return Spill->Skjerm == ESkjerm::Tilbake && Spill->Resultat.Nivaa == kjerne::ENivaa::Godt && Spill->Resultat.Alvorlig.empty();
	});
	Gjor([] {}, 2.0f);
	Foto(TEXT("13-tilbake"));

	// Lagring og meny
	Trykk(EKeys::Enter);
	Trykk(EKeys::Escape);
	Trykk(EKeys::Two);
	Trykk(EKeys::Three);
	Test(TEXT("resultatet og valgene er lagret"), [&P]
	{
		FString Fil;
		if (!FFileHelper::LoadFileToString(Fil, *(FPaths::ProjectSavedDir() / TEXT("Selvtest.txt")))) return false;
		const kjerne::Fremgang F = kjerne::Fremgang::Last(TCHAR_TO_UTF8(*Fil));
		return F.Beste.count(P.Id) == 1 && F.Tekststorrelse == 1 && !F.Hint;
	});
	Foto(TEXT("14-meny"));
	Gjor([this] { UE_LOG(LogTemp, Display, TEXT("SELVTEST FERDIG: %d feil"), Testfeil); });
	Trykk(EKeys::Five); // Avslutt spillet
	Teststeg.Add([] { return false; });
}

void ASpiller::KjorTest(float DeltaTime)
{
	if (Stegnr >= Teststeg.Num()) return;
	Testpause -= DeltaTime;
	if (Testpause > 0.0f) return;
	Stegtid += DeltaTime;
	if (Teststeg[Stegnr]()) { ++Stegnr; Stegtid = 0.0f; }
	else if (Stegtid > 25.0f)
	{
		Sjekk(FString::Printf(TEXT("steg %d ble aldri ferdig"), Stegnr), false);
		Stegnr = Teststeg.Num();
		ConsoleCommand(TEXT("quit"));
	}
}
