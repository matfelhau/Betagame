// Automatisk prøve av spillet, startet fra kommandolinjen:
//   -Selvtest       prøver at musen treffer riktig, og kjøper 50 aksjer med Buy
//   -Bilde=<fil>    tar et skjermbilde etter -Etter=<sekunder>, og avslutter
#include "Spiller.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

#include "Kjerne/Maskin.h"
#include "Skjerm.h"

void ASpiller::TestTast(const FKey& Tast, bool bNed)
{
	// Samme vei som ekte taster går: fra vinduet, gjennom visningen og hit.
	if (UGameViewportClient* V = GetWorld()->GetGameViewport())
	{
		V->InputKey(FInputKeyEventArgs(V->Viewport, FInputDeviceId::CreateFromInternalId(0), Tast, bNed ? IE_Pressed : IE_Released, FPlatformTime::Cycles64()));
	}
}

void ASpiller::KjorTest(float DeltaTime)
{
	kjerne::Maskin* M = Skjerm ? Skjerm->HentMaskin() : nullptr;
	if (!M) return;
	Testtid += DeltaTime;
	const FIntPoint Buy(440, 664);

	if (bSelvtest && Teststeg == 0 && Alder > 5.0f)
	{
		// Musen skal treffe punktet den peker på, over hele glasset.
		int32 Verst = 0, Bom = 0;
		for (int32 Y = 4; Y < kjerne::SkjermH; Y += 38)
		{
			for (int32 X = 4; X < kjerne::SkjermB; X += 50)
			{
				FVector2D Sted;
				FVector Start, Retning;
				FIntPoint P;
				if (ProjectWorldLocationToScreen(Skjerm->PunktIRommet(FIntPoint(X, Y)), Sted)
					&& DeprojectScreenPositionToWorld(Sted.X, Sted.Y, Start, Retning) && Skjerm->FinnPunkt(Start, Retning, P))
				{
					Verst = FMath::Max3(Verst, FMath::Abs(P.X - X), FMath::Abs(P.Y - Y));
				}
				else ++Bom;
			}
		}
		UE_LOG(LogTemp, Display, TEXT("SELVTEST mus: %s, storste avvik %d punkter, %d bom"), Verst <= 1 && Bom == 0 ? TEXT("OK") : TEXT("FEIL"), Verst, Bom);
		AntallFoer = M->M.Pos[0].Antall;
		bTestmus = ProjectWorldLocationToScreen(Skjerm->PunktIRommet(Buy), Testmus);
		Teststeg = 1;
	}
	else if (Teststeg == 1 && M->M.Aapent())
	{
		for (const FKey& T : {EKeys::Five, EKeys::Zero}) { TestTast(T, true); TestTast(T, false); }
		Testtid = 0; Teststeg = 2;
	}
	else if (Teststeg == 2 && Testtid > 0.3f) { TestTast(EKeys::LeftMouseButton, true); Testtid = 0; Teststeg = 3; }
	else if (Teststeg == 3 && Testtid > 0.15f) { TestTast(EKeys::LeftMouseButton, false); Testtid = 0; Teststeg = 4; }
	else if (Teststeg == 4 && Testtid > 0.5f)
	{
		const int64 Kjopt = M->M.Pos[0].Antall - AntallFoer;
		UE_LOG(LogTemp, Display, TEXT("SELVTEST Buy: %s, kjopte %lld av 50"), Kjopt == 50 ? TEXT("OK") : TEXT("FEIL"), Kjopt);
		Teststeg = 5;
	}

	if (Teststeg < 10 && (!bSelvtest || Teststeg == 5) && Alder > Bildetid)
	{
		if (!Bildefil.IsEmpty()) FScreenshotRequest::RequestScreenshot(Bildefil, false, false);
		Testtid = 0; Teststeg = 10;
	}
	else if (Teststeg == 10 && Testtid > 2.0f) { Teststeg = 11; ConsoleCommand(TEXT("quit")); }
}
