#include "Lyd.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
constexpr int32 Takt = 44100;

struct FTone { float Start, Lengde, Hz, Styrke; };

TArray<int16> LagKlipp(const TArray<FTone>& Toner, float Klang)
{
	float Slutt = 0.0f;
	for (const FTone& T : Toner) Slutt = FMath::Max(Slutt, T.Start + T.Lengde);
	TArray<int16> Ut;
	Ut.SetNumZeroed(FMath::CeilToInt32(Slutt * Takt));
	for (const FTone& T : Toner)
	{
		const int32 Fra = FMath::FloorToInt32(T.Start * Takt), Antall = FMath::FloorToInt32(T.Lengde * Takt);
		for (int32 I = 0; I < Antall && Fra + I < Ut.Num(); ++I)
		{
			const float S = static_cast<float>(I) / Takt;
			const float Kurve = FMath::Min(1.0f, S / 0.003f) * FMath::Exp(-5.0f * S / T.Lengde) * FMath::Min(1.0f, (T.Lengde - S) / 0.01f);
			const float V = UE_TWO_PI * T.Hz * S;
			// En klokke har overtoner som ikke går opp i grunntonen
			const float Y = FMath::Sin(V) + Klang * (0.5f * FMath::Sin(V * 2.76f) * FMath::Exp(-9.0f * S / T.Lengde) + 0.25f * FMath::Sin(V * 5.4f) * FMath::Exp(-16.0f * S / T.Lengde));
			Ut[Fra + I] = static_cast<int16>(FMath::Clamp(static_cast<float>(Ut[Fra + I]) + Y * Kurve * T.Styrke * 14000.0f, -32000.0f, 32000.0f));
		}
	}
	return Ut;
}
}

void ULyd::Start()
{
	Klipp.SetNum(static_cast<int32>(ELyd::Antall));
	const auto Sett = [this](ELyd L, const TArray<FTone>& T, float Klang) { Klipp[static_cast<int32>(L)] = LagKlipp(T, Klang); };
	Sett(ELyd::Klikk, {{0.0f, 0.05f, 900.0f, 0.35f}}, 0.4f);
	Sett(ELyd::Kjop, {{0.0f, 0.25f, 392.0f, 0.5f}, {0.07f, 0.45f, 784.0f, 0.5f}}, 0.6f);
	Sett(ELyd::Mynt, {{0.0f, 0.16f, 1760.0f, 0.16f}, {0.035f, 0.2f, 2349.0f, 0.14f}}, 0.8f);
	Sett(ELyd::Gevinst, {{0.0f, 0.2f, 659.0f, 0.2f}, {0.08f, 0.3f, 880.0f, 0.2f}}, 0.5f);
	Sett(ELyd::Storgevinst, {{0.0f, 0.3f, 523.0f, 0.4f}, {0.1f, 0.3f, 659.0f, 0.4f}, {0.2f, 0.3f, 784.0f, 0.4f}, {0.3f, 0.9f, 1047.0f, 0.5f}, {0.45f, 0.8f, 1319.0f, 0.35f}}, 0.7f);
	Sett(ELyd::Feil, {{0.0f, 0.16f, 196.0f, 0.5f}, {0.1f, 0.25f, 147.0f, 0.5f}}, 0.2f);
	Sett(ELyd::Dor, {{0.0f, 0.8f, 440.0f, 0.4f}, {0.18f, 1.0f, 660.0f, 0.4f}}, 0.9f);

	for (int32 I = 0; I < 6; ++I)
	{
		USoundWaveProcedural* B = NewObject<USoundWaveProcedural>(this);
		B->SetSampleRate(Takt);
		B->NumChannels = 1;
		B->Duration = INDEFINITELY_LOOPING_DURATION;
		B->SoundGroup = SOUNDGROUP_Default;
		B->bLooping = false;
		Bolger.Add(B);
		Stemmer.Add(UGameplayStatics::SpawnSound2D(this, B, 1.0f, 1.0f, 0.0f, nullptr, false, false));
		Ferdig.Add(0.0);
	}
}

void ULyd::Spill(ELyd Lyd, float Styrke)
{
	const int32 Nr = static_cast<int32>(Lyd);
	const double Naa = FPlatformTime::Seconds();
	// Mange like lyder samtidig blir bare støy
	if (bStille || !Klipp.IsValidIndex(Nr) || Naa - Sist[Nr] < 0.07) return;
	for (int32 I = 0; I < Bolger.Num(); ++I)
	{
		if (Ferdig[I] > Naa) continue;
		TArray<int16> Ut = Klipp[Nr];
		for (int16& V : Ut) V = static_cast<int16>(static_cast<float>(V) * FMath::Clamp(Styrke, 0.0f, 1.0f));
		Bolger[I]->QueueAudio(reinterpret_cast<const uint8*>(Ut.GetData()), Ut.Num() * static_cast<int32>(sizeof(int16)));
		Ferdig[I] = Naa + static_cast<double>(Ut.Num()) / Takt + 0.05;
		Sist[Nr] = Naa;
		return;
	}
}
