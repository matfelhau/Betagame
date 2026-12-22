#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Spiller.generated.h"

class ACameraActor;
class ASkjerm;

/** Sitter i stolen foran skjermen. Sender mus og taster til maskinen, og kan lene seg bakover med Tab. */
UCLASS()
class ASpiller : public APlayerController
{
	GENERATED_BODY()

public:
	ASpiller();
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

private:
	void OppdaterKamera(float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<ASkjerm> Skjerm;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Kamera;

	bool bLent = false;
	/** 0 er tett på skjermen, 1 er lent bakover. */
	float Lening = 1.0f;
	float Alder = 0.0f;
	FVector2D Hode = FVector2D::ZeroVector;
};

UCLASS()
class ABetagameModus : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABetagameModus();
};
