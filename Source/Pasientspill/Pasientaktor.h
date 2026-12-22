#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pasientaktor.generated.h"

class USkeletalMeshComponent;

/** Pasienten i senga. Positur ligger i modellen, og ansiktet styres med morph targets fra Microsoft Rocketbox. */
UCLASS()
class APasientaktor : public AActor
{
	GENERATED_BODY()

public:
	APasientaktor();
	virtual void Tick(float DeltaSeconds) override;

	/** Viser /Game/Pasienter/<Id>/SK_<Id>. Mangler den, blir senga tom og feilen logges. */
	void VisPasient(const FString& Id, float PustPerMinutt);

	/** rolig, urolig, smerte, sliten, forvirret eller glad */
	void SettUttrykk(const FString& Navn);

	/** Bokstaven som uttales nå, eller 0 når munnen er i ro. */
	void SettLyd(TCHAR Bokstav);

	bool HarModell() const;
	/** Hvor sterkt et morph target er akkurat nå. Brukes av selvtesten. */
	float Styrke(const FString& Morph) const { return Vekter.FindRef(Morph); }

private:
	void SettMorph(const TCHAR* Navn, float Verdi);

	UPROPERTY(VisibleAnywhere, Category = "Pasient")
	TObjectPtr<USkeletalMeshComponent> Kropp;

	/** Fra navnet i koden til navnet i modellen, som kan ha fått noe foran seg i importen. */
	TMap<FString, FName> Morpher;
	TMap<FString, float> Vekter;
	TMap<FString, float> Maal;
	int32 Visem = 0;
	float Alder = 0.0f, NesteBlunk = 2.0f, Pustetakt = 0.27f, Pustefase = 0.0f;
};
