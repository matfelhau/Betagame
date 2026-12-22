#include "Skjerm.h"

#include "Components/AudioComponent.h"
#include "Components/RectLightComponent.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundBase.h"

#include "Kjerne/Maskin.h"

namespace
{
// Målene på glasset i centimeter. De samme tallene står i Verktoy/blender/rom.py.
constexpr double GlassB = 33.6;
constexpr double GlassH = 25.2;
constexpr double Bule = 1.2;

/** Hvor langt glasset buler ut mot spilleren. X går mot høyre og Z oppover, sett fra stolen. */
double Bulning(double X, double Z)
{
	const double U = 2.0 * X / GlassB;
	const double V = 2.0 * Z / GlassH;
	return Bule * (1.0 - 0.5 * U * U - 0.5 * V * V);
}
}

FString ASkjerm::Lagringsfil()
{
	const TCHAR* Linje = FCommandLine::Get();
	const bool bTest = FParse::Param(Linje, TEXT("Selvtest")) || FParse::Param(Linje, TEXT("SelvtestLast")) || FParse::Param(Linje, TEXT("SelvtestOppstart"));
	return FPaths::ProjectSavedDir() / (bTest ? TEXT("Selvtest.sav") : TEXT("Diskett.sav"));
}

ASkjerm::ASkjerm()
{
	PrimaryActorTick.bCanEverTick = true;

	Glass = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Glass"));
	Glass->SetCastShadow(false);
	Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = Glass;

	Skjermlys = CreateDefaultSubobject<URectLightComponent>(TEXT("Skjermlys"));
	Skjermlys->SetupAttachment(Glass);
	// Foran rammen, som stikker 3,8 cm ut. Lenger inne treffer lyset glasset og brenner ut kanten.
	Skjermlys->SetRelativeLocationAndRotation(FVector(0, 4.5, 0), FRotator(0, 90, 0));
	Skjermlys->SetSourceWidth(static_cast<float>(GlassB));
	Skjermlys->SetSourceHeight(static_cast<float>(GlassH));
	Skjermlys->SetAttenuationRadius(250);
	Skjermlys->SetIntensityUnits(ELightUnits::Lumens);
	Skjermlys->SetIntensity(18);
}

ASkjerm::~ASkjerm() = default;

void ASkjerm::ByggGlass()
{
	constexpr int32 N = 40;
	TArray<FVector> Punkter;
	TArray<int32> Trekanter;
	TArray<FVector> Normaler;
	TArray<FVector2D> Uv;
	TArray<FProcMeshTangent> Tangenter;
	for (int32 J = 0; J <= N; ++J)
	{
		for (int32 I = 0; I <= N; ++I)
		{
			const double X = (static_cast<double>(I) / N - 0.5) * GlassB;
			const double Z = (0.5 - static_cast<double>(J) / N) * GlassH;
			Punkter.Add(FVector(X, Bulning(X, Z), Z));
			Normaler.Add(FVector(4.0 * Bule * X / (GlassB * GlassB), 1.0, 4.0 * Bule * Z / (GlassH * GlassH)).GetSafeNormal());
			Uv.Add(FVector2D(static_cast<double>(I) / N, static_cast<double>(J) / N));
			Tangenter.Add(FProcMeshTangent(1, 0, 0));
		}
	}
	for (int32 J = 0; J < N; ++J)
	{
		for (int32 I = 0; I < N; ++I)
		{
			const int32 A = J * (N + 1) + I;
			Trekanter.Append({A, A + 1, A + N + 1, A + 1, A + N + 2, A + N + 1});
		}
	}
	Glass->CreateMeshSection(0, Punkter, Trekanter, Normaler, Uv, TArray<FColor>(), Tangenter, false);
}

void ASkjerm::BeginPlay()
{
	Super::BeginPlay();
	ByggGlass();

	Bilde = UTexture2D::CreateTransient(kjerne::SkjermB, kjerne::SkjermH, PF_B8G8R8A8);
	Bilde->SRGB = true;
	Bilde->Filter = TF_Bilinear;
	Bilde->AddressX = TA_Clamp;
	Bilde->AddressY = TA_Clamp;
	Bilde->NeverStream = true;
	Bilde->UpdateResource();
	// Hentes her og ikke i konstruktøren, slik at Verktoy/bygg_rom.py kan lage materialet på nytt.
	Grunnmateriale = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materialer/M_Skjerm.M_Skjerm"));
	if (Grunnmateriale)
	{
		Materiale = UMaterialInstanceDynamic::Create(Grunnmateriale, this);
		Materiale->SetTextureParameterValue(TEXT("Bilde"), Bilde);
		Glass->SetMaterial(0, Materiale);
	}

	Maskin = MakeShared<kjerne::Maskin>();
	TArray<uint8> Data;
	const FString Fil = FPaths::ProjectContentDir() / TEXT("Maskin/maskin.dat");
	if (!FFileHelper::LoadFileToArray(Data, *Fil) || !Maskin->L.LastData(std::vector<uint8_t>(Data.GetData(), Data.GetData() + Data.Num())))
	{
		UE_LOG(LogTemp, Error, TEXT("Fant ikke gyldige skrifter og bilder i %s"), *Fil);
	}

	// -Fro=5 gir samme marked hver gang, og -HoppOver går rett til skrivebordet. Begge er nyttige ved testing.
	int32 Fro = 0;
	const bool bFastFro = FParse::Value(FCommandLine::Get(), TEXT("Fro="), Fro);
	bool bFortsatte = false;
	if (!bFastFro && IFileManager::Get().FileExists(*Lagringsfil()))
	{
		TArray<uint8> Lagret;
		bFortsatte = FFileHelper::LoadFileToArray(Lagret, *Lagringsfil())
			&& Maskin->Fortsett(std::vector<uint8_t>(Lagret.GetData(), Lagret.GetData() + Lagret.Num()));
	}
	if (!bFortsatte)
	{
		Maskin->Start(bFastFro ? static_cast<uint64_t>(Fro) : FPlatformTime::Cycles64(), FParse::Param(FCommandLine::Get(), TEXT("HoppOver")));
	}
}

void ASkjerm::Lagre() const
{
	if (!Maskin) return;
	const std::vector<uint8_t> Data = Maskin->M.Lagre();
	if (!FFileHelper::SaveArrayToFile(TArrayView<const uint8>(Data.data(), static_cast<int32>(Data.size())), *Lagringsfil()))
	{
		UE_LOG(LogTemp, Error, TEXT("Klarte ikke å lagre til %s"), *Lagringsfil());
	}
}

void ASkjerm::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Maskin || !Bilde) return;

	Maskin->Oppdater(FMath::Min(DeltaSeconds, 0.1f));
	for (const kjerne::ELyd Lyd : Maskin->Lyder) SpillLyd(static_cast<int32>(Lyd));
	Maskin->Lyder.clear();
	if (Maskin->OnskerLagring) { Maskin->OnskerLagring = false; Lagre(); }
	if (Maskin->OnskerAvslutning) { Maskin->OnskerAvslutning = false; UGameplayStatics::GetPlayerController(this, 0)->ConsoleCommand(TEXT("quit")); }

	// Kopien eies av tegnetråden til den er lastet opp.
	const std::vector<uint32_t>& P = Maskin->L.Punkter();
	const SIZE_T Bytes = P.size() * sizeof(uint32_t);
	uint8* Kopi = static_cast<uint8*>(FMemory::Malloc(Bytes));
	FMemory::Memcpy(Kopi, P.data(), Bytes);
	FUpdateTextureRegion2D* Omraade = new FUpdateTextureRegion2D(0, 0, 0, 0, kjerne::SkjermB, kjerne::SkjermH);
	Bilde->UpdateTextureRegions(0, 1, Omraade, kjerne::SkjermB * 4, 4, Kopi, [](uint8* Data, const FUpdateTextureRegion2D* R)
	{
		FMemory::Free(Data);
		delete R;
	});

	// Rommet får fargen som er på skjermen akkurat nå.
	uint64 R = 0, G = 0, B = 0, N = 0;
	for (size_t I = 0; I < P.size(); I += 997) { R += (P[I] >> 16) & 255; G += (P[I] >> 8) & 255; B += P[I] & 255; ++N; }
	const FLinearColor Snitt = FLinearColor(FColor(static_cast<uint8>(R / N), static_cast<uint8>(G / N), static_cast<uint8>(B / N)));
	const float Styrke = FMath::Max3(Snitt.R, Snitt.G, Snitt.B);
	Skjermlys->SetLightColor(Styrke > 0.001f ? Snitt / Styrke : FLinearColor::White);
	Skjermlys->SetIntensity(22.0f * Styrke * Lysstyrke);
	if (Materiale) Materiale->SetScalarParameterValue(TEXT("Lysstyrke"), Lysstyrke);
}

void ASkjerm::SpillLyd(int32 Lyd)
{
	static const TCHAR* Navn[] = {TEXT("Klikk"), TEXT("Kjop"), TEXT("Salg"), TEXT("Beskjed"), TEXT("Feil"), TEXT("Epost"), TEXT("Oppstart")};
	const FString Sti = FString::Printf(TEXT("/Game/Lyder/S_%s.S_%s"), Navn[Lyd], Navn[Lyd]);
	USoundBase* S = LoadObject<USoundBase>(nullptr, *Sti);
	const UAudioComponent* Spilles = S ? UGameplayStatics::SpawnSoundAtLocation(this, S, GetActorLocation()) : nullptr;
	if (!S) UE_LOG(LogTemp, Error, TEXT("Fant ikke lyden %s"), *Sti);
	UE_LOG(LogTemp, Verbose, TEXT("LYD %s: %.2f s, %s"), Navn[Lyd], S ? S->GetDuration() : 0.0f, Spilles && Spilles->IsPlaying() ? TEXT("spilles") : TEXT("spilles IKKE"));
}

FVector ASkjerm::PunktIRommet(const FIntPoint& Punkt) const
{
	const double X = ((Punkt.X + 0.5) / kjerne::SkjermB - 0.5) * GlassB;
	const double Z = (0.5 - (Punkt.Y + 0.5) / kjerne::SkjermH) * GlassH;
	return GetActorTransform().TransformPosition(FVector(X, Bulning(X, Z), Z));
}

bool ASkjerm::FinnPunkt(const FVector& Start, const FVector& Retning, FIntPoint& Ut) const
{
	const FVector S = GetActorTransform().InverseTransformPosition(Start);
	const FVector D = GetActorTransform().InverseTransformVector(Retning);
	if (FMath::Abs(D.Y) < 1e-6) return false;

	// Start på flaten midt i glasset og følg bulen inn til strålen treffer.
	double T = (Bule * 0.5 - S.Y) / D.Y;
	for (int32 I = 0; I < 8; ++I) T = (Bulning(S.X + D.X * T, S.Z + D.Z * T) - S.Y) / D.Y;
	if (T <= 0) return false;
	const double U = (S.X + D.X * T) / GlassB + 0.5;
	const double V = 0.5 - (S.Z + D.Z * T) / GlassH;
	Ut = FIntPoint(FMath::FloorToInt32(U * kjerne::SkjermB), FMath::FloorToInt32(V * kjerne::SkjermH));
	return U >= 0 && V >= 0 && U < 1 && V < 1;
}
