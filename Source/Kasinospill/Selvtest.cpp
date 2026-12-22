// Automatisk prøve av spillet, startet fra kommandolinjen. Den har sin egen lagringsfil, Saved/Selvtest.txt.
//   -Selvtest                spiller to kvelder og avslutter. Loggen har én linje «SELVTEST» per sjekk.
//   -Bildemappe=<full sti>   lagrer skjermbilder underveis
#include "Spiller.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Widgets/SWindow.h"

#include "Grensesnitt.h"
#include "Lokalet.h"

using kasino::EFase;
using kasino::ETing;

void ASpiller::Sjekk(const FString& Navn, bool bOk)
{
	if (!bOk) ++Testfeil;
	UE_LOG(LogTemp, Display, TEXT("SELVTEST %s: %s"), bOk ? TEXT("OK") : TEXT("FEIL"), *Navn);
}

void ASpiller::Bilde(const FString& Navn)
{
	if (!Bildemappe.IsEmpty()) FScreenshotRequest::RequestScreenshot(Bildemappe / Navn + TEXT(".png"), true, false);
	Testpause = 1.0f;
}

void ASpiller::LagTest()
{
	FParse::Value(FCommandLine::Get(), TEXT("Bildemappe="), Bildemappe);
	const auto Steg = [this](TFunction<bool()> F) { Teststeg.Add(MoveTemp(F)); };
	const auto Vent = [this, Steg](float Sekunder) { Steg([this, Sekunder] { return Stegtid > Sekunder; }); };
	const auto Trykk = [this, Steg](const TCHAR* Navn)
	{
		Steg([this, Navn]
		{
			// Ekte museklikk på knappen, gjennom vinduet
			UGameViewportClient* V = GetWorld()->GetGameViewport();
			FVector2D P;
			const bool bFunnet = V && V->GetWindow() && Grensesnitt->FinnMidten(Navn, P);
			if (bFunnet)
			{
				FSlateApplication& Slate = FSlateApplication::Get();
				Slate.SetCursorPos(P);
				Slate.OnMouseDown(V->GetWindow()->GetNativeWindow(), EMouseButtons::Left, P);
				Slate.OnMouseUp(EMouseButtons::Left, P);
			}
			Sjekk(FString::Printf(TEXT("knappen %s finnes"), Navn), bFunnet);
			Testpause = 0.3f;
			return true;
		});
	};
	const auto Sett = [this, Steg](ETing Type, int32 X, int32 Y)
	{
		Steg([this, Type, X, Y]
		{
			const int32 For = static_cast<int32>(Spill.Tingene.size());
			if (Bygger != static_cast<int32>(Type)) VelgBygg(static_cast<int32>(Type));
			Testrute = {X, Y};
			KlikkGulv();
			Avbryt();
			Testrute = {-1, -1};
			Sjekk(FString::Printf(TEXT("satte ting %d på %d,%d"), static_cast<int32>(Type), X, Y), static_cast<int32>(Spill.Tingene.size()) == For + 1);
			Testpause = 0.1f;
			return true;
		});
	};

	Vent(6.0f);
	Steg([this] { Bilde(TEXT("01-velkommen")); return true; });
	Trykk(TEXT("lukk"));
	Steg([this] { Sjekk(TEXT("museklikk lukker velkomsten"), Vindu == EVindu::Ingen); Vindu = EVindu::Ingen; return true; });
	Steg([this]
	{
		// Musen må treffe den ruten den peker på
		bool bAlle = true;
		const kasino::Lokale& L = kasino::Lokaldata(Spill.Niva);
		for (int32 X = 0; X < L.B; X += 3) for (int32 Y = 0; Y < L.H; Y += 2)
		{
			FVector2D P;
			FVector Fra, Vei;
			bool bOk = ProjectWorldLocationToScreen(ALokalet::Punkt(X, Y, 15.0), P) && DeprojectScreenPositionToWorld(static_cast<float>(P.X), static_cast<float>(P.Y), Fra, Vei);
			const FVector T = Fra + Vei * ((15.0 - Fra.Z) / Vei.Z);
			bOk &= T.Equals(ALokalet::Punkt(X, Y, 15.0), 5.0);
			bAlle &= bOk;
		}
		Sjekk(TEXT("skjermen og gulvet stemmer overens"), bAlle);
		return true;
	});
	Trykk(TEXT("kjop0"));
	Steg([this] { Sjekk(TEXT("museklikk velger automaten"), Bygger == 0); return true; });
	Sett(ETing::Automat, 2, 0);
	Sett(ETing::Automat, 3, 0);
	Sett(ETing::Automat, 4, 0);
	Sett(ETing::Automat, 5, 0);
	Steg([this] { VelgBygg(1); Testrute = {5, 3}; Testpause = 0.6f; return true; });
	Steg([this] { Bilde(TEXT("02-plassere")); return true; });
	Steg([this] { Avbryt(); Testrute = {-1, -1}; return true; });
	Sett(ETing::Automat, 6, 0);
	Vent(1.0f);
	Steg([this] { Bilde(TEXT("03-klar")); return true; });
	Trykk(TEXT("aapne"));
	Steg([this] { Sjekk(TEXT("museklikk åpner dørene"), Spill.Fase == EFase::Aapent); if (Spill.Fase != EFase::Aapent) Aapne(); return true; });
	Steg([this] { return Spill.Tid > 22.0 || Stegtid > 40.0f; });
	Steg([this] { Sjekk(TEXT("gjestene spiller"), Spill.Kvelden.Inn[0] > 0); Bilde(TEXT("04-kveld")); return true; });
	Steg([this] { Fart = 4; return true; });
	Steg([this] { return Spill.Fase != EFase::Aapent || Stegtid > 60.0f; });
	Vent(1.5f);
	Steg([this] { Sjekk(TEXT("kvelden gjøres opp"), Spill.Fase == EFase::Oppgjor); Bilde(TEXT("05-oppgjor")); return true; });
	Trykk(TEXT("neste"));
	Steg([this]
	{
		Sjekk(TEXT("museklikk starter neste kveld"), Spill.Fase == EFase::Planlegg && Spill.Kveld == 2);
		FString Lagret;
		kasino::Spill Kopi(1);
		Sjekk(TEXT("spillet er lagret"), FFileHelper::LoadFileToString(Lagret, *Lagringsfil) && Kopi.Last(TCHAR_TO_UTF8(*Lagret)) && Kopi.Kasse == Spill.Kasse && Kopi.Kveld == 2);
		// Resten prøves med et stort kasino
		Spill.Kasse = 400000;
		Utvid();
		Utvid();
		Sjekk(TEXT("lokalet kan utvides"), Spill.Niva == 2);
		Spill.Omdomme = 75;
		return true;
	});
	Sett(ETing::Rulett, 9, 2);
	Sett(ETing::Rulett, 12, 2);
	Sett(ETing::Rulett, 15, 2);
	Sett(ETing::Bar, 5, 3);
	Sett(ETing::Bar, 11, 8);
	Sett(ETing::Blackjack, 2, 5);
	Sett(ETing::Blackjack, 5, 6);
	Sett(ETing::Blackjack, 9, 5);
	Sett(ETing::Blackjack, 12, 5);
	Sett(ETing::Blackjack, 15, 5);
	for (int32 X = 8; X < 18; ++X) Sett(ETing::Automat, X, 0);
	for (int32 X = 1; X < 10; ++X) Sett(ETing::Automat, X, 8);
	Vent(2.0f);
	Steg([this] { Bilde(TEXT("06-palasset")); return true; });
	Steg([this] { Fart = 2; Aapne(); return true; });
	Steg([this] { return Spill.Tid > 45.0 || Stegtid > 60.0f; });
	Steg([this] { Bilde(TEXT("07-palasset-kveld")); return true; });
	Steg([this] { Fart = 4; return true; });
	Steg([this] { return Spill.Fase != EFase::Aapent || Stegtid > 60.0f; });
	Steg([this] { Sjekk(TEXT("den store kvelden gjøres opp"), Spill.Fase == EFase::Oppgjor); Neste(); return true; });
	Steg([this] { Spill.Kasse = 300000; Utvid(); Sjekk(TEXT("bygget kan kjøpes"), Vindu == EVindu::Seier); Testpause = 1.0f; return true; });
	Steg([this] { Bilde(TEXT("08-seier")); return true; });
	Steg([this]
	{
		UE_LOG(LogTemp, Display, TEXT("SELVTEST FERDIG: %d feil"), Testfeil);
		ConsoleCommand(TEXT("quit"));
		return true;
	});
}

void ASpiller::KjorTest(float DeltaTime)
{
	if (Testpause > 0.0f) { Testpause -= DeltaTime; return; }
	if (!Teststeg.IsValidIndex(Stegnr)) return;
	Stegtid += DeltaTime;
	if (Teststeg[Stegnr]()) { ++Stegnr; Stegtid = 0.0f; }
}
