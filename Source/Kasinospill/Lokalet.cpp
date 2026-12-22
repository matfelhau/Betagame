#include "Lokalet.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "Former.h"

using kasino::ETing;

namespace
{
const FFlate Gull{0xE0A63A, 0.24f, 1.0f, 0.0f};
const FFlate Tre{0x4A2110, 0.32f, 0.0f, 0.0f};
const FFlate Morkt{0x15121A, 0.35f, 0.0f, 0.0f};
const FFlate Filt{0x0B5A38, 0.95f, 0.0f, 0.0f};
const FFlate Elfenben{0xF2E8D5, 0.4f, 0.0f, 0.0f};

FLinearColor Lineaer(uint32 Rgb)
{
	return FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(Rgb >> 16), static_cast<uint8>((Rgb >> 8) & 255), static_cast<uint8>(Rgb & 255)));
}

// Fast tilfeldighet, slik at samme gjest alltid ser lik ut
uint32 Blanding(int32 Fro, uint32 Salt)
{
	return ::GetTypeHash(FIntPoint(Fro * 7919, static_cast<int32>(Salt) * 104729)) * 2654435761u >> 8;
}
}

ALokalet::ALokalet()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Rot"));
	RootComponent->SetMobility(EComponentMobility::Movable);
}

// ---------------------------------------------------------------- byggeklosser

UStaticMesh* ALokalet::Form(const TCHAR* Navn, TFunctionRef<UStaticMesh*()> Lag)
{
	if (const TObjectPtr<UStaticMesh>* Funnet = Former.Find(Navn)) return *Funnet;
	UStaticMesh* Ny = Lag();
	Former.Add(Navn, Ny);
	return Ny;
}

UStaticMesh* ALokalet::Boks(float X, float Y, float Z, float Radius)
{
	return Form(*FString::Printf(TEXT("B%.1f_%.1f_%.1f_%.1f"), X, Y, Z, Radius), [&] { return former::Boks(this, FVector3f(X, Y, Z), Radius); });
}

UStaticMesh* ALokalet::Sylinder(float Radius, float Hoyde, float Kant)
{
	return Form(*FString::Printf(TEXT("S%.1f_%.1f_%.1f"), Radius, Hoyde, Kant), [&] { return former::Sylinder(this, Radius, Hoyde, Kant); });
}

UStaticMesh* ALokalet::Kule(float Radius)
{
	return Form(*FString::Printf(TEXT("K%.1f"), Radius), [&] { return former::Kule(this, Radius); });
}

UMaterialInterface* ALokalet::Flate(const FFlate& F)
{
	if (const TWeakObjectPtr<UMaterialInstanceDynamic>* Funnet = Flater.Find(F)) if (Funnet->IsValid()) return Funnet->Get();
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Grunn, this);
	M->SetVectorParameterValue(TEXT("Farge"), Lineaer(F.Rgb));
	M->SetScalarParameterValue(TEXT("Ruhet"), F.Ruhet);
	M->SetScalarParameterValue(TEXT("Metall"), F.Metall);
	M->SetScalarParameterValue(TEXT("Lys"), F.Lys);
	Flater.Add(F, M);
	Flateeier.Add(M);
	return M;
}

USceneComponent* ALokalet::Samling(USceneComponent* Forelder, const FVector& Sted, float Vinkel)
{
	USceneComponent* S = NewObject<USceneComponent>(this);
	S->SetMobility(EComponentMobility::Movable);
	S->SetupAttachment(Forelder);
	S->SetRelativeLocationAndRotation(Sted, FRotator(0.0, Vinkel, 0.0));
	S->RegisterComponent();
	return S;
}

UStaticMeshComponent* ALokalet::Del(USceneComponent* Forelder, UStaticMesh* M, const FFlate& F, const FVector& Sted, const FRotator& Vei, const FVector& Skala)
{
	UStaticMeshComponent* D = NewObject<UStaticMeshComponent>(this);
	D->SetMobility(EComponentMobility::Movable);
	D->SetupAttachment(Forelder);
	D->SetStaticMesh(M);
	D->SetMaterial(0, Flate(F));
	D->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	D->SetRelativeTransform(FTransform(Vei, Sted, Skala));
	D->SetCastShadow(F.Lys <= 0.0f);
	D->RegisterComponent();
	return D;
}

UPointLightComponent* ALokalet::Lampe(USceneComponent* Forelder, const FVector& Sted, uint32 Rgb, float Styrke, float Rekkevidde)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetMobility(EComponentMobility::Movable);
	L->SetupAttachment(Forelder);
	L->SetRelativeLocation(Sted);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Styrke);
	L->SetLightColor(Lineaer(Rgb));
	L->SetAttenuationRadius(Rekkevidde);
	L->SetSourceRadius(12.0f);
	L->SetCastShadows(false);
	L->RegisterComponent();
	return L;
}

void ALokalet::Ror(USceneComponent* Forelder, const TArray<FVector>& Linje, float Radius, const FFlate& F)
{
	for (int32 I = 0; I + 1 < Linje.Num(); ++I)
	{
		const FVector D = Linje[I + 1] - Linje[I];
		Del(Forelder, Sylinder(Radius, 10.0f, 0.1f), F, Linje[I], FRotationMatrix::MakeFromZ(D).Rotator(), FVector(1.0, 1.0, D.Size() / 10.0));
	}
	for (const FVector& P : Linje) Del(Forelder, Kule(Radius), F, P);
}

void ALokalet::Fjern(USceneComponent* Rot)
{
	if (!Rot) return;
	TArray<USceneComponent*> Alle;
	Rot->GetChildrenComponents(true, Alle);
	for (USceneComponent* K : Alle) K->DestroyComponent();
	Rot->DestroyComponent();
}

// ---------------------------------------------------------------- rommet

void ALokalet::Start()
{
	Grunn = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_Kasino.M_Kasino"));
	Teppe = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_Teppe.M_Teppe"));
	if (!Grunn || !Teppe)
	{
		UE_LOG(LogTemp, Error, TEXT("Materialene mangler. Kjør Verktoy/bygg_innhold.py."));
		Grunn = Teppe = UMaterial::GetDefaultMaterial(MD_Surface);
	}

	// Kuppelen er både bakgrunn og kilden til det myke lyset
	UStaticMeshComponent* Kuppel = Del(RootComponent, former::Kule(this, 50000.0f, 32, true), {0x24182E, 1.0f, 0.0f, 1.0f}, FVector::ZeroVector);
	Kuppel->SetCastShadow(false);

	Himmel = NewObject<USkyLightComponent>(this);
	Himmel->SetMobility(EComponentMobility::Movable);
	Himmel->SetupAttachment(RootComponent);
	Himmel->SourceType = SLS_CapturedScene;
	Himmel->SkyDistanceThreshold = 20000.0f;
	Himmel->bLowerHemisphereIsBlack = false;
	Himmel->SetIntensity(14.0f);
	Himmel->SetLightColor(FLinearColor(1.0f, 0.9f, 0.85f));
	Himmel->RegisterComponent();

	const auto Sol = [this](const FRotator& Vei, const FLinearColor& Farge, float Styrke, bool bSkygge)
	{
		UDirectionalLightComponent* L = NewObject<UDirectionalLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable);
		L->SetupAttachment(RootComponent);
		L->SetRelativeRotation(Vei);
		L->SetIntensity(Styrke);
		L->SetLightColor(Farge);
		L->SetCastShadows(bSkygge);
		L->DynamicShadowDistanceMovableLight = 6000.0f;
		L->LightSourceAngle = 4.0f;
		L->RegisterComponent();
	};
	Sol(FRotator(-58.0, -35.0, 0.0), FLinearColor(1.0f, 0.86f, 0.68f), 2.6f, true);
	Sol(FRotator(-35.0, 50.0, 0.0), FLinearColor(0.62f, 0.55f, 1.0f), 0.6f, false);

	UPostProcessComponent* Bilde = NewObject<UPostProcessComponent>(this);
	Bilde->SetupAttachment(RootComponent);
	Bilde->bUnbound = true;
	FPostProcessSettings& B = Bilde->Settings;
	B.bOverride_AutoExposureMethod = B.bOverride_AutoExposureApplyPhysicalCameraExposure = B.bOverride_AutoExposureBias = true;
	B.AutoExposureMethod = AEM_Manual;
	B.AutoExposureApplyPhysicalCameraExposure = false;
	B.AutoExposureBias = 0.4f;
	B.bOverride_BloomIntensity = B.bOverride_BloomThreshold = true;
	B.BloomIntensity = 0.55f;
	B.BloomThreshold = 1.0f;
	B.bOverride_VignetteIntensity = true;
	B.VignetteIntensity = 0.45f;
	B.bOverride_AmbientOcclusionIntensity = B.bOverride_AmbientOcclusionRadius = true;
	B.AmbientOcclusionIntensity = 0.7f;
	B.AmbientOcclusionRadius = 60.0f;
	Bilde->RegisterComponent();

	for (int32 I = 0; I < 4; ++I)
	{
		UStaticMeshComponent* M = Del(RootComponent, Boks(108.0f, 108.0f, 3.0f, 1.4f), {0x35D07F, 0.6f, 0.0f, 0.8f}, FVector::ZeroVector);
		M->SetVisibility(false);
		Merker.Add(M);
	}
	const float R = static_cast<float>(kasino::Barrekkevidde * Rutemaal);
	Barring = Del(RootComponent, former::Dreid(this, {{R + 3.0f, 0.0f}, {R + 3.0f, 3.0f}, {R - 3.0f, 3.0f}, {R - 3.0f, 0.0f}}, 96), {0x59C8FF, 0.5f, 0.0f, 3.0f}, FVector::ZeroVector);
	Barring->SetVisibility(false);
}

void ALokalet::ByggNeon(USceneComponent* Forelder, const FVector& Sted)
{
	const FFlate Rosa{0xFF3D77, 0.4f, 0.0f, 9.0f}, Varm{0xFFC24A, 0.4f, 0.0f, 7.0f};
	USceneComponent* N = Samling(Forelder, Sted);
	const auto P = [](double Y, double Z) { return FVector(0.0, Y, Z); };
	// Bokstavene er 60 brede og 90 høye
	TArray<FVector> O, S;
	for (int32 I = 0; I <= 24; ++I)
	{
		const double V = UE_DOUBLE_TWO_PI * I / 24.0;
		O.Add(P(30.0 + 28.0 * FMath::Sin(V), 45.0 + 45.0 * FMath::Cos(V)));
	}
	for (int32 I = 0; I <= 9; ++I) { const double V = FMath::DegreesToRadians(60.0 + 210.0 * I / 9.0); S.Add(P(29.0 + 25.0 * FMath::Cos(V), 67.0 + 23.0 * FMath::Sin(V))); }
	for (int32 I = 0; I <= 9; ++I) { const double V = FMath::DegreesToRadians(90.0 - 210.0 * I / 9.0); S.Add(P(29.0 + 25.0 * FMath::Cos(V), 22.0 + 22.0 * FMath::Sin(V))); }
	const TArray<TArray<FVector>> K{{P(6, 0), P(6, 90)}, {P(54, 90), P(6, 42), P(56, 0)}};
	const TArray<TArray<FVector>> A{{P(2, 0), P(30, 90), P(58, 0)}, {P(13, 32), P(47, 32)}};
	const TArray<TArray<FVector>> II{{P(30, 0), P(30, 90)}};
	const TArray<TArray<FVector>> NN{{P(6, 0), P(6, 90), P(54, 0), P(54, 90)}};
	const TArray<TArray<TArray<FVector>>> Ord{K, A, {S}, II, NN, {O}};
	const double Bredder[] = {74.0, 74.0, 74.0, 44.0, 76.0, 60.0};
	double Y = -201.0;
	for (int32 I = 0; I < Ord.Num(); ++I)
	{
		const double Skyv = I == 3 ? -15.0 : 0.0;
		USceneComponent* Bokstav = Samling(N, FVector(0.0, Y + Skyv, 0.0));
		for (const TArray<FVector>& Strek : Ord[I]) Ror(Bokstav, Strek, 3.2f, Rosa);
		Y += Bredder[I];
	}
	Ror(N, {P(-225, -22), P(225, -22), P(225, 112), P(-225, 112), P(-225, -22)}, 2.0f, Varm);
	Lampe(N, FVector(-90.0, -110.0, 45.0), 0xFF3D77, 9.0f, 900.0f);
	Lampe(N, FVector(-90.0, 110.0, 45.0), 0xFF3D77, 9.0f, 900.0f);
}

void ALokalet::ByggRom(int32 Niva)
{
	Fjern(Rom);
	VistNiva = Niva;
	Rom = Samling(RootComponent, FVector::ZeroVector);
	const kasino::Lokale& L = kasino::Lokaldata(Niva);
	const float B = static_cast<float>(L.B * Rutemaal), H = static_cast<float>(L.H * Rutemaal);
	const double M = Rutemaal * 0.5;
	const FVector Midt(M - H * 0.5, B * 0.5 - M, 0.0);
	constexpr float Vegg = 250.0f;
	const FFlate Panel{0x3A0F1E, 0.55f, 0.0f, 0.0f}, Vegger{0x551327, 0.8f, 0.0f, 0.0f};

	UStaticMeshComponent* Gulv = Del(Rom, Boks(H, B, 20.0f, 0.5f), Morkt, FVector(Midt.X, Midt.Y, -20.0));
	Gulv->SetMaterial(0, Teppe);
	Del(Rom, Boks(H + 40.0f, B + 40.0f, 30.0f, 6.0f), Morkt, FVector(Midt.X, Midt.Y, -52.0));
	// Gullkant langs de åpne sidene
	Del(Rom, Boks(10.0f, B + 20.0f, 14.0f, 3.0f), Gull, FVector(M - H - 5.0, Midt.Y, -10.0));
	Del(Rom, Boks(H + 10.0f, 10.0f, 14.0f, 3.0f), Gull, FVector(Midt.X, B - M + 5.0, -10.0));

	// Bakveggen
	const double Bak = M + 10.0;
	Del(Rom, Boks(20.0f, B + 40.0f, Vegg, 2.0f), Vegger, FVector(Bak, Midt.Y - 10.0, 0.0));
	Del(Rom, Boks(8.0f, B, 80.0f, 2.0f), Panel, FVector(M - 3.0, Midt.Y, 0.0));
	Del(Rom, Boks(12.0f, B, 6.0f, 2.0f), Gull, FVector(M - 5.0, Midt.Y, 80.0));
	Del(Rom, Boks(28.0f, B + 44.0f, 10.0f, 3.0f), Gull, FVector(Bak, Midt.Y - 10.0, Vegg));
	// Venstre vegg med åpning til døren
	const double Ve = -M - 10.0;
	const double DorBak = -(kasino::Dorrad - 0.5) * Rutemaal, DorFram = -(kasino::Dorrad + 0.5) * Rutemaal, Fram = M - H;
	const auto Sidevegg = [&](double Fra, double Til)
	{
		const float Lengde = static_cast<float>(FMath::Abs(Fra - Til));
		const double X = (Fra + Til) * 0.5;
		Del(Rom, Boks(Lengde, 20.0f, Vegg, 2.0f), Vegger, FVector(X, Ve, 0.0));
		Del(Rom, Boks(Lengde, 8.0f, 80.0f, 2.0f), Panel, FVector(X, -M + 3.0, 0.0));
		Del(Rom, Boks(Lengde, 12.0f, 6.0f, 2.0f), Gull, FVector(X, -M + 5.0, 80.0));
	};
	Sidevegg(M, DorBak);
	Sidevegg(DorFram, Fram);
	Del(Rom, Boks(static_cast<float>(DorBak - DorFram), 20.0f, Vegg - 190.0f, 2.0f), Vegger, FVector((DorBak + DorFram) * 0.5, Ve, 190.0));
	Del(Rom, Boks(H + 4.0f, 28.0f, 10.0f, 3.0f), Gull, FVector(Midt.X, Ve, Vegg));
	for (const double X : {DorBak, DorFram}) Del(Rom, Boks(10.0f, 30.0f, 194.0f, 3.0f), Gull, FVector(X, Ve, 0.0));
	Del(Rom, Boks(130.0f, 30.0f, 10.0f, 3.0f), Gull, FVector((DorBak + DorFram) * 0.5, Ve, 190.0));
	// Rød løper inn døren
	Del(Rom, Boks(84.0f, 190.0f, 2.0f, 0.8f), {0xA3122A, 0.9f, 0.0f, 0.0f}, FVector((DorBak + DorFram) * 0.5, -M - 20.0, 0.2));
	Del(Rom, Boks(130.0f, 130.0f, 20.0f, 2.0f), Morkt, FVector((DorBak + DorFram) * 0.5, -M - 75.0, -20.0));
	Lampe(Rom, FVector((DorBak + DorFram) * 0.5, -M - 60.0, 150.0), 0xFFC98A, 6.0f, 500.0f);

	ByggNeon(Rom, FVector(M - 12.0, Midt.Y, 125.0));

	// Vegglamper
	const FFlate Paere{0xFFD9A0, 0.4f, 0.0f, 6.0f};
	for (int32 I = 1; I < L.B; I += 3)
	{
		const double Y = I * Rutemaal;
		if (FMath::Abs(Y - Midt.Y) < 290.0) continue;
		Del(Rom, Sylinder(7.0f, 24.0f, 2.0f), Gull, FVector(M - 14.0, Y, 128.0));
		Del(Rom, Kule(11.0f), Paere, FVector(M - 14.0, Y, 160.0));
		Lampe(Rom, FVector(M - 50.0, Y, 160.0), 0xFFB56B, 5.0f, 450.0f);
	}
	for (int32 I = 3; I < L.H; I += 3)
	{
		const double X = -I * Rutemaal;
		Del(Rom, Sylinder(7.0f, 24.0f, 2.0f), Gull, FVector(X, -M + 14.0, 128.0));
		Del(Rom, Kule(11.0f), Paere, FVector(X, -M + 14.0, 160.0));
		Lampe(Rom, FVector(X, -M + 50.0, 160.0), 0xFFB56B, 5.0f, 450.0f);
	}
	Himmel->RecaptureSky();
}

// ---------------------------------------------------------------- spillene

USceneComponent* ALokalet::Figur(USceneComponent* Forelder, const FVector& Sted, float Vinkel, int32 Fro, bool bAnsatt)
{
	static const uint32 Klaer[] = {0x2B4C7E, 0x7A1F3D, 0xD9A441, 0x2F6B5E, 0x5B3A8C, 0xC4512D, 0xE8DFD0, 0x1F2430, 0x3E8FB0, 0xB23A6B};
	static const uint32 Hud[] = {0xF1C9A5, 0xE0AC7E, 0xB97A50, 0x7B4A2E, 0x4F2E1D};
	static const uint32 Harfarger[] = {0x1C1412, 0x4A2C17, 0x8A5A2B, 0xD8B36A, 0x9A9A9E, 0x6E2316};
	const FFlate Drakt{bAnsatt ? 0xF2F2F2u : Klaer[Blanding(Fro, 1) % 10], 0.75f, 0.0f, 0.0f};
	const FFlate Bukse{bAnsatt ? 0x15151Bu : Blanding(Fro, 2) % 2 ? 0x1B1E2Au : 0x3A2F2Au, 0.8f, 0.0f, 0.0f};
	const FFlate Skinn{Hud[Blanding(Fro, 3) % 5], 0.55f, 0.0f, 0.0f};
	const FFlate Har{Harfarger[Blanding(Fro, 4) % 6], 0.6f, 0.0f, 0.0f};

	USceneComponent* K = Samling(Forelder, Sted, Vinkel);
	UStaticMesh* Bein = Form(TEXT("Bein"), [this] { return former::Dreid(this, {{0.0f, 0.0f}, {12.0f, 0.0f}, {14.0f, 3.0f}, {13.0f, 20.0f}, {15.0f, 48.0f}, {0.0f, 50.0f}}, 24); });
	UStaticMesh* Over = Form(TEXT("Over"), [this] { return former::Dreid(this, {{0.0f, 44.0f}, {15.5f, 45.0f}, {16.0f, 52.0f}, {17.5f, 72.0f}, {19.0f, 88.0f}, {17.5f, 97.0f}, {12.0f, 103.0f}, {6.0f, 106.0f}, {5.0f, 112.0f}, {0.0f, 112.0f}}, 24); });
	UStaticMesh* Arm = Form(TEXT("Arm"), [this] { return former::Dreid(this, {{0.0f, 0.0f}, {3.2f, 1.0f}, {4.5f, 4.0f}, {5.2f, 38.0f}, {3.6f, 43.0f}, {0.0f, 44.0f}}, 16); });
	const FVector Flat(0.72, 1.0, 1.0);
	Del(K, Bein, Bukse, FVector::ZeroVector, FRotator::ZeroRotator, Flat);
	Del(K, Over, Drakt, FVector::ZeroVector, FRotator::ZeroRotator, Flat);
	if (bAnsatt)
	{
		Del(K, Form(TEXT("Vest"), [this] { return former::Dreid(this, {{16.2f, 45.0f}, {17.0f, 52.0f}, {18.5f, 72.0f}, {19.8f, 86.0f}}, 24); }), {0x7A1026, 0.6f, 0.0f, 0.0f}, FVector::ZeroVector, FRotator::ZeroRotator, Flat);
		Del(K, Boks(4.0f, 12.0f, 5.0f, 1.5f), Morkt, FVector(9.5, 0.0, 99.0));
	}
	// Armene holdes litt frem, mot spillet
	for (const double Side : {-1.0, 1.0})
	{
		Del(K, Arm, Drakt, FVector(15.0, Side * 20.0, 58.0), FRotator(22.0, 0.0, 0.0));
		Del(K, Kule(5.0f), Skinn, FVector(16.0, Side * 20.0, 57.0));
	}
	Del(K, Kule(15.0f), Skinn, FVector(0.0, 0.0, 124.0), FRotator::ZeroRotator, FVector(0.95, 0.9, 1.05));
	Del(K, Kule(16.0f), Har, FVector(-3.0, 0.0, 128.0), FRotator::ZeroRotator, FVector(0.95, 0.95, 0.95));
	if (!bAnsatt && Blanding(Fro, 5) % 3 == 0) Del(K, Kule(14.0f), Har, FVector(-9.0, 0.0, 114.0), FRotator::ZeroRotator, FVector(0.6, 1.0, 1.3));
	if (!bAnsatt && Blanding(Fro, 6) % 6 == 0)
	{
		Del(K, Sylinder(23.0f, 3.0f), Bukse, FVector(-1.0, 0.0, 134.0));
		Del(K, Sylinder(14.0f, 16.0f, 3.0f), Bukse, FVector(-1.0, 0.0, 135.0));
	}
	return K;
}

void ALokalet::ByggTing(FTingbilde& B, ETing Type, int32 Id, USceneComponent* Forelder)
{
	// Fronten vender mot kameraet, altså mot minus X
	B.Type = static_cast<int32>(Type);
	B.Rot = Samling(Forelder, FVector::ZeroVector);
	USceneComponent* R = B.Rot;
	const double Midt = (kasino::Data(Type).Bredde - 1) * Rutemaal * 0.5;

	if (Type == ETing::Automat)
	{
		static const uint32 Farger[] = {0xB3122E, 0x5A2BC4, 0x0F6FA8, 0xC7651A, 0x0E8A63};
		const uint32 F = Farger[static_cast<uint32>(Id) % 5];
		const FFlate Lakk{F, 0.22f, 0.0f, 0.0f};
		Del(R, Boks(74.0f, 80.0f, 62.0f, 5.0f), Morkt, FVector(8.0, 0.0, 0.0));
		Del(R, Boks(4.0f, 60.0f, 38.0f, 2.0f), Lakk, FVector(-30.0, 0.0, 12.0));
		Del(R, Boks(56.0f, 80.0f, 92.0f, 8.0f), Lakk, FVector(17.0, 0.0, 58.0));
		Del(R, Boks(34.0f, 76.0f, 7.0f, 3.0f), Gull, FVector(-22.0, 0.0, 60.0), FRotator(-12.0, 0.0, 0.0));
		for (int32 I = -2; I <= 2; ++I) Del(R, Sylinder(4.5f, 4.0f), {I == 2 ? 0xFF3040u : 0xFFE9B0u, 0.3f, 0.0f, 2.5f}, FVector(-25.0, I * 13.0, 66.0));
		// Skjermen med tre hjul
		Del(R, Boks(6.0f, 68.0f, 54.0f, 3.0f), Gull, FVector(-11.0, 0.0, 80.0));
		Del(R, Boks(6.0f, 62.0f, 48.0f, 2.0f), {0x1A0D24, 0.2f, 0.0f, 0.0f}, FVector(-12.5, 0.0, 83.0));
		for (int32 I = -1; I <= 1; ++I) B.Hjul.Add(Del(R, Boks(5.0f, 17.0f, 34.0f, 2.0f), {0xFFF3D6, 0.4f, 0.0f, 1.2f}, FVector(-14.5, I * 20.0, 90.0)));
		for (const double Y : {-41.0, 41.0}) Del(R, Boks(5.0f, 4.0f, 84.0f, 1.5f), {0xFFC24A, 0.4f, 0.0f, 3.5f}, FVector(-8.0, Y, 62.0));
		// Skiltet på toppen
		Del(R, Boks(26.0f, 84.0f, 32.0f, 10.0f), Gull, FVector(14.0, 0.0, 148.0));
		B.Lampe = Del(R, Boks(24.0f, 74.0f, 22.0f, 7.0f), {F, 0.3f, 0.0f, 4.0f}, FVector(10.0, 0.0, 153.0));
		Del(R, Kule(6.0f), {0xFFE9B0, 0.3f, 0.0f, 5.0f}, FVector(14.0, 0.0, 183.0));
		// Spak
		Del(R, Sylinder(2.5f, 34.0f), Gull, FVector(4.0, 46.0, 78.0));
		Del(R, Kule(6.5f), {0xD5162F, 0.2f, 0.0f, 0.0f}, FVector(4.0, 46.0, 114.0));
		B.Lys = Lampe(R, FVector(-60.0, 0.0, 110.0), F, 3.5f, 260.0f);
		return;
	}

	if (Type == ETing::Blackjack)
	{
		Del(R, Sylinder(26.0f, 66.0f, 4.0f), Tre, FVector(-8.0, Midt, 0.0), FRotator::ZeroRotator, FVector(0.8, 2.2, 1.0));
		Del(R, Sylinder(100.0f, 10.0f, 4.0f), Tre, FVector(-8.0, Midt, 66.0), FRotator::ZeroRotator, FVector(0.5, 1.06, 1.0));
		Del(R, Sylinder(92.0f, 3.0f), Filt, FVector(-8.0, Midt, 75.0), FRotator::ZeroRotator, FVector(0.48, 1.05, 1.0));
		for (int32 P = 0; P < 3; ++P)
		{
			const double Y = -60.0 + 240.0 * (P + 0.5) / 3.0;
			const double X = P == 1 ? -36.0 : -26.0;
			for (int32 K = 0; K < 2; ++K) Del(R, Boks(13.0f, 9.0f, 1.0f, 0.4f), Elfenben, FVector(X + 14.0 + K * 3.0, Y + K * 7.0 - 3.0, 78.2 + K * 0.8), FRotator(0.0, K * 8.0, 0.0));
			for (int32 K = 0; K < 3; ++K) Del(R, Sylinder(4.0f, 2.0f, 0.5f), {K % 2 ? 0xF2E8D5u : 0xC41E3Au, 0.4f, 0.0f, 0.0f}, FVector(X - 1.0, Y + 12.0, 78.0 + K * 2.1));
		}
		for (int32 K = 0; K < 4; ++K) Del(R, Boks(13.0f, 9.0f, 1.0f, 0.4f), K == 0 ? FFlate{0x8C1230, 0.5f, 0.0f, 0.0f} : Elfenben, FVector(14.0, Midt - 20.0 + K * 12.0, 78.2));
		Del(R, Boks(12.0f, 60.0f, 5.0f, 2.0f), Morkt, FVector(27.0, Midt, 77.0));
		for (int32 K = 0; K < 5; ++K) Del(R, Sylinder(4.5f, 7.0f, 0.5f), {K % 2 ? 0x2456B8u : 0xD9A441u, 0.4f, 0.0f, 0.0f}, FVector(27.0, Midt - 22.0 + K * 11.0, 80.0));
		Figur(R, FVector(50.0, Midt, 0.0), 180.0f, Id, true);
		B.Lys = Lampe(R, FVector(-20.0, Midt, 170.0), 0xFFD9A0, 3.0f, 260.0f);
		return;
	}

	if (Type == ETing::Rulett)
	{
		for (const double Y : {-30.0, 150.0}) Del(R, Boks(50.0f, 24.0f, 64.0f, 5.0f), Tre, FVector(-4.0, Y, 0.0));
		Del(R, Boks(92.0f, 228.0f, 12.0f, 5.5f), Tre, FVector(-4.0, Midt, 62.0));
		Del(R, Boks(80.0f, 214.0f, 4.0f, 1.5f), Filt, FVector(-4.0, Midt, 72.0));
		// Feltene man setter innsatsen på
		for (int32 I = 0; I < 7; ++I) for (int32 J = 0; J < 3; ++J)
		{
			Del(R, Boks(18.0f, 15.0f, 1.0f, 0.4f), {(I + J) % 2 ? 0xB0142Eu : 0x14121Au, 0.7f, 0.0f, 0.0f}, FVector(-24.0 + J * 20.0, 40.0 + I * 17.0, 75.6));
		}
		for (int32 K = 0; K < 6; ++K) Del(R, Sylinder(4.5f, 3.0f + 2.0f * (K % 3), 0.5f), {K % 2 ? 0xD9A441u : 0xF2E8D5u, 0.4f, 0.0f, 0.0f}, FVector(-24.0 + 20.0 * (K % 3), 48.0 + K * 17.0, 76.6));
		// Hjulet
		UStaticMesh* Skaal = Form(TEXT("Skaal"), [this] { return former::Dreid(this, {{0.0f, 0.0f}, {34.0f, 0.0f}, {39.0f, 4.0f}, {40.0f, 12.0f}, {37.0f, 13.0f}, {33.0f, 6.0f}, {0.0f, 4.0f}}, 40); });
		Del(R, Skaal, Tre, FVector(-4.0, -4.0, 75.0));
		B.Hjul.Add(Del(R, Sylinder(31.0f, 3.0f), Gull, FVector(-4.0, -4.0, 80.0)));
		for (int32 I = 0; I < 18; ++I)
		{
			const double V = UE_DOUBLE_TWO_PI * I / 18.0;
			Del(B.Hjul[0], Boks(9.0f, 9.0f, 1.5f, 0.4f), {I == 0 ? 0x0E8A4Au : I % 2 ? 0xB0142Eu : 0x14121Au, 0.5f, 0.0f, 0.0f}, FVector(25.0 * FMath::Cos(V), 25.0 * FMath::Sin(V), 2.5), FRotator(0.0, FMath::RadiansToDegrees(V), 0.0));
		}
		Del(B.Hjul[0], Sylinder(5.0f, 12.0f, 2.0f), Gull, FVector(0.0, 0.0, 3.0));
		Del(B.Hjul[0], Kule(2.5f), {0xFFFFFF, 0.2f, 0.0f, 1.0f}, FVector(17.0, 6.0, 5.5));
		Figur(R, FVector(55.0, Midt, 0.0), 180.0f, Id, true);
		B.Lys = Lampe(R, FVector(-20.0, Midt, 170.0), 0xFFD9A0, 4.0f, 280.0f);
		return;
	}

	// Baren
	Del(R, Boks(34.0f, 232.0f, 92.0f, 4.0f), Tre, FVector(-28.0, Midt, 0.0));
	Del(R, Boks(48.0f, 240.0f, 7.0f, 3.0f), {0x1C1A20, 0.12f, 0.0f, 0.0f}, FVector(-30.0, Midt, 92.0));
	for (int32 I = 0; I < 4; ++I) Del(R, Boks(3.0f, 48.0f, 60.0f, 1.2f), {0x6B3219, 0.35f, 0.0f, 0.0f}, FVector(-46.0, Midt - 84.0 + I * 56.0, 18.0));
	Del(R, Boks(3.0f, 226.0f, 3.0f, 1.2f), {0x59C8FF, 0.4f, 0.0f, 5.0f}, FVector(-47.0, Midt, 86.0));
	Del(R, Boks(16.0f, 232.0f, 170.0f, 3.0f), Tre, FVector(50.0, Midt, 0.0));
	for (int32 H = 0; H < 2; ++H)
	{
		const double Z = 100.0 + H * 36.0;
		Del(R, Boks(16.0f, 220.0f, 4.0f, 1.5f), Gull, FVector(38.0, Midt, Z));
		Del(R, Boks(2.0f, 216.0f, 28.0f, 0.8f), {0x2C7FB8, 0.4f, 0.0f, 1.6f}, FVector(41.0, Midt, Z + 4.0));
		static const uint32 Flasker[] = {0x0F7A4A, 0xB3541E, 0xD9C9A0, 0x7A1F3D, 0x2456B8, 0xE0A63A};
		UStaticMesh* Flaske = Form(TEXT("Flaske"), [this] { return former::Dreid(this, {{0.0f, 0.0f}, {5.0f, 0.0f}, {5.0f, 14.0f}, {2.0f, 19.0f}, {2.0f, 25.0f}, {0.0f, 25.0f}}, 14); });
		for (int32 I = 0; I < 13; ++I) Del(R, Flaske, {Flasker[(I * 5 + H * 2) % 6], 0.12f, 0.0f, 0.15f}, FVector(34.0, Midt - 96.0 + I * 16.0, Z + 4.0));
	}
	Figur(R, FVector(12.0, Midt, 0.0), 180.0f, Id, true);
	for (int32 I = 0; I < 3; ++I) Del(R, Sylinder(4.0f, 9.0f, 1.0f), {0xF6D98A, 0.1f, 0.0f, 0.4f}, FVector(-38.0, Midt - 60.0 + I * 55.0, 99.0));
	B.Lys = Lampe(R, FVector(-30.0, Midt, 160.0), 0x59C8FF, 5.0f, 330.0f);
}

// ---------------------------------------------------------------- hvert bilde

void ALokalet::VisMerke(kasino::Rute Sted, int32 Bredde, bool bOk, bool bPlasser)
{
	for (int32 I = 0; I < Merker.Num(); ++I)
	{
		const int32 Kol = I % 2;
		const bool bForan = I >= 2;
		const bool bVis = Kol < Bredde && (!bForan || bPlasser);
		Merker[I]->SetVisibility(bVis);
		if (!bVis) continue;
		Merker[I]->SetRelativeLocation(Punkt(Sted.X + Kol, Sted.Y + (bForan ? 1 : 0), 0.5));
		Merker[I]->SetMaterial(0, Flate({!bPlasser ? 0xE9B949u : bOk ? 0x2FBF75u : 0xE5353Fu, 0.6f, 0.0f, bForan ? 0.25f : 0.9f}));
	}
}

void ALokalet::VisForslag(const kasino::Ting* Ting)
{
	const int32 Type = Ting ? static_cast<int32>(Ting->Type) : -1;
	if (Type != ForslagType || (Ting && Ting->Id != ForslagId))
	{
		Fjern(Forslag.Rot);
		Forslag = FTingbilde();
		ForslagType = Type;
		if (Ting) { ForslagId = Ting->Id; ByggTing(Forslag, Ting->Type, Ting->Id, RootComponent); }
	}
	if (Ting) Forslag.Rot->SetRelativeLocation(Punkt(Ting->Sted.X, Ting->Sted.Y, 12.0 + 3.0 * FMath::Sin(Alder * 5.0f)));
}

void ALokalet::VisBarring(bool bVis, FVector Sted)
{
	Barring->SetVisibility(bVis);
	Barring->SetRelativeLocation(Sted);
}

void ALokalet::Hendelse(const kasino::Hendelse& H)
{
	if (FTingbilde* B = Tingbilder.Find(H.Ting))
	{
		B->Snurr = 1.0f;
		if (H.Type == kasino::EHendelse::Gevinst) B->Feiring = FMath::Max(B->Feiring, 0.6f);
		if (H.Type == kasino::EHendelse::Storgevinst) B->Feiring = 4.0f;
	}
}

void ALokalet::Vis(const kasino::Spill& Spill, float Spilltid, float Ekte)
{
	Alder += Ekte;
	if (VistNiva != Spill.Niva) ByggRom(Spill.Niva);

	for (auto& P : Tingbilder) P.Value.bSett = false;
	for (const kasino::Ting& T : Spill.Tingene)
	{
		FTingbilde* B = Tingbilder.Find(T.Id);
		if (!B)
		{
			B = &Tingbilder.Add(T.Id);
			ByggTing(*B, T.Type, T.Id, RootComponent);
		}
		B->bSett = true;
		// Tingen som flyttes vises av forslaget i stedet
		const bool bFlyttes = ForslagType >= 0 && ForslagId == T.Id;
		B->Rot->SetVisibility(!bFlyttes, true);
		B->Rot->SetRelativeLocation(Punkt(T.Sted.X, T.Sted.Y));
		B->Snurr = FMath::Max(0.0f, B->Snurr - Spilltid * 0.9f);
		B->Feiring = FMath::Max(0.0f, B->Feiring - Ekte);
		if (T.Type == ETing::Automat)
		{
			static const uint32 Tegn[] = {0xFFD75A, 0xFF4B5C, 0x6BE38A, 0x6CC6FF, 0xFFF3D6};
			for (int32 I = 0; I < B->Hjul.Num(); ++I)
			{
				// Hjulene stopper ett etter ett
				const bool bGaar = B->Snurr > 0.55f - 0.2f * static_cast<float>(I);
				const uint32 Nr = bGaar ? static_cast<uint32>(Alder * 14.0f) + static_cast<uint32>(I * 2) : B->Feiring > 0.0f ? 0u : Blanding(T.Id + I * 31, static_cast<uint32>(Alder * 0.2f));
				B->Hjul[I]->SetMaterial(0, Flate({Tegn[Nr % 5], 0.4f, 0.0f, 1.2f}));
			}
			B->Lys->SetIntensity(B->Feiring > 0.0f ? 14.0f + 10.0f * FMath::Sin(Alder * 22.0f) : 3.5f);
		}
		else if (T.Type == ETing::Rulett)
		{
			B->Hjul[0]->AddLocalRotation(FRotator(0.0, Spilltid * (40.0f + 500.0f * B->Snurr), 0.0));
			B->Lys->SetIntensity(B->Feiring > 0.6f ? 14.0f + 8.0f * FMath::Sin(Alder * 22.0f) : 4.0f);
		}
	}
	for (auto It = Tingbilder.CreateIterator(); It; ++It) if (!It.Value().bSett) { Fjern(It.Value().Rot); It.RemoveCurrent(); }

	for (auto& P : Gjestebilder) P.Value.bSett = false;
	for (const kasino::Gjest& G : Spill.Gjestene)
	{
		FGjestebilde* B = Gjestebilder.Find(G.Id);
		const FVector Sted = Punkt(G.X, G.Y);
		if (!B)
		{
			B = &Gjestebilder.Add(G.Id);
			B->Rot = Samling(RootComponent, Sted);
			B->Kropp = Figur(B->Rot, FVector::ZeroVector, 0.0f, G.Id, false);
			B->Forrige = Sted;
			B->Vinkel = 90.0f;
			const double Hoyde = 0.92 + 0.001 * (Blanding(G.Id, 9) % 170);
			B->Rot->SetRelativeScale3D(FVector(Hoyde));
		}
		B->bSett = true;
		const FVector Vei = Sted - B->Forrige;
		B->Forrige = Sted;
		const bool bGaar = Vei.SizeSquared() > 0.01;
		const float Maal = bGaar ? static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(Vei.Y, Vei.X))) : G.Tilstand == kasino::ETilstand::Spiller ? 0.0f : B->Vinkel;
		B->Vinkel += FMath::FindDeltaAngleDegrees(B->Vinkel, Maal) * FMath::Min(1.0f, Ekte * 12.0f);
		B->Gange += static_cast<float>(Vei.Size()) * 0.09f;
		const float Fart = bGaar ? 1.0f : 0.0f;
		const float Pust = FMath::Sin(Alder * 2.2f + static_cast<float>(G.Id)) * 0.6f;
		B->Rot->SetRelativeLocationAndRotation(Sted, FRotator(0.0, B->Vinkel, 0.0));
		B->Kropp->SetRelativeLocationAndRotation(FVector(0.0, 0.0, FMath::Abs(FMath::Sin(B->Gange)) * 7.0f * Fart), FRotator(bGaar ? -5.0f : Pust, 0.0, FMath::Sin(B->Gange) * 5.0f * Fart));
	}
	for (auto It = Gjestebilder.CreateIterator(); It; ++It) if (!It.Value().bSett) { Fjern(It.Value().Rot); It.RemoveCurrent(); }
}
