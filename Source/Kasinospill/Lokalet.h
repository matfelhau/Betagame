#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "Kjerne/Kasino.h"

#include "Lokalet.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USkyLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** Et materiale beskrevet med tall, slik at like flater kan dele det. */
struct FFlate
{
	uint32 Rgb = 0x808080;
	float Ruhet = 0.5f, Metall = 0.0f, Lys = 0.0f;
	bool operator==(const FFlate& A) const { return Rgb == A.Rgb && Ruhet == A.Ruhet && Metall == A.Metall && Lys == A.Lys; }
	friend uint32 GetTypeHash(const FFlate& F) { return HashCombine(::GetTypeHash(F.Rgb), HashCombine(::GetTypeHash(F.Ruhet), HashCombine(::GetTypeHash(F.Metall), ::GetTypeHash(F.Lys)))); }
};

USTRUCT()
struct FTingbilde
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Rot;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Hjul; // tre hjul på automaten, ett på rulettbordet

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Lampe;

	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Lys;

	int32 Type = 0;
	float Snurr = 0.0f, Feiring = 0.0f;
	bool bSett = false;
};

USTRUCT()
struct FGjestebilde
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Rot;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Kropp;

	FVector Forrige = FVector::ZeroVector;
	float Vinkel = 0.0f, Gange = 0.0f, Hopp = 0.0f;
	bool bSett = false;
};

/** Viser kasinoet: rommet, spillene og gjestene. Alt bygges av former som lages når spillet starter. */
UCLASS()
class ALokalet : public AActor
{
	GENERATED_BODY()

public:
	ALokalet();
	void Start();
	void Vis(const kasino::Spill& Spill, float Spilltid, float Ekte);
	void Hendelse(const kasino::Hendelse& H);

	/** Markerer rutene der noe kan stå. Bredde 0 skjuler merket. */
	void VisMerke(kasino::Rute Sted, int32 Bredde, bool bOk, bool bPlasser);
	void VisForslag(const kasino::Ting* Ting);
	void VisBarring(bool bVis, FVector Sted);

	static FVector Punkt(double X, double Y, double Z = 0.0) { return FVector(-Y * Rutemaal, X * Rutemaal, Z); }
	static constexpr double Rutemaal = 120.0;

private:
	UStaticMesh* Form(const TCHAR* Navn, TFunctionRef<UStaticMesh*()> Lag);
	UStaticMesh* Boks(float X, float Y, float Z, float Radius);
	UStaticMesh* Sylinder(float Radius, float Hoyde, float Kant = 1.0f);
	UStaticMesh* Kule(float Radius);
	UMaterialInterface* Flate(const FFlate& F);
	USceneComponent* Samling(USceneComponent* Forelder, const FVector& Sted, float Vinkel = 0.0f);
	UStaticMeshComponent* Del(USceneComponent* Forelder, UStaticMesh* M, const FFlate& F, const FVector& Sted, const FRotator& Vei = FRotator::ZeroRotator, const FVector& Skala = FVector::OneVector);
	UPointLightComponent* Lampe(USceneComponent* Forelder, const FVector& Sted, uint32 Rgb, float Styrke, float Rekkevidde);
	void Ror(USceneComponent* Forelder, const TArray<FVector>& Linje, float Radius, const FFlate& F);
	void Fjern(USceneComponent* Rot);

	void ByggRom(int32 Niva);
	void ByggNeon(USceneComponent* Forelder, const FVector& Sted);
	void ByggTing(FTingbilde& B, kasino::ETing Type, int32 Id, USceneComponent* Forelder);
	USceneComponent* Figur(USceneComponent* Forelder, const FVector& Sted, float Vinkel, int32 Fro, bool bAnsatt);

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UStaticMesh>> Former;

	TMap<FFlate, TWeakObjectPtr<UMaterialInstanceDynamic>> Flater;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Flateeier;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Grunn;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> Teppe;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> Rom;

	UPROPERTY(Transient)
	TObjectPtr<USkyLightComponent> Himmel;

	UPROPERTY(Transient)
	TMap<int32, FTingbilde> Tingbilder;

	UPROPERTY(Transient)
	TMap<int32, FGjestebilde> Gjestebilder;

	UPROPERTY(Transient)
	FTingbilde Forslag;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Merker;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Barring;

	int32 VistNiva = -1, ForslagId = 0, ForslagType = -1;
	float Alder = 0.0f;
};
