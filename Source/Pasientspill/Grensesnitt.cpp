#include "Grensesnitt.h"

#include "Framework/Application/SlateApplication.h"
#include "Framework/Text/SlateHyperlinkRun.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Text/STextBlock.h"

#include "Kjerne/Fagord.h"
#include "Spill.h"

namespace
{
constexpr float Tegnehoyde = 1080.0f;
constexpr float MinsteBredde = 1800.0f;
constexpr float StorsteBredde = 2240.0f; // på svært brede skjermer samles panelene mot midten
constexpr float Linjehoyde = 1.12f;

/** Teksten til en tast, slik den står på knappen. */
FString Tastenavn(const FKey& Tast)
{
	if (Tast == EKeys::Escape) return TEXT("Esc");
	if (Tast == EKeys::Enter) return TEXT("Enter");
	static const FKey Tall[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
	for (int32 I = 0; I < 10; ++I) if (Tast == Tall[I]) return FString::FromInt(I);
	return Tast.ToString();
}

FString Skjermet(const FString& S)
{
	return S.Replace(TEXT("&"), TEXT("&amp;")).Replace(TEXT("<"), TEXT("&lt;")).Replace(TEXT(">"), TEXT("&gt;"));
}
}

void SGrensesnitt::Construct(const FArguments& InArgs)
{
	Spill = InArgs._Spill;
	SetVisibility(EVisibility::SelfHitTestInvisible);
	ChildSlot
	[
		SNew(SDPIScaler)
		.Visibility(EVisibility::SelfHitTestInvisible)
		.DPIScale_Lambda([this] { return Skala(); })
		[
			SAssignNew(Lerret, SBox)
			.Visibility(EVisibility::SelfHitTestInvisible)
		]
	];
	Bygg();
}

float SGrensesnitt::Skala() const
{
	// Regnes fra plassen vi har fått, så det spiller ingen rolle om noe utenfor også skalerer
	const FVector2D Plass = GetTickSpaceGeometry().GetLocalSize();
	return Plass.X > 1.0 && Plass.Y > 1.0 ? static_cast<float>(FMath::Min(Plass.Y / Tegnehoyde, Plass.X / MinsteBredde)) : 1.0f;
}

FOptionalSize SGrensesnitt::Lerretsbredde() const
{
	const FVector2D Plass = GetTickSpaceGeometry().GetLocalSize();
	return FOptionalSize(FMath::Clamp(static_cast<float>(Plass.X) / Skala(), MinsteBredde, StorsteBredde));
}

void SGrensesnitt::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (ByggetVersjon != Spill->Versjon) Bygg();
}

void SGrensesnitt::Bygg()
{
	ByggetVersjon = Spill->Versjon;
	Taster.Reset();
	Knapper.Reset();
	SisteRull.Reset();
	const float NySkala = 1.0f + 0.12f * static_cast<float>(Spill->Fremgang.Tekststorrelse);
	if (NySkala != Tekstskala)
	{
		Tekstskala = NySkala;
		Fagstiler.Reset();
	}

	const TSharedRef<SOverlay> Lag = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);
	Lag->AddSlot()[Innhold()];
	if (Spill->Overlegg != EOverlegg::Ingen)
	{
		// Et vindu over skjermen tar over alle tastene
		Taster.Reset();
		Lag->AddSlot()[Overlegget()];
	}
	Lerret->SetContent(Lag);

	// En knapp som ble borte kan ha hatt tastaturet
	if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetAllUserFocusToGameViewport();
}

bool SGrensesnitt::Trykk(FKey Tast)
{
	static const FKey Tall[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
	static const FKey Numerisk[] = {EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine};
	for (int32 I = 0; I < 10; ++I) if (Tast == Numerisk[I]) Tast = Tall[I];

	if (Tast == EKeys::SpaceBar && Spill->Skriver()) { Spill->VisHeleReplikken(); return true; }
	if (Tast == EKeys::PageDown || Tast == EKeys::PageUp)
	{
		if (const TSharedPtr<SScrollBox> Liste = SisteRull.Pin()) Liste->SetScrollOffset(FMath::Max(0.0f, Liste->GetScrollOffset() + (Tast == EKeys::PageDown ? 300.0f : -300.0f)));
		return true;
	}
	if (ByggetVersjon != Spill->Versjon) return false; // skjermen er på vei til å bli en annen
	const FHandling* Funnet = Taster.Find(Tast);
	if (!Funnet) return false;
	const FHandling Handling = *Funnet;
	Handling();
	return true;
}

bool SGrensesnitt::RullTil(const FString& Navn)
{
	const FNavngitt* N = Knapper.Find(Navn);
	const TSharedPtr<SWidget> Knappen = N ? N->Knapp.Pin() : TSharedPtr<SWidget>();
	if (!Knappen) return false;
	if (const TSharedPtr<SScrollBox> Liste = N->Rull.Pin()) Liste->ScrollDescendantIntoView(Knappen, false);
	return true;
}

bool SGrensesnitt::FinnMidten(const FString& Navn, FVector2D& Ut) const
{
	const FNavngitt* N = Knapper.Find(Navn);
	const TSharedPtr<SWidget> Knappen = N ? N->Knapp.Pin() : TSharedPtr<SWidget>();
	if (!Knappen) return false;
	const FGeometry G = Knappen->GetTickSpaceGeometry();
	const FVector2D Midten = G.GetAbsolutePositionAtCoordinates(FVector2D(0.5, 0.5));
	const FVector2D Storrelse = G.GetLocalSize();
	Ut = Midten;
	return Storrelse.X > 1.0;
}

// ---------------------------------------------------------------- byggeklosser

SGrensesnitt::FWidget SGrensesnitt::Tekst(const FString& Ord, float Punkter, const FLinearColor& Farge, float Bredde, ESkrift Skrift) const
{
	return SNew(STextBlock)
		.Text(FText::FromString(Ord))
		.Font(FStil::Hent().Skrift(Skrift, Punkter * Tekstskala))
		.ColorAndOpacity(FSlateColor(Farge))
		.LineHeightPercentage(Linjehoyde)
		.WrapTextAt(Bredde);
}

SGrensesnitt::FWidget SGrensesnitt::Overskrift(const FString& Ord, float Bredde, float Punkter) const
{
	return Tekst(Ord, Punkter, FStil::Hent().Blekk, Bredde, ESkrift::Halvfet);
}

SGrensesnitt::FWidget SGrensesnitt::Fagtekst(const std::string& Ord, float Punkter, float Bredde)
{
	const FStil& S = FStil::Hent();
	TSharedPtr<FFagstil>& Stil = Fagstiler.FindOrAdd(FString::SanitizeFloat(Punkter));
	if (!Stil)
	{
		Stil = MakeShared<FFagstil>();
		Stil->Vanlig.SetFont(S.Skrift(ESkrift::Vanlig, Punkter * Tekstskala)).SetColorAndOpacity(FSlateColor(S.Blekk));
		FTextBlockStyle Lenketekst = Stil->Vanlig;
		Lenketekst.SetColorAndOpacity(FSlateColor(S.Gronn));
		FHyperlinkStyle Lenke = FCoreStyle::Get().GetWidgetStyle<FHyperlinkStyle>(TEXT("Hyperlink"));
		Lenke.SetTextStyle(Lenketekst);
		Stil->Sett.Set(FName(TEXT("Hyperlink")), Lenke);
	}

	FString Merket;
	for (const kjerne::Bit& B : kjerne::MerkFagord(Ord, Spill->Ordliste))
	{
		const FString Del = Skjermet(Str(B.Tekst));
		Merket += B.Ord < 0 ? Del : FString::Printf(TEXT("<a id=\"ord\" nr=\"%d\">%s</>"), B.Ord, *Del);
	}
	return SNew(SRichTextBlock)
		.Text(FText::FromString(Merket))
		.TextStyle(&Stil->Vanlig)
		.DecoratorStyleSet(&Stil->Sett)
		.LineHeightPercentage(Linjehoyde)
		.WrapTextAt(Bredde)
		+ SRichTextBlock::HyperlinkDecorator(TEXT("ord"), FSlateHyperlinkRun::FOnClick::CreateLambda([this](const FSlateHyperlinkRun::FMetadata& Data)
		{
			if (const FString* Nr = Data.Find(TEXT("nr"))) Spill->VisOrd(FCString::Atoi(**Nr));
		}));
}

SGrensesnitt::FWidget SGrensesnitt::Boks(const FWidget& Del, const FSlateBrush& Flate, const FMargin& Luft) const
{
	return SNew(SBorder).BorderImage(&Flate).Padding(Luft)[Del];
}

SGrensesnitt::FWidget SGrensesnitt::Panel(const FWidget& Del, float Bredde, const FMargin& Luft) const
{
	const FStil& S = FStil::Hent();
	const TSharedRef<SOverlay> Lag = SNew(SOverlay);
	// Skyggen er noen svake flater som vokser utover og litt ned
	for (const float Ut : {24.0f, 17.0f, 11.0f, 6.0f, 2.0f})
	{
		Lag->AddSlot().Padding(FMargin(-Ut, 8.0f - Ut, -Ut, -8.0f - Ut))[SNew(SImage).Image(&S.Skygge).Visibility(EVisibility::HitTestInvisible)];
	}
	Lag->AddSlot()[Boks(Del, S.Papirflate, Luft)];
	return SNew(SBox).WidthOverride(Bredde)[Lag];
}

SGrensesnitt::FWidget SGrensesnitt::Strek(const FSlateBrush& Farge) const
{
	return SNew(SBox).HeightOverride(1.0f)[SNew(SImage).Image(&Farge)];
}

SGrensesnitt::FWidget SGrensesnitt::Tastemerke(const FString& Ord, bool bPaaMork) const
{
	const FStil& S = FStil::Hent();
	return SNew(SBox).MinDesiredWidth(30.0f).HeightOverride(30.0f)
	[
		SNew(SBorder).BorderImage(bPaaMork ? &S.TastPaaMork : &S.Tast).Padding(FMargin(8, 0)).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(FText::FromString(Ord)).Font(S.Skrift(ESkrift::Halvfet, 16)).ColorAndOpacity(FSlateColor(bPaaMork ? S.PaaMork : S.Dempet))
		]
	];
}

SGrensesnitt::FWidget SGrensesnitt::Rull(const FString& Navn, const FWidget& Del, float Hoyde)
{
	const TSharedRef<SScrollBox> Liste = SNew(SScrollBox)
		.ScrollBarStyle(&FStil::Hent().Rullefelt)
		.ScrollBarThickness(FVector2D(6.0, 6.0))
		.OnUserScrolled_Lambda([this, Navn](float Sted) { Rulling.Add(Navn, Sted); });
	Liste->AddSlot().Padding(FMargin(0, 0, 8, 0))[Del];
	Liste->SetScrollOffset(Rulling.FindRef(Navn));

	// Knappene ble laget før listen, så de som ligger inni får vite om den her
	for (TPair<FString, FNavngitt>& K : Knapper)
	{
		const TSharedPtr<SWidget> Knappen = K.Value.Knapp.Pin();
		for (TSharedPtr<SWidget> Over = Knappen; Over && !K.Value.Rull.IsValid(); Over = Over->GetParentWidget())
		{
			if (Over == Del) K.Value.Rull = Liste;
		}
	}
	SisteRull = Liste;
	return SNew(SBox).MaxDesiredHeight(Hoyde)[Liste];
}

SGrensesnitt::FWidget SGrensesnitt::Knapp(const FString& Navn, const FWidget& Del, EKnapp Type, FHandling Handling, FKey Hurtig, const FMargin& Luft)
{
	const TSharedRef<SButton> Ny = SNew(SButton)
		.ButtonStyle(&FStil::Hent().Knapp(Type))
		.ContentPadding(Luft)
		.IsFocusable(false)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Center)
		.OnClicked_Lambda([this, Handling]
		{
			if (ByggetVersjon == Spill->Versjon) Handling(); // ellers er skjermen på vei til å bli en annen
			return FReply::Handled();
		})
		[
			Del
		];
	Knapper.Add(Navn, FNavngitt{Ny, {}});
	if (Hurtig.IsValid()) Taster.Add(Hurtig, Handling);
	return Ny;
}

SGrensesnitt::FWidget SGrensesnitt::Valgknapp(const FString& Navn, const FString& Ord, float Bredde, EKnapp Type, FHandling Handling, FKey Hurtig, const FString& Merke)
{
	const FStil& S = FStil::Hent();
	const bool bPaaMork = Type == EKnapp::Hoved || Type == EKnapp::Mork;
	const float Tekstbredde = Bredde - 32.0f - (Hurtig.IsValid() ? 46.0f : 0.0f);
	const TSharedRef<SVerticalBox> Tekster = SNew(SVerticalBox);
	Legg(Tekster, Tekst(Ord, 20, S.Knappetekst(Type), Tekstbredde));
	if (!Merke.IsEmpty()) Legg(Tekster, Tekst(Merke, 17, bPaaMork ? S.DempetPaaMork : S.Dempet, Tekstbredde), 2);

	const TSharedRef<SHorizontalBox> Rad = SNew(SHorizontalBox);
	if (Hurtig.IsValid()) Rad->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 16, 0))[Tastemerke(Tastenavn(Hurtig), bPaaMork)];
	Rad->AddSlot().VAlign(VAlign_Center)[Tekster];
	return SNew(SBox).WidthOverride(Bredde)[Knapp(Navn, Rad, Type, MoveTemp(Handling), Hurtig)];
}

SGrensesnitt::FWidget SGrensesnitt::Rutenett(const TArray<FWidget>& Deler, int32 Kolonner, float Bredde) const
{
	constexpr float Mellom = 10.0f;
	const float Del = (Bredde - Mellom * static_cast<float>(Kolonner - 1)) / static_cast<float>(Kolonner);
	const TSharedRef<SVerticalBox> Rader = SNew(SVerticalBox);
	for (int32 I = 0; I < Deler.Num(); I += Kolonner)
	{
		const TSharedRef<SHorizontalBox> Rad = SNew(SHorizontalBox);
		for (int32 J = I; J < FMath::Min(I + Kolonner, Deler.Num()); ++J)
		{
			Rad->AddSlot().AutoWidth().Padding(FMargin(J > I ? Mellom : 0.0f, 0, 0, 0))[SNew(SBox).WidthOverride(Del)[Deler[J]]];
		}
		Legg(Rader, Rad, I > 0 ? Mellom : 0.0f);
	}
	return Rader;
}

void SGrensesnitt::Legg(const TSharedRef<SVerticalBox>& I, const FWidget& Del, float Over)
{
	I->AddSlot().AutoHeight().Padding(FMargin(0, Over, 0, 0))[Del];
}

SGrensesnitt::FWidget SGrensesnitt::Rekke(const TArray<FWidget>& Deler, float Mellom)
{
	const TSharedRef<SHorizontalBox> Rad = SNew(SHorizontalBox);
	for (int32 I = 0; I < Deler.Num(); ++I)
	{
		Rad->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(I > 0 ? Mellom : 0.0f, 0, 0, 0))[Deler[I]];
	}
	return Rad;
}
