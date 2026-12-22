// Automatisk prøve av spillet, startet fra kommandolinjen. Testene bruker sin egen lagringsfil.
//   -Selvtest -Fro=7 -HoppOver   mus, Buy, Sell, Mail, avisen, Store og lagring. Slutter med «Save and shut down»
//   -SelvtestLast                laster lagringen fra testen over, etter en omstart
//   -SelvtestOppstart -Fro=7     oppstartsskjermen i et nytt spill
//   -Bildemappe=<mappe>          skjermbilder underveis i testene
//   -Bilde=<fil> -Etter=<sek>    ett skjermbilde uten test, og avslutter
#include "Spiller.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

#include "Kjerne/Maskin.h"
#include "Skjerm.h"

using namespace kjerne;

void ASpiller::TestTast(const FKey& Tast, bool bNed)
{
	// Samme vei som ekte taster går: fra vinduet, gjennom visningen og hit.
	if (UGameViewportClient* V = GetWorld()->GetGameViewport())
	{
		V->InputKey(FInputKeyEventArgs(V->Viewport, FInputDeviceId::CreateFromInternalId(0), Tast, bNed ? IE_Pressed : IE_Released, FPlatformTime::Cycles64()));
	}
}

void ASpiller::Sjekk(const TCHAR* Navn, bool bOk)
{
	if (!bOk) ++Testfeil;
	UE_LOG(LogTemp, Display, TEXT("SELVTEST %s: %s"), bOk ? TEXT("OK") : TEXT("FEIL"), Navn);
}

bool ASpiller::LagretErLik() const
{
	TArray<uint8> Fil;
	const std::vector<uint8_t> Naa = Skjerm->HentMaskin()->M.Lagre();
	return FFileHelper::LoadFileToArray(Fil, *ASkjerm::Lagringsfil()) && Fil.Num() == static_cast<int32>(Naa.size())
		&& FMemory::Memcmp(Fil.GetData(), Naa.data(), Naa.size()) == 0;
}

void ASpiller::LagTest()
{
	const TCHAR* Linje = FCommandLine::Get();
	FParse::Value(Linje, TEXT("Bilde="), Bildefil);
	FParse::Value(Linje, TEXT("Etter="), Bildetid);
	FParse::Value(Linje, TEXT("Bildemappe="), Bildemappe);
	const bool bHele = FParse::Param(Linje, TEXT("Selvtest"));
	const bool bLast = FParse::Param(Linje, TEXT("SelvtestLast"));
	const bool bOppstart = FParse::Param(Linje, TEXT("SelvtestOppstart"));

	auto Gjor = [this](TFunction<void()> F, float Pause = 0.25f) { Teststeg.Add([this, F, Pause] { F(); Testpause = Pause; return true; }); };
	auto VentPaa = [this](TFunction<bool()> F) { Teststeg.Add(MoveTemp(F)); };
	auto Mk = [this]() -> Maskin& { return *Skjerm->HentMaskin(); };
	auto Trykk = [this, Gjor](FKey T) { Gjor([this, T] { TestTast(T, true); TestTast(T, false); }); };
	auto Klikk = [this, Gjor](int32 X, int32 Y)
	{
		Gjor([this, X, Y] { bTestmus = ProjectWorldLocationToScreen(Skjerm->PunktIRommet(FIntPoint(X, Y)), Testmus); });
		Gjor([this] { TestTast(EKeys::LeftMouseButton, true); }, 0.12f);
		Gjor([this] { TestTast(EKeys::LeftMouseButton, false); }, 0.5f); // lenge nok til at to klikk ikke blir dobbeltklikk
	};
	auto Foto = [this, Gjor](const TCHAR* Navn)
	{
		const FString Fil = Bildemappe / FString(Navn) + TEXT(".png");
		if (!Bildemappe.IsEmpty()) Gjor([Fil] { FScreenshotRequest::RequestScreenshot(Fil, false, false); }, 0.8f);
	};
	auto Slutt = [this, Gjor] { Gjor([this] { UE_LOG(LogTemp, Display, TEXT("SELVTEST FERDIG: %d feil"), Testfeil); }); };

	if (bHele)
	{
		VentPaa([this] { return Alder > 5.0f; });
		Gjor([this] {
			// Musen skal treffe punktet den peker på, over hele glasset.
			int32 Verst = 0, Bom = 0;
			for (int32 Y = 4; Y < SkjermH; Y += 38)
			{
				for (int32 X = 4; X < SkjermB; X += 50)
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
			Sjekk(*FString::Printf(TEXT("musen treffer, storste avvik %d punkter, %d bom"), Verst, Bom), Verst <= 1 && Bom == 0);
		});
		VentPaa([Mk] { return Mk().M.Aapent(); });

		// Megleren
		Trykk(EKeys::Five); Trykk(EKeys::Zero);
		Klikk(1344, 384);
		Gjor([this, Mk] { Sjekk(TEXT("Buy kjoper 50"), Mk().M.Pos[0].Antall == 50 && Mk().M.Kontanter < Mk().M.StartBelop); Testtall = Mk().M.Kontanter; });
		Trykk(EKeys::Three); Trykk(EKeys::Zero);
		Klikk(1477, 384);
		Gjor([this, Mk] { Sjekk(TEXT("Sell selger 30 og gir penger"), Mk().M.Pos[0].Antall == 20 && Mk().M.Kontanter > Testtall); Testtall = Mk().M.Instr[0].Kurs; });
		// Bildet tas rett etter en kursendring, siden det er da tall kan bli smurt ut.
		VentPaa([this, Mk] { return FMath::Abs(Mk().M.Instr[0].Kurs - Testtall) > 0.006; });
		Foto(TEXT("kursendring"));

		// Mail, og feilen når et tredje program ikke får plass
		Klikk(64, 275);
		Gjor([this, Mk] { Sjekk(TEXT("Mail aapnes og nyeste e-post blir lest"), Mk().ErAapen(EProgram::Epost) && !Mk().M.Post.empty() && Mk().M.Post.back().Lest); });
		Foto(TEXT("mail"));
		Klikk(64, 171);
		Gjor([this, Mk] { Sjekk(TEXT("tredje program stoppes av minnet"), !Mk().ErAapen(EProgram::Nyheter)); });
		Trykk(EKeys::Enter);
		Klikk(1273, 111);
		Gjor([this, Mk] { Sjekk(TEXT("Mail lukkes"), !Mk().ErAapen(EProgram::Epost)); });

		// Avisen
		Klikk(64, 171);
		Gjor([this, Mk] { Sjekk(TEXT("The Market Post aapnes og nyeste sak blir lest"), Mk().ErAapen(EProgram::Nyheter) && !Mk().M.Nyheter.empty() && Mk().M.Nyheter.back().Lest); });
		Gjor([this, Mk] { std::vector<Nyhet>& N = Mk().M.Nyheter; if (N.size() > 1) N[N.size() - 2].Lest = false; });
		Klikk(390, 206);
		Gjor([this, Mk] { const std::vector<Nyhet>& N = Mk().M.Nyheter; Sjekk(TEXT("klikk i listen aapner nest nyeste sak"), N.size() > 1 && N[N.size() - 2].Lest); });
		Foto(TEXT("avisen"));
		Klikk(1263, 81);

		// Butikken, først uten nok penger
		Klikk(64, 379);
		Gjor([this, Mk] { Sjekk(TEXT("Store aapnes"), Mk().ErAapen(EProgram::Butikk)); Testtall = Mk().M.Kontanter; Mk().M.Kontanter = 1000; });
		Klikk(420, 685);
		Gjor([this, Mk] { Sjekk(TEXT("Store selger ikke uten nok penger"), !Mk().M.Har(EOppgradering::Fiber) && Mk().M.Kontanter == 1000); Mk().M.Kontanter = Testtall; });
		Foto(TEXT("store"));
		Klikk(420, 685);
		Gjor([this, Mk] { Sjekk(TEXT("Store selger fiber for 4500"), Mk().M.Har(EOppgradering::Fiber) && FMath::IsNearlyEqual(Mk().M.Kontanter, Testtall - 4500, 0.01)); });
		Trykk(EKeys::Enter);
		Klikk(1273, 96);

		// Lagring. Klokken stoppes, slik at filen kan sammenlignes med spillet.
		Gjor([] { IFileManager::Get().Delete(*ASkjerm::Lagringsfil()); });
		Trykk(EKeys::SpaceBar);
		Trykk(EKeys::Escape);
		Foto(TEXT("startmeny"));
		Klikk(110, 719);
		Gjor([this] { Sjekk(TEXT("Save game skriver hele spillet til fil"), LagretErLik()); IFileManager::Get().Delete(*ASkjerm::Lagringsfil()); });
		Slutt();
		Trykk(EKeys::Escape);
		Klikk(110, 805); // Save and shut down avslutter spillet
		Teststeg.Add([] { return false; });
	}
	else if (bLast || bOppstart)
	{
		if (bLast)
		{
			Gjor([this, Mk] {
				Sjekk(TEXT("lagringen lastes uendret etter omstart"), LagretErLik());
				Sjekk(TEXT("aksjer og fiber er med"), Mk().M.Pos[0].Antall == 20 && Mk().M.Har(EOppgradering::Fiber) && !Mk().M.Har(EOppgradering::Minne));
				Testtall = static_cast<double>(Mk().M.Naa);
			}, 0);
		}
		Gjor([this, Mk] { Sjekk(TEXT("oppstartsskjermen vises"), Mk().StarterOpp()); }, 0);
		VentPaa([this] { return Alder > 1.6f; });
		Foto(bLast ? TEXT("oppstart-tidlig-lagret") : TEXT("oppstart-tidlig"));
		VentPaa([this] { return Alder > 3.0f; });
		Foto(bLast ? TEXT("oppstart-logo-lagret") : TEXT("oppstart-logo"));
		VentPaa([Mk] { return !Mk().StarterOpp(); });
		Gjor([this, Mk] { Sjekk(TEXT("skrivebordet kommer med Broker aapen"), Mk().ErAapen(EProgram::Megler)); }, 2.5f);
		if (bLast) Gjor([this, Mk] { Sjekk(TEXT("klokken gaar videre etter lasting"), static_cast<double>(Mk().M.Naa) > Testtall); });
		Slutt();
		Gjor([this] { ConsoleCommand(TEXT("quit")); });
	}
	else if (!Bildefil.IsEmpty())
	{
		VentPaa([this] { return Alder > Bildetid; });
		Gjor([this] { FScreenshotRequest::RequestScreenshot(Bildefil, false, false); }, 1.5f);
		Gjor([this] { ConsoleCommand(TEXT("quit")); });
	}
}

void ASpiller::KjorTest(float DeltaTime)
{
	if (Stegnr >= Teststeg.Num() || !Skjerm || !Skjerm->HentMaskin()) return;
	Testpause -= DeltaTime;
	if (Testpause > 0) return;
	Stegtid += DeltaTime;
	if (Teststeg[Stegnr]()) { ++Stegnr; Stegtid = 0; }
	else if (Stegtid > 25.0f)
	{
		Sjekk(*FString::Printf(TEXT("steg %d ble aldri ferdig"), Stegnr), false);
		Stegnr = Teststeg.Num();
		ConsoleCommand(TEXT("quit"));
	}
}
