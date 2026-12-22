#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Spiller.generated.h"

class ACameraActor;
class APasientaktor;
class FSpill;
class SGrensesnitt;

/** Eier spillet, viser grensesnittet, og lar kameraet og pasienten følge med på det som skjer. */
UCLASS()
class ASpiller : public APlayerController
{
	GENERATED_BODY()

public:
	ASpiller();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Grunn) override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

private:
	AActor* FinnMedTagg(FName Tagg) const;
	void OppdaterKamera(float DeltaTime);
	void OppdaterPasient();

	// Automatisk prøve, se Selvtest.cpp
	void KjorTest(float DeltaTime);
	void LagTest();
	void LagGjennomspilling();
	bool VisSkjerm(const FString& Navn, int32 Pasientnr);
	void TestTast(const FKey& Tast);
	bool TestKlikk(const FString& Navn);
	void Sjekk(const FString& Navn, bool bOk);
	TArray<TFunction<bool()>> Teststeg; // hvert steg gir true når det er ferdig
	int32 Stegnr = 0, Testfeil = 0;
	float Testpause = 0.0f, Stegtid = 0.0f, Alder = 0.0f;
	FString Bildemappe;

	TSharedPtr<FSpill> Spill;
	TSharedPtr<SGrensesnitt> Grensesnitt;

	UPROPERTY(Transient)
	TObjectPtr<APasientaktor> Pasient;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Kamera;

	/** Kameraet i kartet vi er på vei til, og hvor vi kom fra. */
	UPROPERTY(Transient)
	TObjectPtr<AActor> Kameramaal;

	FName Kameratagg;
	FTransform Kamerastart;
	float Startvinkel = 60.0f, Kameratid = 0.0f;
	int32 VistPasient = INDEX_NONE;
};

UCLASS()
class APasientspillModus : public AGameModeBase
{
	GENERATED_BODY()

public:
	APasientspillModus();
};
