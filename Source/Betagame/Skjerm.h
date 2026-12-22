#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Skjerm.generated.h"

class UProceduralMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UTexture2D;
class URectLightComponent;

namespace kjerne { class Maskin; }

/** Glasset på skjermen i rommet. Viser datamaskinen i spillet og oversetter mus til punkter på den. */
UCLASS()
class ASkjerm : public AActor
{
	GENERATED_BODY()

public:
	ASkjerm();
	virtual ~ASkjerm() override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Finner punktet på skjermen en stråle treffer. Gir false hvis den bommer på glasset. */
	bool FinnPunkt(const FVector& Start, const FVector& Retning, FIntPoint& Ut) const;

	/** Det motsatte: hvor i rommet et punkt på skjermen ligger. */
	FVector PunktIRommet(const FIntPoint& Punkt) const;

	kjerne::Maskin* HentMaskin() const { return Maskin.Get(); }
	void Lagre() const;

	/** Testene har sin egen fil, slik at de aldri skriver over spillerens. */
	static FString Lagringsfil();

	/** Høyere tall gir en lysere skjerm. */
	UPROPERTY(EditAnywhere, Category = "Skjerm")
	float Lysstyrke = 1.0f;

private:
	void ByggGlass();
	void SpillLyd(int32 Lyd);

	UPROPERTY(VisibleAnywhere, Category = "Skjerm")
	TObjectPtr<UProceduralMeshComponent> Glass;

	/** Lyset skjermen kaster ut i rommet. */
	UPROPERTY(VisibleAnywhere, Category = "Skjerm")
	TObjectPtr<URectLightComponent> Skjermlys;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Grunnmateriale;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Materiale;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Bilde;

	TSharedPtr<kjerne::Maskin> Maskin;
};
