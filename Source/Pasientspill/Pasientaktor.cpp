#include "Pasientaktor.h"

#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace
{
constexpr float Blunketid = 0.18f;

/** Munnstillingene i Rocketbox, i rekkefølgen fra 01 til 14. Bare starten av navnet er med, siden slutten varierer. */
const TCHAR* const Visemer[] = {
	TEXT("AA_VI_01"), TEXT("AA_VI_02"), TEXT("AA_VI_03"), TEXT("AA_VI_04"), TEXT("AA_VI_05"), TEXT("AA_VI_06"), TEXT("AA_VI_07"),
	TEXT("AA_VI_08"), TEXT("AA_VI_09"), TEXT("AA_VI_10"), TEXT("AA_VI_11"), TEXT("AA_VI_12"), TEXT("AA_VI_13"), TEXT("AA_VI_14")};

const TCHAR* const Ansiktsmorpher[] = {
	TEXT("AK_09_EyeBlinkLeft"), TEXT("AK_10_EyeBlinkRight"), TEXT("AK_25_JawOpen"), TEXT("AK_03_BrowInnerUp"), TEXT("AK_01_BrowDownLeft"),
	TEXT("AK_02_BrowDownRight"), TEXT("AK_30_MouthFrownLeft"), TEXT("AK_31_MouthFrownRight"), TEXT("AK_44_MouthSmileLeft"),
	TEXT("AK_45_MouthSmileRight"), TEXT("AU_41_LidDroop"), TEXT("AU_25_LipsPart")};

struct FUttrykksdel { const TCHAR* Uttrykk; const TCHAR* Morph; float Styrke; };
const FUttrykksdel Uttrykksdeler[] = {
	{TEXT("rolig"), TEXT("AK_44_MouthSmileLeft"), 0.10f}, {TEXT("rolig"), TEXT("AK_45_MouthSmileRight"), 0.10f},
	{TEXT("urolig"), TEXT("AK_03_BrowInnerUp"), 0.60f}, {TEXT("urolig"), TEXT("AU_25_LipsPart"), 0.20f},
	{TEXT("urolig"), TEXT("AK_30_MouthFrownLeft"), 0.15f}, {TEXT("urolig"), TEXT("AK_31_MouthFrownRight"), 0.15f},
	{TEXT("smerte"), TEXT("AK_01_BrowDownLeft"), 0.70f}, {TEXT("smerte"), TEXT("AK_02_BrowDownRight"), 0.70f}, {TEXT("smerte"), TEXT("AK_03_BrowInnerUp"), 0.30f},
	{TEXT("smerte"), TEXT("AK_30_MouthFrownLeft"), 0.45f}, {TEXT("smerte"), TEXT("AK_31_MouthFrownRight"), 0.45f}, {TEXT("smerte"), TEXT("AU_41_LidDroop"), 0.30f},
	{TEXT("sliten"), TEXT("AU_41_LidDroop"), 0.55f}, {TEXT("sliten"), TEXT("AK_03_BrowInnerUp"), 0.15f},
	{TEXT("sliten"), TEXT("AK_30_MouthFrownLeft"), 0.20f}, {TEXT("sliten"), TEXT("AK_31_MouthFrownRight"), 0.20f},
	{TEXT("forvirret"), TEXT("AK_03_BrowInnerUp"), 0.70f}, {TEXT("forvirret"), TEXT("AK_01_BrowDownLeft"), 0.25f}, {TEXT("forvirret"), TEXT("AU_25_LipsPart"), 0.25f},
	{TEXT("glad"), TEXT("AK_44_MouthSmileLeft"), 0.60f}, {TEXT("glad"), TEXT("AK_45_MouthSmileRight"), 0.60f}, {TEXT("glad"), TEXT("AK_03_BrowInnerUp"), 0.10f}};

/** Nummeret på munnstillingen for en bokstav, eller 0 for lukket munn. */
int32 VisemFor(TCHAR B)
{
	switch (B)
	{
	case TEXT('b'): case TEXT('m'): case TEXT('p'): return 1;
	case TEXT('f'): case TEXT('v'): return 2;
	case TEXT('d'): case TEXT('t'): case TEXT('l'): return 4;
	case TEXT('g'): case TEXT('h'): case TEXT('k'): return 5;
	case TEXT('j'): return 6;
	case TEXT('c'): case TEXT('s'): case TEXT('z'): return 7;
	case TEXT('n'): return 8;
	case TEXT('r'): return 9;
	case TEXT('a'): case TEXT('æ'): return 10;
	case TEXT('e'): return 11;
	case TEXT('i'): case TEXT('y'): return 12;
	case TEXT('o'): case TEXT('å'): case TEXT('ø'): return 13;
	case TEXT('u'): case TEXT('w'): return 14;
	default: return 0;
	}
}
}

APasientaktor::APasientaktor()
{
	PrimaryActorTick.bCanEverTick = true;
	Kropp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Kropp"));
	Kropp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Kropp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	RootComponent = Kropp;
}

bool APasientaktor::HarModell() const { return Kropp->GetSkeletalMeshAsset() != nullptr; }

void APasientaktor::VisPasient(const FString& Id, float PustPerMinutt)
{
	const FString Sti = FString::Printf(TEXT("/Game/Pasienter/%s/SK_%s.SK_%s"), *Id, *Id, *Id);
	USkeletalMesh* Modell = LoadObject<USkeletalMesh>(nullptr, *Sti);
	if (!Modell) UE_LOG(LogTemp, Error, TEXT("Fant ikke pasienten %s"), *Sti);
	Kropp->SetSkeletalMeshAsset(Modell);
	Morpher.Reset();
	Vekter.Reset();
	SettUttrykk(TEXT("rolig"));
	Visem = 0;
	Pustetakt = FMath::Clamp(PustPerMinutt, 6.0f, 40.0f) / 60.0f;
	if (!Modell) return;

	TArray<FString> Trengs = {TEXT("Pust")};
	for (const TCHAR* M : Ansiktsmorpher) Trengs.Add(M);
	for (const TCHAR* M : Visemer) Trengs.Add(M);
	for (const auto& Morph : Modell->GetMorphTargets())
	{
		if (!Morph) continue;
		const FString I = Morph->GetName();
		for (const FString& T : Trengs) if (I.Contains(T)) Morpher.FindOrAdd(T, Morph->GetFName());
	}
	for (const FString& T : Trengs) if (!Morpher.Contains(T)) UE_LOG(LogTemp, Warning, TEXT("%s mangler morph target %s"), *Sti, *T);
}

void APasientaktor::SettUttrykk(const FString& Navn)
{
	Maal.Reset();
	for (const FUttrykksdel& D : Uttrykksdeler) if (Navn == D.Uttrykk) Maal.Add(D.Morph, D.Styrke);
}

void APasientaktor::SettLyd(TCHAR Bokstav) { Visem = VisemFor(Bokstav); }

void APasientaktor::SettMorph(const TCHAR* Navn, float Verdi)
{
	Vekter.Add(Navn, Verdi);
	if (const FName* I = Morpher.Find(Navn)) Kropp->SetMorphTarget(*I, Verdi, false);
}

void APasientaktor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Alder += DeltaSeconds;

	float Blunk = 0.0f;
	if (Alder > NesteBlunk)
	{
		const float Del = (Alder - NesteBlunk) / Blunketid;
		if (Del < 1.0f) Blunk = FMath::Sin(Del * UE_PI);
		else NesteBlunk = Alder + FMath::FRandRange(2.5f, 6.0f);
	}
	for (const TCHAR* Navn : Ansiktsmorpher)
	{
		const FString Morph(Navn);
		if (Morph.Contains(TEXT("EyeBlink"))) SettMorph(Navn, Blunk);
		else if (Morph.Contains(TEXT("JawOpen"))) SettMorph(Navn, FMath::FInterpTo(Styrke(Morph), Visem >= 10 ? 0.22f : 0.0f, DeltaSeconds, 14.0f));
		else SettMorph(Navn, FMath::FInterpTo(Styrke(Morph), Maal.FindRef(Morph), DeltaSeconds, 3.0f));
	}
	for (int32 I = 0; I < static_cast<int32>(UE_ARRAY_COUNT(Visemer)); ++I)
	{
		SettMorph(Visemer[I], FMath::FInterpTo(Styrke(Visemer[I]), Visem == I + 1 ? 0.65f : 0.0f, DeltaSeconds, 16.0f));
	}
	Pustefase = FMath::Fractional(Pustefase + DeltaSeconds * Pustetakt);
	SettMorph(TEXT("Pust"), 0.5f - 0.5f * FMath::Cos(Pustefase * UE_TWO_PI));
}
