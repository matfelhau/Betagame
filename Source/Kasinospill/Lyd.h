#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "Lyd.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

enum class ELyd : uint8 { Klikk, Kjop, Mynt, Gevinst, Storgevinst, Feil, Dor, Antall };

/** Lager lydene selv og spiller dem på noen få faste stemmer. */
UCLASS()
class ULyd : public UActorComponent
{
	GENERATED_BODY()

public:
	void Start();
	void Spill(ELyd Lyd, float Styrke = 1.0f);
	bool bStille = false;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundWaveProcedural>> Bolger;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAudioComponent>> Stemmer;

	TArray<TArray<int16>> Klipp;
	TArray<double> Ferdig;
	double Sist[static_cast<int32>(ELyd::Antall)] = {};
};
