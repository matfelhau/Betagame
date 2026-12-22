#include "Spiller.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/SpectatorPawn.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Widgets/SWidget.h"

#include "Grensesnitt.h"
#include "Pasientaktor.h"
#include "Spill.h"

namespace
{
constexpr float Kjoretid = 1.8f; // sekunder fra ett kamerapunkt til det neste
}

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

	// Testene har sin egen fil, slik at de aldri skriver over spillerens
	FString Bilde;
	const bool bTest = FParse::Param(FCommandLine::Get(), TEXT("Selvtest")) || FParse::Value(FCommandLine::Get(), TEXT("Bilde="), Bilde);
	const FString Lagringsfil = FPaths::ProjectSavedDir() / (bTest ? TEXT("Selvtest.txt") : TEXT("Fremgang.txt"));
	if (bTest) IFileManager::Get().Delete(*Lagringsfil);
	Spill = MakeShared<FSpill>();
	Spill->Last(Lagringsfil);

	Kamera = GetWorld()->SpawnActor<ACameraActor>();
	Kamera->GetCameraComponent()->SetConstraintAspectRatio(false);
	SetViewTarget(Kamera);

	FTransform Plass = FTransform::Identity;
	if (const AActor* Seng = FinnMedTagg(TEXT("pasient"))) Plass = Seng->GetActorTransform();
	Pasient = GetWorld()->SpawnActor<APasientaktor>(APasientaktor::StaticClass(), Plass);

	if (UGameViewportClient* Visning = GetWorld()->GetGameViewport())
	{
		SAssignNew(Grensesnitt, SGrensesnitt).Spill(Spill);
		Visning->AddViewportWidgetContent(Grensesnitt.ToSharedRef(), 10);
	}
	FInputModeGameAndUI Modus;
	Modus.SetHideCursorDuringCapture(false);
	Modus.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Modus);

	OppdaterKamera(0.0f);
	LagTest();
}

void ASpiller::EndPlay(const EEndPlayReason::Type Grunn)
{
	if (Grensesnitt)
	{
		if (UGameViewportClient* Visning = GetWorld()->GetGameViewport()) Visning->RemoveViewportWidgetContent(Grensesnitt.ToSharedRef());
		Grensesnitt.Reset();
	}
	Super::EndPlay(Grunn);
}

AActor* ASpiller::FinnMedTagg(FName Tagg) const
{
	for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag(Tagg)) return *It;
	UE_LOG(LogTemp, Error, TEXT("Kartet mangler en aktør med taggen %s"), *Tagg.ToString());
	return nullptr;
}

void ASpiller::OppdaterKamera(float DeltaTime)
{
	const kjerne::Pasient* P = Spill->Pasient();
	const bool bHode = Spill->Skjerm == ESkjerm::Se && P && Spill->ValgtSted >= 0 && Spill->ValgtSted < static_cast<int32>(P->Ser.size())
		&& P->Ser[static_cast<size_t>(Spill->ValgtSted)].Sted == "ansikt";
	const bool bRom = Spill->Skjerm == ESkjerm::Valg || Spill->Skjerm == ESkjerm::Rom || Spill->Skjerm == ESkjerm::Tilbake;
	const FName Ny = bHode ? TEXT("kam_hode") : bRom ? TEXT("kam_rom") : TEXT("kam_samtale");

	UCameraComponent* Linse = Kamera->GetCameraComponent();
	if (Ny != Kameratagg)
	{
		const bool bForste = Kameratagg.IsNone();
		Kameratagg = Ny;
		Kamerastart = Kamera->GetActorTransform();
		Startvinkel = Linse->FieldOfView;
		Kameratid = bForste ? Kjoretid : 0.0f;
		if (AActor* Funnet = FinnMedTagg(Ny)) Kameramaal = Funnet;
	}
	if (!Kameramaal) return;

	Kameratid += DeltaTime;
	const float A = FMath::SmoothStep(0.0f, 1.0f, Kameratid / Kjoretid);
	const UCameraComponent* Maallinse = Kameramaal->FindComponentByClass<UCameraComponent>();
	const FTransform Maal = Maallinse ? Maallinse->GetComponentTransform() : Kameramaal->GetActorTransform();
	// Et lite, langsomt sig, som når man står og ser på noen
	const FVector Sig(0.0, FMath::Sin(Alder * 0.37) * 0.35, FMath::Sin(Alder * 0.53) * 0.25);
	const FVector Sted = FMath::Lerp(Kamerastart.GetLocation(), Maal.GetLocation() + Maal.TransformVectorNoScale(Sig), static_cast<double>(A));
	Kamera->SetActorLocationAndRotation(Sted, FQuat::Slerp(Kamerastart.GetRotation(), Maal.GetRotation(), static_cast<double>(A)));
	Linse->SetFieldOfView(FMath::Lerp(Startvinkel, Maallinse ? Maallinse->FieldOfView : 60.0f, A));
}

void ASpiller::OppdaterPasient()
{
	if (!Pasient) return;
	// På valgskjermen ligger den første pasienten bak det uskarpe laget, så rommet ikke er tomt
	const int32 Skal = Spill->Pasientnr != INDEX_NONE ? Spill->Pasientnr : VistPasient != INDEX_NONE ? VistPasient : 0;
	if (static_cast<size_t>(Skal) >= Spill->Pasienter.size()) return;
	if (Skal != VistPasient)
	{
		VistPasient = Skal;
		const kjerne::Pasient& P = Spill->Pasienter[static_cast<size_t>(Skal)];
		const kjerne::Maaling* Pust = kjerne::FinnId(P.Maalinger, "rf");
		Pasient->VisPasient(Str(P.Modell), Pust ? static_cast<float>(Pust->Maalt.Tall) : 16.0f);
	}
	Pasient->SettUttrykk(Spill->Okt ? Str(Spill->Okt->SisteReplikk().Uttrykk) : FString(TEXT("rolig")));
	Pasient->SettLyd(Spill->Uttales());
}

void ASpiller::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	Alder += DeltaTime;
	Spill->Tikk(DeltaTime);
	OppdaterKamera(DeltaTime);
	OppdaterPasient();
	KjorTest(DeltaTime);
	if (Spill->bAvslutt)
	{
		Spill->bAvslutt = false;
		ConsoleCommand(TEXT("quit"));
	}
}

bool ASpiller::InputKey(const FInputKeyEventArgs& Params)
{
	const bool bNed = Params.Event == IE_Pressed || (Params.Event == IE_Repeat && (Params.Key == EKeys::PageDown || Params.Key == EKeys::PageUp || Params.Key == EKeys::Up || Params.Key == EKeys::Down));
	if (bNed && Grensesnitt && Grensesnitt->Trykk(Params.Key)) return true;
	return Super::InputKey(Params);
}

APasientspillModus::APasientspillModus()
{
	PlayerControllerClass = ASpiller::StaticClass();
	DefaultPawnClass = ASpectatorPawn::StaticClass();
}
