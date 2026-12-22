#include "Spiller.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

#include "Grensesnitt.h"
#include "Lokalet.h"
#include "Lyd.h"
#include "Tekst.h"

using kasino::EFase;
using kasino::EHendelse;
using kasino::EPlassfeil;
using kasino::ETing;

namespace
{
const FLinearColor Gront(0.30f, 1.0f, 0.50f), Rodt(1.0f, 0.22f, 0.20f), Gyllen(1.0f, 0.72f, 0.20f), Blaatt(0.35f, 0.75f, 1.0f);
}

AKasinoModus::AKasinoModus()
{
	PlayerControllerClass = ASpiller::StaticClass();
	DefaultPawnClass = nullptr;
}

ASpiller::ASpiller()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	bAutoManageActiveCameraTarget = false;
	PrimaryActorTick.bCanEverTick = true;
	Lyd = CreateDefaultSubobject<ULyd>(TEXT("Lyd"));
}

void ASpiller::BeginPlay()
{
	Super::BeginPlay();
	bTest = FParse::Param(FCommandLine::Get(), TEXT("Selvtest"));
	Lagringsfil = FPaths::ProjectSavedDir() / (bTest ? TEXT("Selvtest.txt") : TEXT("Kasino.txt"));

	Spill = kasino::Spill(static_cast<uint32>(FDateTime::Now().GetTicks()));
	FString Lagret;
	if (!bTest && FFileHelper::LoadFileToString(Lagret, *Lagringsfil) && Spill.Last(TCHAR_TO_UTF8(*Lagret)) && (Spill.Kveld > 1 || !Spill.Tingene.empty())) Vindu = EVindu::Ingen;
	VistKasse = Spill.Kasse;

	Lokalet = GetWorld()->SpawnActor<ALokalet>();
	Lokalet->Start();
	Lyd->Start();
	Kamera = GetWorld()->SpawnActor<ACameraActor>();
	Kamera->GetCameraComponent()->SetConstraintAspectRatio(false);
	SetViewTarget(Kamera);

	if (UGameViewportClient* Visning = GetWorld()->GetGameViewport())
	{
		SAssignNew(Grensesnitt, SGrensesnitt).Spiller(this);
		Visning->AddViewportWidgetContent(Grensesnitt.ToSharedRef(), 10);
	}
	FInputModeGameAndUI Modus;
	Modus.SetHideCursorDuringCapture(false);
	Modus.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Modus);

	Lokalet->Vis(Spill, 0.0f, 0.0f);
	OppdaterKamera(0.0f, true);
	if (bTest) LagTest();
}

void ASpiller::EndPlay(const EEndPlayReason::Type Grunn)
{
	if (Grensesnitt)
	{
		if (UGameViewportClient* Visning = GetWorld()->GetGameViewport()) Visning->RemoveViewportWidgetContent(Grensesnitt.ToSharedRef());
		Grensesnitt.Reset();
	}
	Super::EndPlay(Grunn);
}

void ASpiller::Lagre() const
{
	if (Spill.Fase == EFase::Planlegg) FFileHelper::SaveStringToFile(FString(UTF8_TO_TCHAR(Spill.Lagre().c_str())), *Lagringsfil);
}

void ASpiller::Si(const FString& Ord)
{
	Beskjed = Ord;
	Beskjedtid = 4.5f;
}

// ---------------------------------------------------------------- valgene

void ASpiller::VelgBygg(int32 Type)
{
	if (Spill.Fase != EFase::Planlegg || Vindu != EVindu::Ingen) return;
	const bool bSamme = Bygger == Type;
	Avbryt();
	Valgt = 0;
	if (bSamme) return;
	const int32 Pris = kasino::Data(static_cast<ETing>(Type)).Pris;
	if (Spill.Kasse < Pris)
	{
		Si(FString::Printf(tekst::ForLite, *tekst::Kr(Pris)));
		Lyd->Spill(ELyd::Feil);
		return;
	}
	Bygger = Type;
	Lyd->Spill(ELyd::Klikk);
}

void ASpiller::StartFlytting()
{
	const kasino::Ting* T = Spill.Finn(Valgt);
	if (!T || Spill.Fase != EFase::Planlegg) return;
	Bygger = static_cast<int32>(T->Type);
	Flytter = Valgt;
	Valgt = 0;
	Lyd->Spill(ELyd::Klikk);
}

void ASpiller::Avbryt()
{
	Bygger = -1;
	Flytter = 0;
}

void ASpiller::Selg()
{
	if (!Spill.Selg(Valgt)) return;
	Valgt = 0;
	Lyd->Spill(ELyd::Kjop);
	Lagre();
}

void ASpiller::Reklame()
{
	const bool bOk = Spill.KjopReklame();
	if (!bOk && !Spill.Reklame) Si(FString::Printf(tekst::ForLite, *tekst::Kr(Spill.Reklamepris())));
	Lyd->Spill(bOk ? ELyd::Kjop : ELyd::Feil);
	Lagre();
}

void ASpiller::Utvid()
{
	Avbryt();
	Valgt = 0;
	if (Spill.Niva + 1 < kasino::AntallLokaler)
	{
		const bool bOk = Spill.Utvid();
		if (!bOk) Si(FString::Printf(tekst::ForLite, *tekst::Kr(kasino::Lokaldata(Spill.Niva + 1).Pris)));
		Lyd->Spill(bOk ? ELyd::Storgevinst : ELyd::Feil);
		if (bOk) Zoom = 1.0f;
	}
	else if (!Spill.EierBygget)
	{
		const bool bOk = Spill.KjopBygget();
		if (bOk) Vindu = EVindu::Seier;
		else Si(FString::Printf(tekst::ForLite, *tekst::Kr(kasino::Byggpris)));
		Lyd->Spill(bOk ? ELyd::Storgevinst : ELyd::Feil);
	}
	Lagre();
}

void ASpiller::Aapne()
{
	Avbryt();
	Valgt = 0;
	Lagre();
	if (!Spill.Aapne()) { Si(tekst::TrengerSpill); return; }
	bPause = false;
	Lyd->Spill(ELyd::Dor);
}

void ASpiller::Neste()
{
	Spill.NesteKveld();
	Lyd->Spill(ELyd::Klikk);
	Lagre();
}

void ASpiller::ProvIgjen()
{
	if (Spill.ProvIgjen()) VistKasse = Spill.Kasse;
	Svevende.Reset();
	Lagre();
}

void ASpiller::NyttSpill()
{
	Spill = kasino::Spill(static_cast<uint32>(FDateTime::Now().GetTicks()));
	Avbryt();
	Valgt = 0;
	Svevende.Reset();
	VistKasse = Spill.Kasse;
	Zoom = 1.0f;
	Vindu = EVindu::Velkommen;
	Lagre();
}

void ASpiller::Lukk()
{
	Vindu = EVindu::Ingen;
	Lyd->Spill(ELyd::Klikk);
}

void ASpiller::Avslutt()
{
	Lagre();
	ConsoleCommand(TEXT("quit"));
}

void ASpiller::SettFordel(int32 Type, int32 Prosent)
{
	if (Spill.Fase == EFase::Planlegg) Spill.Fordel[static_cast<size_t>(Type)] = FMath::Clamp(Prosent, kasino::MinFordel, kasino::MaksFordel);
}

void ASpiller::ByttLyd() { Lyd->bStille = !Lyd->bStille; }
bool ASpiller::LydAv() const { return Lyd->bStille; }

// ---------------------------------------------------------------- mus og taster

bool ASpiller::RuteUnderMus(kasino::Rute& Ut) const
{
	if (bTest && Testrute.X >= 0) { Ut = Testrute; return true; }
	float X, Y;
	FVector Fra, Vei;
	if (!GetMousePosition(X, Y) || !DeprojectScreenPositionToWorld(X, Y, Fra, Vei) || Vei.Z > -0.01) return false;
	// Sikter litt over gulvet, der det meste av tingene er
	const FVector P = Fra + Vei * ((15.0 - Fra.Z) / Vei.Z);
	Ut.X = FMath::RoundToInt32(P.Y / ALokalet::Rutemaal);
	Ut.Y = FMath::RoundToInt32(-P.X / ALokalet::Rutemaal);
	const kasino::Lokale& L = kasino::Lokaldata(Spill.Niva);
	return Ut.X >= 0 && Ut.Y >= 0 && Ut.X < L.B && Ut.Y < L.H;
}

void ASpiller::KlikkGulv()
{
	kasino::Rute R;
	if (Spill.Fase != EFase::Planlegg || Vindu != EVindu::Ingen) return;
	if (!RuteUnderMus(R)) { Valgt = 0; return; }
	if (Bygger < 0)
	{
		const kasino::Ting* T = Spill.PaaRute(R);
		// Tingene er høye, så et klikk på toppen treffer ofte ruten bak
		if (!T) T = Spill.PaaRute({R.X, R.Y + 1});
		Valgt = T ? T->Id : 0;
		if (T) Lyd->Spill(ELyd::Klikk);
		return;
	}
	const ETing Type = static_cast<ETing>(Bygger);
	const EPlassfeil Feil = Spill.KanStaa(Type, R, Flytter);
	const bool bOk = Flytter ? Spill.Flytt(Flytter, R) : Spill.Kjop(Type, R);
	Lyd->Spill(bOk ? ELyd::Kjop : ELyd::Feil);
	if (!bOk)
	{
		Si(Feil == EPlassfeil::Raad ? tekst::IkkeRaad : Feil == EPlassfeil::Stenger ? tekst::Stenger : tekst::IkkePlass);
		return;
	}
	// Man kan sette ned flere på rad så lenge man har råd
	if (Flytter || Spill.Kasse < kasino::Data(Type).Pris) Avbryt();
	Lagre();
}

bool ASpiller::InputKey(const FInputKeyEventArgs& Params)
{
	if (Params.Event == IE_Pressed)
	{
		const FKey& T = Params.Key;
		static const FKey Tall[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
		for (int32 I = 0; I < 4; ++I) if (T == Tall[I])
		{
			if (Spill.Fase == EFase::Aapent) { if (I < 3) { Fart = 1 << I; bPause = false; } }
			else VelgBygg(I);
			return true;
		}
		if (T == EKeys::LeftMouseButton) { KlikkGulv(); return true; }
		if (T == EKeys::RightMouseButton) { Avbryt(); Valgt = 0; return true; }
		if (T == EKeys::SpaceBar && Spill.Fase == EFase::Aapent && Vindu == EVindu::Ingen) { bPause = !bPause; return true; }
		if (T == EKeys::MouseScrollUp) { Zoom = FMath::Max(0.55f, Zoom * 0.9f); return true; }
		if (T == EKeys::MouseScrollDown) { Zoom = FMath::Min(1.0f, Zoom / 0.9f); return true; }
		if (T == EKeys::M) { ByttLyd(); return true; }
		if (T == EKeys::Enter && Vindu == EVindu::Velkommen) { Lukk(); return true; }
		if (T == EKeys::Escape)
		{
			if (Bygger >= 0 || Valgt) { Avbryt(); Valgt = 0; }
			else if (Vindu != EVindu::Ingen) Lukk();
			else Vindu = EVindu::Meny;
			return true;
		}
	}
	return Super::InputKey(Params);
}

// ---------------------------------------------------------------- hvert bilde

void ASpiller::OppdaterKamera(float DeltaTime, bool bStraks)
{
	FVector2D Skjerm(1920.0, 1080.0);
	if (const UGameViewportClient* V = GetWorld()->GetGameViewport()) V->GetViewportSize(Skjerm);
	if (Skjerm.X < 10.0 || Skjerm.Y < 10.0) return;
	const double Bredde = Skjerm.X / Skjerm.Y;
	const FRotator Vei(-47.0, 0.0, 0.0);
	const double Hoyde = FMath::Tan(FMath::DegreesToRadians(14.0)); // halve synsvinkelen i høyden
	const FVector Frem = Vei.RotateVector(FVector::ForwardVector), Hoyre = Vei.RotateVector(FVector::RightVector), Opp = Vei.RotateVector(FVector::UpVector);

	// Den delen av skjermen som ikke dekkes av paneler, fra -1 til 1
	const double Panel = 2.0 * (Grensesnitt ? Grensesnitt->Hoyrepanel() : 0.0) / Skjerm.X;
	const double Venstre = -0.97, Kant = 1.0 - Panel - 0.02, Topp = 0.80, Bunn = -0.62;

	// Finner avstanden der hele lokalet akkurat får plass
	const kasino::Lokale& L = kasino::Lokaldata(Spill.Niva);
	TArray<FVector> Hjorner;
	for (const double X : {-0.8, L.B - 0.4}) for (const double Y : {-0.6, L.H - 0.4}) for (const double Z : {0.0, 260.0})
	{
		if (Z > 0.0 && Y > 0.0 && X > 0.0) continue;
		Hjorner.Add(ALokalet::Punkt(X, Y, Z));
	}
	FVector Sted = ALokalet::Punkt(L.B * 0.5, L.H * 0.5) - Frem * 3000.0;
	for (int32 I = 0; I < 24; ++I)
	{
		FVector2D Min(1e9, 1e9), Maks(-1e9, -1e9);
		double Dybde = 0.0;
		for (const FVector& H : Hjorner)
		{
			const FVector D = H - Sted;
			const double Z = FMath::Max(100.0, D.Dot(Frem));
			const FVector2D P(D.Dot(Hoyre) / Z / (Hoyde * Bredde), D.Dot(Opp) / Z / Hoyde);
			Min = FVector2D::Min(Min, P);
			Maks = FVector2D::Max(Maks, P);
			Dybde += Z / Hjorner.Num();
		}
		const double Skala = FMath::Max((Maks.X - Min.X) / (Kant - Venstre), (Maks.Y - Min.Y) / (Topp - Bunn));
		Sted += Hoyre * ((Min.X + Maks.X - Venstre - Kant) * 0.5 * Dybde * Hoyde * Bredde);
		Sted += Opp * ((Min.Y + Maks.Y - Topp - Bunn) * 0.5 * Dybde * Hoyde);
		Sted -= Frem * (Dybde * (Skala - 1.0) * 0.8);
	}

	Vistzoom = bStraks ? Zoom : FMath::FInterpTo(Vistzoom, Zoom, DeltaTime, 8.0f);
	// Zoomer inn mot midten av lokalet
	const FVector Midt = ALokalet::Punkt(L.B * 0.5 - 0.5, L.H * 0.5 - 0.5);
	const FVector Maal = FMath::Lerp(Midt, Sted, static_cast<double>(Vistzoom));
	KameraSted = bStraks || KameraSted.IsZero() ? Maal : FMath::VInterpTo(KameraSted, Maal, DeltaTime, 6.0f);
	Kamera->SetActorLocationAndRotation(KameraSted, Vei);
	Kamera->GetCameraComponent()->SetFieldOfView(static_cast<float>(FMath::RadiansToDegrees(2.0 * FMath::Atan(Hoyde * Bredde))));
}

void ASpiller::TaImotHendelser()
{
	const auto Sveve = [this](const kasino::Hendelse& H, const FString& Ord, const FLinearColor& Farge, float Storrelse)
	{
		if (Svevende.Num() > 60) Svevende.RemoveAt(0);
		Svevende.Add({ALokalet::Punkt(H.X, H.Y, 165.0), Ord, Farge, Storrelse, 0.0f});
	};
	for (const kasino::Hendelse& H : Spill.Hendelser)
	{
		Lokalet->Hendelse(H);
		switch (H.Type)
		{
		case EHendelse::Innsats:
			if (H.Belop > 0) Sveve(H, FString::Printf(TEXT("+%d"), H.Belop), Gront, 17.0f);
			Lyd->Spill(ELyd::Mynt, 0.5f);
			break;
		case EHendelse::Gevinst:
			Sveve(H, FString::Printf(TEXT("−%d"), H.Belop), Rodt, 17.0f);
			Lyd->Spill(ELyd::Gevinst, 0.4f);
			break;
		case EHendelse::Storgevinst:
			Sveve(H, FString::Printf(TEXT("−%d"), H.Belop), Rodt, 32.0f);
			Si(FString::Printf(tekst::StorGevinst, *tekst::Kr(H.Belop)));
			Lyd->Spill(ELyd::Storgevinst);
			break;
		case EHendelse::Bar:
			Sveve(H, FString::Printf(TEXT("+%d"), H.Belop), Blaatt, 15.0f);
			break;
		case EHendelse::Sur:
			Sveve(H, TEXT(":("), Gyllen, 20.0f);
			break;
		case EHendelse::Avvist:
			Sveve(H, TEXT("?"), Gyllen, 24.0f);
			break;
		case EHendelse::Laan:
			Si(FString::Printf(tekst::Laanet, *tekst::Kr(H.Belop)));
			Beskjedtid = 9.0f;
			Lyd->Spill(ELyd::Feil);
			break;
		case EHendelse::Stengt:
			Lyd->Spill(ELyd::Dor);
			break;
		case EHendelse::Konkurs:
			Lyd->Spill(ELyd::Feil);
			break;
		}
	}
	Spill.Hendelser.clear();
}

void ASpiller::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!Lokalet) return;
	// Et hakk i maskinen skal ikke hoppe over deler av kvelden
	const float Steg = FMath::Min(DeltaTime, 0.1f);
	Alder += Steg;
	const bool bGaar = Spill.Fase == EFase::Aapent && !bPause && Vindu == EVindu::Ingen;
	const float Spilltid = bGaar ? Steg * static_cast<float>(Fart) : 0.0f;
	if (bGaar) Spill.Tikk(static_cast<double>(Spilltid));
	TaImotHendelser();

	Beskjedtid = FMath::Max(0.0f, Beskjedtid - Steg);
	VistKasse = FMath::Abs(VistKasse - Spill.Kasse) < 2.0 ? Spill.Kasse : FMath::FInterpTo(VistKasse, static_cast<double>(Spill.Kasse), static_cast<double>(Steg), 9.0);
	for (FSvevetekst& T : Svevende) T.Alder += Steg;
	Svevende.RemoveAll([](const FSvevetekst& T) { return T.Alder > (T.Storrelse > 30.0f ? 2.6f : 1.3f); });

	// Det som er i ferd med å plasseres
	kasino::Rute R;
	const bool bPlasserer = Bygger >= 0 && Vindu == EVindu::Ingen && RuteUnderMus(R);
	const kasino::Ting* Ringeier = nullptr;
	kasino::Ting Ny;
	if (bPlasserer)
	{
		Ny.Id = Flytter ? Flytter : 100000 + Bygger + static_cast<int32>(Spill.Tingene.size()) * 10;
		Ny.Type = static_cast<ETing>(Bygger);
		Ny.Sted = R;
		Lokalet->VisMerke(R, kasino::Data(Ny.Type).Bredde, Spill.KanStaa(Ny.Type, R, Flytter) == EPlassfeil::Ingen, true);
		Lokalet->VisForslag(&Ny);
		Ringeier = &Ny;
	}
	else
	{
		Lokalet->VisForslag(nullptr);
		const kasino::Ting* T = Spill.Finn(Valgt);
		Lokalet->VisMerke(T ? T->Sted : kasino::Rute(), T ? kasino::Data(T->Type).Bredde : 0, true, false);
		Ringeier = T;
	}
	const bool bRing = Ringeier && Ringeier->Type == ETing::Bar;
	Lokalet->VisBarring(bRing, bRing ? ALokalet::Punkt(Ringeier->Sted.X + 0.5, Ringeier->Sted.Y, 2.0) : FVector::ZeroVector);

	Lokalet->Vis(Spill, Spilltid, Steg);
	OppdaterKamera(Steg, false);
	if (bTest) KjorTest(Steg);
}
