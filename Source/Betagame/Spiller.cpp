#include "Spiller.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "GameFramework/SpectatorPawn.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "Kjerne/Maskin.h"
#include "Skjerm.h"

ASpiller::ASpiller()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	bAutoManageActiveCameraTarget = false;
	PrimaryActorTick.bCanEverTick = true;
}

void ASpiller::BeginPlay()
{
	Super::BeginPlay();
	for (TActorIterator<ASkjerm> It(GetWorld()); It; ++It) { Skjerm = *It; break; }
	if (!Skjerm) Skjerm = GetWorld()->SpawnActor<ASkjerm>();

	Kamera = GetWorld()->SpawnActor<ACameraActor>();
	Kamera->GetCameraComponent()->SetConstraintAspectRatio(false);
	SetViewTarget(Kamera);

	FInputModeGameAndUI Modus;
	Modus.SetHideCursorDuringCapture(false);
	Modus.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Modus);

	bLent = FParse::Param(FCommandLine::Get(), TEXT("Lent"));
	OppdaterKamera(0);
	bSelvtest = FParse::Param(FCommandLine::Get(), TEXT("Selvtest"));
	FParse::Value(FCommandLine::Get(), TEXT("Bilde="), Bildefil);
	FParse::Value(FCommandLine::Get(), TEXT("Etter="), Bildetid);
}

void ASpiller::OppdaterKamera(float Dt)
{
	if (!Kamera) return;
	// Spillet starter lent bakover og glir inn mot skjermen mens maskinen slår seg på.
	Alder += Dt;
	const float Maal = bLent || Alder < 0.8f ? 1.0f : 0.0f;
	Lening = FMath::FInterpTo(Lening, Maal, Dt, 2.6f);
	const float A = FMath::SmoothStep(0.0f, 1.0f, Lening);

	// Hodet følger musen litt, men bare når man er lent bakover, slik at teksten står stille.
	float Mx = 0, My = 0;
	int32 B = 1, H = 1;
	GetViewportSize(B, H);
	if (GetMousePosition(Mx, My) && B > 0 && H > 0)
	{
		Hode = FMath::Vector2DInterpTo(Hode, FVector2D(Mx / B - 0.5, My / H - 0.5), Dt, 3.0f);
	}
	const FVector Naer(0, 70, 1.2), Fjern(-10 + Hode.X * 8, 112, 22 - Hode.Y * 6);
	const FVector Pos = FMath::Lerp(Naer, Fjern, static_cast<double>(A));
	const FVector Mot = FMath::Lerp(FVector(0, 0, -0.6), FVector(-2, 0, 3.5), static_cast<double>(A));
	Kamera->SetActorLocationAndRotation(Pos, (Mot - Pos).Rotation());
	Kamera->GetCameraComponent()->SetFieldOfView(FMath::Lerp(44.0f, 58.0f, A));
}

void ASpiller::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	OppdaterKamera(DeltaTime);
	if (bSelvtest || !Bildefil.IsEmpty()) KjorTest(DeltaTime);

	FVector Start, Retning;
	FIntPoint P;
	bool bPaaSkjerm = false;
	if (Skjerm && Skjerm->HentMaskin()
		&& (bTestmus ? DeprojectScreenPositionToWorld(Testmus.X, Testmus.Y, Start, Retning) : DeprojectMousePositionToWorld(Start, Retning)))
	{
		bPaaSkjerm = Skjerm->FinnPunkt(Start, Retning, P);
		Skjerm->HentMaskin()->MusFlytt(P.X, P.Y);
	}
	// Maskinen har sin egen musepeker, så den vanlige vises bare utenfor glasset.
	CurrentMouseCursor = bPaaSkjerm ? EMouseCursor::None : EMouseCursor::Default;
}

bool ASpiller::InputKey(const FInputKeyEventArgs& Params)
{
	kjerne::Maskin* M = Skjerm ? Skjerm->HentMaskin() : nullptr;
	const bool bNed = Params.Event == IE_Pressed || Params.Event == IE_DoubleClick;
	const bool bOpp = Params.Event == IE_Released;
	if (M && (bNed || bOpp))
	{
		if (Params.Key == EKeys::LeftMouseButton) { M->MusVenstre(bNed); return true; }
		if (Params.Key == EKeys::RightMouseButton) { M->MusHoyre(bNed); return true; }
	}
	if (M && (bNed || Params.Event == IE_Repeat))
	{
		if (Params.Key == EKeys::MouseScrollUp) { M->MusHjul(1); return true; }
		if (Params.Key == EKeys::MouseScrollDown) { M->MusHjul(-1); return true; }
		if (Params.Key == EKeys::BackSpace) { M->Tast(kjerne::ETast::Slett); return true; }
		static const FKey Rad[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
		static const FKey Num[] = {EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine};
		for (int32 I = 0; I < 10; ++I)
		{
			if (Params.Key == Rad[I] || Params.Key == Num[I]) { M->Siffer(I); return true; }
		}
	}
	if (M && bNed)
	{
		if (Params.Key == EKeys::SpaceBar) { M->Tast(kjerne::ETast::Mellomrom); return true; }
		if (Params.Key == EKeys::Enter) { M->Tast(kjerne::ETast::Enter); return true; }
		if (Params.Key == EKeys::Escape) { M->Tast(kjerne::ETast::Escape); return true; }
		if (Params.Key == EKeys::Tab) { bLent = !bLent; return true; }
	}
	return Super::InputKey(Params);
}

ABetagameModus::ABetagameModus()
{
	PlayerControllerClass = ASpiller::StaticClass();
	DefaultPawnClass = ASpectatorPawn::StaticClass();
}
