#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"

#include "Kjerne/Kasino.h"

#include "Spiller.generated.h"

class ACameraActor;
class ALokalet;
class SGrensesnitt;
class ULyd;

enum class EVindu : uint8 { Ingen, Velkommen, Meny, Seier };

/** Et beløp som svever opp fra gulvet. */
struct FSvevetekst
{
	FVector Sted;
	FString Ord;
	FLinearColor Farge;
	float Storrelse, Alder;
};

/** Mus, taster, kamera og alt spilleren har valgt akkurat nå. Reglene ligger i kasino::Spill. */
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

	kasino::Spill Spill{1};
	EVindu Vindu = EVindu::Velkommen;
	int32 Bygger = -1; // hvilken ting som skal plasseres, -1 er ingen
	int32 Flytter = 0; // tingen som flyttes
	int32 Valgt = 0;
	int32 Fart = 1;
	bool bPause = false;
	TArray<FSvevetekst> Svevende;
	FString Beskjed;
	float Beskjedtid = 0.0f;
	double VistKasse = 0.0; // teller mykt opp og ned

	void VelgBygg(int32 Type);
	void StartFlytting();
	void Avbryt();
	void Selg();
	void Reklame();
	void Utvid();
	void Aapne();
	void Neste();
	void ProvIgjen();
	void NyttSpill();
	void Lukk();
	void Avslutt();
	void SettFordel(int32 Type, int32 Prosent);
	void ByttLyd();
	bool LydAv() const;

private:
	bool RuteUnderMus(kasino::Rute& Ut) const;
	void KlikkGulv();
	void OppdaterKamera(float DeltaTime, bool bStraks);
	void TaImotHendelser();
	void Si(const FString& Ord);
	void Lagre() const;

	// Automatisk prøve, se Selvtest.cpp
	void LagTest();
	void KjorTest(float DeltaTime);
	void Sjekk(const FString& Navn, bool bOk);
	void Bilde(const FString& Navn);
	TArray<TFunction<bool()>> Teststeg; // hvert steg gir true når det er ferdig
	int32 Stegnr = 0, Testfeil = 0;
	float Testpause = 0.0f, Stegtid = 0.0f;
	FString Bildemappe;
	bool bTest = false;
	kasino::Rute Testrute{-1, -1};

	FString Lagringsfil;
	float Zoom = 1.0f, Vistzoom = 1.0f, Alder = 0.0f;
	FVector KameraSted = FVector::ZeroVector;
	TSharedPtr<SGrensesnitt> Grensesnitt;

	UPROPERTY(Transient)
	TObjectPtr<ALokalet> Lokalet;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Kamera;

	UPROPERTY(Transient)
	TObjectPtr<ULyd> Lyd;
};

UCLASS()
class AKasinoModus : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKasinoModus();
};
