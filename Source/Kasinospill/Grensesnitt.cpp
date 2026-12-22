#include "Grensesnitt.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SDPIScaler.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#include "Spiller.h"
#include "Tekst.h"

using kasino::EFase;
using kasino::ETing;

namespace
{
constexpr float Panelbredde = 380.0f;
constexpr float Marg = 22.0f;

FLinearColor Farge(uint32 Rgb, float Dekning = 1.0f)
{
	return FLinearColor::FromSRGBColor(FColor(static_cast<uint8>(Rgb >> 16), static_cast<uint8>((Rgb >> 8) & 255), static_cast<uint8>(Rgb & 255))).CopyWithNewOpacity(Dekning);
}

FButtonStyle LagKnapp(uint32 Vanlig, uint32 Over, uint32 Nede, float Radius)
{
	FButtonStyle S;
	S.SetNormal(FSlateRoundedBoxBrush(Farge(Vanlig), Radius));
	S.SetHovered(FSlateRoundedBoxBrush(Farge(Over), Radius));
	S.SetPressed(FSlateRoundedBoxBrush(Farge(Nede), Radius));
	S.SetDisabled(FSlateRoundedBoxBrush(Farge(Vanlig, 0.45f), Radius));
	S.SetNormalPadding(FMargin(0));
	S.SetPressedPadding(FMargin(0));
	return S;
}

enum { StilGronn, StilMork, StilKort, StilKortValgt };

struct FStil
{
	const FLinearColor Lys = Farge(0xF7EFE2), Dempet = Farge(0xB8A6AE), Gull = Farge(0xF0BE55), Gronn = Farge(0x55D98B), Rod = Farge(0xFF6B62), Gul = Farge(0xFFC24A);
	const FSlateRoundedBoxBrush Panel{Farge(0x170C14, 0.95f), 16.0f}, Merke{Farge(0x2B1822), 10.0f}, Fyll{Farge(0xF0BE55), 4.0f}, Spor{Farge(0x43303A), 4.0f}, Melding{Farge(0x7A1230, 0.97f), 14.0f};
	const FSlateColorBrush Strek{Farge(0x43303A)}, Slor{Farge(0x080408, 0.62f)};
	const FButtonStyle Knapper[4] = {
		LagKnapp(0x1F8A54, 0x27A566, 0x176C41, 12.0f), LagKnapp(0x3A2430, 0x4C303F, 0x2A1922, 10.0f),
		LagKnapp(0x2B1822, 0x3F2532, 0x1F1118, 12.0f), LagKnapp(0x6B4A17, 0x7C571D, 0x553A10, 12.0f)};
	FSliderStyle Glider;

	FStil()
	{
		Glider.SetNormalBarImage(FSlateRoundedBoxBrush(Farge(0x5A414D), 3.0f));
		Glider.SetHoveredBarImage(FSlateRoundedBoxBrush(Farge(0x6E515F), 3.0f));
		Glider.SetDisabledBarImage(FSlateRoundedBoxBrush(Farge(0x43303A), 3.0f));
		const FSlateRoundedBoxBrush Hode(Farge(0xF0BE55), 10.0f, FLinearColor::Transparent, 0.0f, FVector2f(20.0f, 20.0f));
		Glider.SetNormalThumbImage(Hode);
		Glider.SetHoveredThumbImage(Hode);
		Glider.SetDisabledThumbImage(Hode);
		Glider.SetBarThickness(6.0f);
	}

	static const FStil& Hent()
	{
		static const FStil S;
		return S;
	}
};

FSlateFontInfo Skrift(int32 Type, float Punkter)
{
	const auto Les = [](const TCHAR* Fil) -> TSharedPtr<const FCompositeFont>
	{
		return MakeShared<FCompositeFont>(NAME_None, FPaths::ProjectContentDir() / TEXT("Skrift") / Fil, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	};
	static const TSharedPtr<const FCompositeFont> Alle[] = {Les(TEXT("Inter.ttf")), Les(TEXT("InterHalvfet.ttf")), Les(TEXT("News.ttf"))};
	return FSlateFontInfo(Alle[Type], Punkter * 0.75f); // Slate regner i 96 punkter per tomme
}

FText T(const FString& S) { return FText::FromString(S); }

/** Beløpene som svever over gjestene. */
class SSvevelag : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SSvevelag) {}
		SLATE_ARGUMENT(ASpiller*, Spiller)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Spiller = InArgs._Spiller;
		SetVisibility(EVisibility::HitTestInvisible);
		ForceVolatile(true);
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(1.0, 1.0); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Plass, const FSlateRect& Utsnitt, FSlateWindowElementList& Ut, int32 Lag, const FWidgetStyle& Stil, bool bPaa) const override
	{
		const ASpiller* S = Spiller.Get();
		const UGameViewportClient* V = S ? S->GetWorld()->GetGameViewport() : nullptr;
		if (!V) return Lag;
		FVector2D Punkter;
		V->GetViewportSize(Punkter);
		if (Punkter.X < 1.0) return Lag;
		const FVector2D Lokal = FVector2D(Plass.GetLocalSize());
		const double Forhold = Lokal.X / Punkter.X, Skala = Lokal.Y / 1080.0;
		for (const FSvevetekst& F : S->Svevende)
		{
			FVector2D P;
			if (!S->ProjectWorldLocationToScreen(F.Sted, P)) continue;
			const float Tid = F.Storrelse > 30.0f ? 2.6f : 1.3f;
			FSlateFontInfo Font = Skrift(1, F.Storrelse * static_cast<float>(Skala));
			Font.OutlineSettings = FFontOutlineSettings(FMath::Max(1, FMath::RoundToInt32(2.0 * Skala)), FLinearColor(0.02f, 0.0f, 0.01f, 0.85f));
			const double Bredde = F.Storrelse * 0.6 * F.Ord.Len() * Skala;
			const FVector2f Sted(static_cast<float>(P.X * Forhold - Bredde * 0.5), static_cast<float>(P.Y * Forhold - F.Alder * 55.0 * Skala));
			FLinearColor C = F.Farge;
			C.A = FMath::Clamp((Tid - F.Alder) * 3.0f, 0.0f, 1.0f);
			Font.OutlineSettings.OutlineColor.A *= C.A;
			FSlateDrawElement::MakeText(Ut, Lag, Plass.ToPaintGeometry(FVector2f(400.0f, 80.0f), FSlateLayoutTransform(Sted)), F.Ord, Font, ESlateDrawEffect::None, C);
		}
		return Lag + 1;
	}

private:
	TWeakObjectPtr<ASpiller> Spiller;
};
}

// ---------------------------------------------------------------- størrelse og byggeklosser

float SGrensesnitt::Skala() const
{
	const FVector2D Plass = FVector2D(GetTickSpaceGeometry().GetLocalSize());
	return Plass.X > 1.0 && Plass.Y > 1.0 ? static_cast<float>(FMath::Min(Plass.Y / 1080.0, Plass.X / 1800.0)) : 1.0f;
}

double SGrensesnitt::Hoyrepanel() const
{
	return (Panelbredde + Marg * 2.0) * Skala() * GetTickSpaceGeometry().Scale;
}

bool SGrensesnitt::FinnMidten(const FString& Navn, FVector2D& Ut) const
{
	const TWeakPtr<SWidget>* Funnet = Knapper.Find(Navn);
	const TSharedPtr<SWidget> Knappen = Funnet ? Funnet->Pin() : nullptr;
	if (!Knappen) return false;
	const FGeometry G = Knappen->GetTickSpaceGeometry();
	Ut = FVector2D(G.GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
	return G.GetLocalSize().X > 1.0f;
}

SGrensesnitt::FWidget SGrensesnitt::Tekst(const FOrd& Ord, float Punkter, const FFarge& Farge, bool bHalvfet, float Bredde, bool bSerif) const
{
	return SNew(STextBlock).Text(Ord).Font(Skrift(bSerif ? 2 : bHalvfet ? 1 : 0, Punkter)).ColorAndOpacity(Farge).WrapTextAt(Bredde).LineHeightPercentage(1.1f);
}

SGrensesnitt::FWidget SGrensesnitt::Linje(const FOrd& Venstre, const FOrd& Hoyre, const FFarge& Farge, bool bHalvfet) const
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[Tekst(Venstre, 18.0f, FStil::Hent().Lys, bHalvfet)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Tekst(Hoyre, 18.0f, Farge, true)];
}

SGrensesnitt::FWidget SGrensesnitt::Knapp(const FString& Navn, const FWidget& Innhold, int32 Stil, TFunction<void()> Handling, TAttribute<bool> Paa, const FMargin& Luft)
{
	const TSharedRef<SButton> B = SNew(SButton)
		.ButtonStyle(&FStil::Hent().Knapper[Stil])
		.ContentPadding(Luft)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.IsFocusable(false)
		.IsEnabled(Paa)
		.OnClicked_Lambda([Handling = MoveTemp(Handling)] { Handling(); return FReply::Handled(); })
		[Innhold];
	Knapper.Add(Navn, B);
	return B;
}

SGrensesnitt::FWidget SGrensesnitt::Flate(const FWidget& Innhold, const FMargin& Luft) const
{
	return SNew(SBorder).BorderImage(&FStil::Hent().Panel).Padding(Luft)[Innhold];
}

SGrensesnitt::FWidget SGrensesnitt::Skille() const
{
	return SNew(SBox).HeightOverride(1.0f)[SNew(SImage).Image(&FStil::Hent().Strek)];
}

// ---------------------------------------------------------------- skjermen

void SGrensesnitt::Construct(const FArguments& InArgs)
{
	Spiller = InArgs._Spiller;
	SetVisibility(EVisibility::SelfHitTestInvisible);
	const FStil& S = FStil::Hent();
	ASpiller* const P = Spiller.Get();
	const auto Fase = [P](EFase F) { return TAttribute<EVisibility>::CreateLambda([P, F] { return P->Spill.Fase == F ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; }); };

	ChildSlot
	[
		SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot()[SNew(SSvevelag).Spiller(P)]
		+ SOverlay::Slot()
		[
			SNew(SDPIScaler).Visibility(EVisibility::SelfHitTestInvisible).DPIScale_Lambda([this] { return Skala(); })
			[
				SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(Marg)[Topplinje()]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(Marg)
				[
					SNew(SBox).WidthOverride(Panelbredde).Visibility(EVisibility::SelfHitTestInvisible)
					[
						SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
						+ SOverlay::Slot()[SNew(SBox).Visibility(Fase(EFase::Planlegg))[Planpanel()]]
						+ SOverlay::Slot().VAlign(VAlign_Center)[SNew(SBox).Visibility(Fase(EFase::Aapent))[Kveldspanel()]]
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(Marg, Marg, Panelbredde + Marg * 2.0f, Marg)
				[
					SNew(SVerticalBox).Visibility(Fase(EFase::Planlegg))
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 12)[Valgtpanel()]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[Butikk()]
				]
				// Beskjeder midt øverst
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 118, Panelbredde, 0)
				[
					SNew(SBorder).BorderImage(&S.Melding).Padding(FMargin(26, 14))
					.Visibility_Lambda([P] { return P->Beskjedtid > 0.0f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
					[Tekst(TAttribute<FText>::CreateLambda([P] { return T(P->Beskjed); }), 21.0f, S.Lys, true)]
				]
				+ SOverlay::Slot()[Vinduer()]
			]
		]
	];
}

SGrensesnitt::FWidget SGrensesnitt::Topplinje()
{
	const FStil& S = FStil::Hent();
	ASpiller* const P = Spiller.Get();
	const auto Bolk = [this, &S](const FOrd& Tittel, const FWidget& Verdi) -> FWidget
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Tekst(Tittel, 15.0f, S.Dempet)]
			+ SVerticalBox::Slot().FillHeight(1.0f).VAlign(VAlign_Center)[Verdi];
	};
	return Flate(
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox).MinDesiredWidth(210.0f)
			[
				Bolk(TAttribute<FText>::CreateLambda([P] { return T(P->Spill.Gjeld > 0 ? FString(tekst::Kasse) + TEXT("  ·  ") + FString::Printf(tekst::Lan, *tekst::Kr(P->Spill.Gjeld)) : FString(tekst::Kasse)); }),
					Tekst(TAttribute<FText>::CreateLambda([P] { return T(tekst::Kr(static_cast<int64>(P->VistKasse))); }), 38.0f, S.Gull, false, 0.0f, true))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(34, 0, 0, 0)
		[
			Bolk(TAttribute<FText>::CreateLambda([P] { return T(tekst::Lokaler[P->Spill.Niva]); }),
				Tekst(TAttribute<FText>::CreateLambda([P] { return T(FString::Printf(tekst::Kveld, P->Spill.Kveld)); }), 23.0f, S.Lys, true))
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(34, 0, 0, 0)
		[
			Bolk(T(tekst::Omdomme),
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[Tekst(TAttribute<FText>::CreateLambda([P] { return T(FString::FromInt(FMath::RoundToInt32(P->Spill.Omdomme))); }), 23.0f, S.Lys, true)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(10, 0, 0, 0)
				[
					SNew(SBox).WidthOverride(110.0f).HeightOverride(8.0f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot()[SNew(SImage).Image(&S.Spor)]
						+ SOverlay::Slot().HAlign(HAlign_Left)[SNew(SBox).WidthOverride_Lambda([P] { return FOptionalSize(static_cast<float>(P->Spill.Omdomme) * 1.1f); })[SNew(SImage).Image(&S.Fyll)]]
					]
				])
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(34, 0, 0, 0)
		[
			SNew(SBox).MinDesiredWidth(140.0f)
			[
				Bolk(T(tekst::Gjester), Tekst(TAttribute<FText>::CreateLambda([P]
				{
					return T(P->Spill.Fase == EFase::Aapent ? FString::Printf(tekst::Inne, static_cast<int32>(P->Spill.Gjestene.size())) : FString::Printf(tekst::Ventet, P->Spill.VentetGjester()));
				}), 23.0f, S.Lys, true))
			]
		], FMargin(26, 14));
}

SGrensesnitt::FWidget SGrensesnitt::Kort(int32 Nr)
{
	// 0 til 3 er tingene, 4 er reklame og 5 er større lokale
	const FStil& S = FStil::Hent();
	ASpiller* const P = Spiller.Get();
	const auto Pris = [P, Nr]
	{
		if (Nr < 4) return kasino::Data(static_cast<ETing>(Nr)).Pris;
		if (Nr == 4) return P->Spill.Reklamepris();
		return P->Spill.Niva + 1 < kasino::AntallLokaler ? kasino::Lokaldata(P->Spill.Niva + 1).Pris : kasino::Byggpris;
	};
	const auto Ferdig = [P, Nr] { return Nr == 4 ? P->Spill.Reklame : Nr == 5 && P->Spill.EierBygget; };
	const FOrd Navn = TAttribute<FText>::CreateLambda([P, Nr]
	{
		if (Nr < 4) return T(tekst::Navn[Nr]);
		if (Nr == 4) return T(tekst::Reklame);
		return T(P->Spill.Niva + 1 < kasino::AntallLokaler ? FString::Printf(tekst::Utvid, tekst::Lokaler[P->Spill.Niva + 1]) : FString(tekst::Bygg));
	});
	const FOrd Om = TAttribute<FText>::CreateLambda([P, Nr]
	{
		if (Nr < 4) return T(tekst::Om[Nr]);
		if (Nr == 4) return T(tekst::OmReklame);
		return T(P->Spill.Niva + 1 < kasino::AntallLokaler ? tekst::OmUtvid : tekst::OmBygg);
	});
	const TSharedRef<SButton> B = SNew(SButton)
		.ButtonStyle(&S.Knapper[StilKort])
		.ContentPadding(FMargin(16, 12))
		.IsFocusable(false)
		.IsEnabled_Lambda([Ferdig] { return !Ferdig(); })
		.OnClicked_Lambda([P, Nr]
		{
			if (Nr < 4) P->VelgBygg(Nr);
			else if (Nr == 4) P->Reklame();
			else P->Utvid();
			return FReply::Handled();
		})
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[Tekst(Navn, 18.0f, TAttribute<FSlateColor>::CreateLambda([P, Nr, &S] { return FSlateColor(Nr < 4 && P->Bygger == Nr && !P->Flytter ? S.Gull : S.Lys); }), true)]
			+ SVerticalBox::Slot().FillHeight(1.0f).Padding(0, 5, 0, 5)[Tekst(Om, 14.5f, S.Dempet, false, 150.0f)]
			+ SVerticalBox::Slot().AutoHeight()
			[
				Tekst(TAttribute<FText>::CreateLambda([P, Nr, Pris, Ferdig] { return T(Ferdig() ? FString(Nr == 4 ? tekst::Bestilt : tekst::Eier) : tekst::Kr(Pris())); }), 20.0f,
					TAttribute<FSlateColor>::CreateLambda([P, Pris, Ferdig, &S] { return FSlateColor(Ferdig() ? S.Gronn : P->Spill.Kasse >= Pris() ? S.Gull : S.Rod); }), true)
			]
		];
	Knapper.Add(FString::Printf(TEXT("kjop%d"), Nr), B);
	return SNew(SBox).WidthOverride(184.0f).HeightOverride(142.0f)[B];
}

SGrensesnitt::FWidget SGrensesnitt::Butikk()
{
	const FStil& S = FStil::Hent();
	ASpiller* const P = Spiller.Get();
	const TSharedRef<SHorizontalBox> Rad = SNew(SHorizontalBox);
	for (int32 I = 0; I < 6; ++I) Rad->AddSlot().AutoWidth().Padding(I == 0 ? 0.0f : I == 4 ? 26.0f : 10.0f, 0, 0, 0)[Kort(I)];
	return Flate(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(2, 0, 0, 10)
		[
			Tekst(TAttribute<FText>::CreateLambda([P] { return T(P->Bygger >= 0 ? tekst::HintPlasser : P->Spill.AntallPlasser() ? tekst::HintKlar : tekst::HintStart); }), 17.0f, S.Lys)
		]
		+ SVerticalBox::Slot().AutoHeight()[Rad], FMargin(18, 14));
}

SGrensesnitt::FWidget SGrensesnitt::Valgtpanel()
{
	const FStil& S = FStil::Hent();
	ASpiller* const P = Spiller.Get();
	const FWidget Innhold = Flate(
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			Tekst(TAttribute<FText>::CreateLambda([P] { const kasino::Ting* V = P->Spill.Finn(P->Valgt); return T(V ? tekst::Navn[static_cast<int32>(V->Type)] : TEXT("")); }), 20.0f, S.Lys, true)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(20, 0, 0, 0)[Knapp(TEXT("flytt"), Tekst(T(tekst::Flytt), 17.0f, S.Lys, true), StilMork, [P] { P->StartFlytting(); })]
		+ SHorizontalBox::Slot().AutoWidth().Padding(10, 0, 0, 0)
		[
			Knapp(TEXT("selg"), Tekst(TAttribute<FText>::CreateLambda([P]
			{
				const kasino::Ting* V = P->Spill.Finn(P->Valgt);
				return T(FString::Printf(tekst::Selg, *tekst::Kr(V ? kasino::Spill::Salgspris(V->Type) : 0)));
			}), 17.0f, S.Lys, true), StilMork, [P] { P->Selg(); })
		], FMargin(20, 12));
	return SNew(SBox).Visibility_Lambda([P] { return P->Valgt && P->Spill.Finn(P->Valgt) ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })[Innhold];
}

SGrensesnitt::FWidget SGrensesnitt::Planpanel()
{
	const FStil& S = FStil::Hent();
	ASpiller* const P = Spiller.Get();
	const float Bred = Panelbredde - 44.0f;

	const TSharedRef<SVerticalBox> V = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Tekst(T(tekst::Oddstittel), 23.0f, S.Lys, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 8)[Tekst(T(tekst::Oddsforklaring), 15.0f, S.Dempet, false, Bred)];
	for (int32 I = 0; I < kasino::AntallSpill; ++I)
	{
		const auto Prosent = [P, I] { return P->Spill.Fordel[static_cast<size_t>(I)]; };
		const auto Dom = [Prosent] { const int32 F = Prosent(); return F < 8 ? 0 : F < 17 ? 1 : F < 24 ? 2 : 3; };
		V->AddSlot().AutoHeight().Padding(0, 8, 0, 2)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f)[Tekst(T(tekst::Flertall[I]), 18.0f, S.Lys)]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				Tekst(TAttribute<FText>::CreateLambda([Prosent, Dom] { return T(FString::Printf(TEXT("%s, %d\u00A0%%"), tekst::Oddsdom[Dom()], Prosent())); }), 18.0f,
					TAttribute<FSlateColor>::CreateLambda([Dom, &S] { const int32 D = Dom(); return FSlateColor(D == 1 ? S.Gronn : D == 3 ? S.Rod : S.Gul); }), true)
			]
		];
		V->AddSlot().AutoHeight()
		[
			SNew(SBox).HeightOverride(26.0f)
			[
				SNew(SSlider).Style(&S.Glider).IsFocusable(false).MinValue(static_cast<float>(kasino::MinFordel)).MaxValue(static_cast<float>(kasino::MaksFordel)).StepSize(1.0f)
				.Value_Lambda([Prosent] { return static_cast<float>(Prosent()); })
				.OnValueChanged_Lambda([P, I](float Ny) { P->SettFordel(I, FMath::RoundToInt32(Ny)); })
			]
		];
	}

	const auto Fare = [P]
	{
		const double Trygg = P->Spill.TryggKasse();
		return P->Spill.Kasse >= Trygg ? 0 : P->Spill.Kasse >= Trygg * 0.55 ? 1 : 2;
	};
	V->AddSlot().AutoHeight().Padding(0, 16, 0, 16)[Skille()];
	V->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f)[Tekst(T(tekst::Kassetittel), 20.0f, S.Lys, true)]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			Tekst(TAttribute<FText>::CreateLambda([Fare] { return T(tekst::Kassedom[Fare()]); }), 20.0f,
				TAttribute<FSlateColor>::CreateLambda([Fare, &S] { const int32 F = Fare(); return FSlateColor(F == 0 ? S.Gronn : F == 1 ? S.Gul : S.Rod); }), true)
		]
	];
	V->AddSlot().AutoHeight().Padding(0, 6, 0, 0)[Tekst(TAttribute<FText>::CreateLambda([P] { return T(FString::Printf(tekst::Kasserad, *tekst::Kr(P->Spill.TryggKasse()))); }), 16.0f, S.Lys, false, Bred)];
	V->AddSlot().AutoHeight().Padding(0, 4, 0, 18)[Tekst(TAttribute<FText>::CreateLambda([P] { return T(FString::Printf(tekst::Regninger, *tekst::Kr(P->Spill.Faste()))); }), 15.0f, S.Dempet, false, Bred)];
	V->AddSlot().AutoHeight()
	[
		Knapp(TEXT("aapne"), Tekst(TAttribute<FText>::CreateLambda([P] { return T(P->Spill.AntallPlasser() ? tekst::Aapne : tekst::TrengerSpill); }), 23.0f, S.Lys, true), StilGronn, [P] { P->Aapne(); },
			TAttribute<bool>::CreateLambda([P] { return P->Spill.AntallPlasser() > 0; }), FMargin(18, 16))
	];
	return Flate(V);
}

SGrensesnitt::FWidget SGrensesnitt::Kveldspanel()
{
	const FStil& S = FStil::Hent();
	ASpiller* const P = Spiller.Get();
	const float Bred = Panelbredde - 44.0f;
	const TSharedRef<SVerticalBox> V = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Tekst(TAttribute<FText>::CreateLambda([P] { return T(P->Spill.Tid < kasino::Kveldslengde ? tekst::KveldenNaa : tekst::Stengt); }), 22.0f, S.Lys, true, Bred)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 14)
		[
			SNew(SBox).HeightOverride(8.0f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()[SNew(SImage).Image(&S.Spor)]
				+ SOverlay::Slot().HAlign(HAlign_Left)
				[
					SNew(SBox).WidthOverride_Lambda([P, Bred] { return FOptionalSize(Bred * static_cast<float>(FMath::Clamp(P->Spill.Tid / kasino::Kveldslengde, 0.0, 1.0))); })[SNew(SImage).Image(&S.Fyll)]
				]
			]
		];
	const auto Tall = [P](int32 I) { const size_t N = static_cast<size_t>(I); return P->Spill.Kvelden.Inn[N] - P->Spill.Kvelden.Ut[N]; };
	for (int32 I = 0; I < kasino::AntallTing; ++I)
	{
		V->AddSlot().AutoHeight().Padding(0, 5)
		[
			Linje(T(tekst::Flertall[I]), TAttribute<FText>::CreateLambda([Tall, I] { return T(tekst::Kr(Tall(I), true)); }),
				TAttribute<FSlateColor>::CreateLambda([Tall, I, &S] { const int32 N = Tall(I); return FSlateColor(N > 0 ? S.Gronn : N < 0 ? S.Rod : S.Dempet); }))
		];
	}
	V->AddSlot().AutoHeight().Padding(0, 12)[Skille()];
	const auto Sum = [Tall] { int32 N = 0; for (int32 I = 0; I < kasino::AntallTing; ++I) N += Tall(I); return N; };
	V->AddSlot().AutoHeight()
	[
		Linje(T(tekst::Resultat), TAttribute<FText>::CreateLambda([Sum] { return T(tekst::Kr(Sum(), true)); }),
			TAttribute<FSlateColor>::CreateLambda([Sum, &S] { return FSlateColor(Sum() >= 0 ? S.Gronn : S.Rod); }), true)
	];

	const TSharedRef<SHorizontalBox> Farter = SNew(SHorizontalBox);
	static const TCHAR* const Merker[] = {TEXT("II"), TEXT("1×"), TEXT("2×"), TEXT("4×")};
	for (int32 I = 0; I < 4; ++I)
	{
		const int32 F = I == 0 ? 0 : 1 << (I - 1);
		const auto Aktiv = [P, F] { return F == 0 ? P->bPause : !P->bPause && P->Fart == F; };
		Farter->AddSlot().FillWidth(1.0f).Padding(I ? 8.0f : 0.0f, 0, 0, 0)
		[
			Knapp(FString::Printf(TEXT("fart%d"), F), Tekst(T(Merker[I]), 19.0f, TAttribute<FSlateColor>::CreateLambda([Aktiv, &S] { return FSlateColor(Aktiv() ? S.Gull : S.Dempet); }), true), StilMork,
				[P, F] { if (F == 0) P->bPause = !P->bPause; else { P->Fart = F; P->bPause = false; } }, true, FMargin(4, 11))
		];
	}
	V->AddSlot().AutoHeight().Padding(0, 20, 0, 0)[Farter];
	return Flate(V);
}

// ---------------------------------------------------------------- vinduene midt på

SGrensesnitt::FWidget SGrensesnitt::Vindu(const FWidget& Innhold, TFunction<bool()> Synlig, float Bredde) const
{
	return SNew(SBorder).BorderImage(&FStil::Hent().Slor).HAlign(HAlign_Center).VAlign(VAlign_Center)
		.Visibility_Lambda([Synlig = MoveTemp(Synlig)] { return Synlig() ? EVisibility::Visible : EVisibility::Collapsed; })
		[
			SNew(SBox).WidthOverride(Bredde)[Flate(Innhold, FMargin(40, 34))]
		];
}

SGrensesnitt::FWidget SGrensesnitt::Vinduer()
{
	const FStil& S = FStil::Hent();
	ASpiller* const P = Spiller.Get();
	const auto Stor = [this, &S](const TCHAR* Navn, const FOrd& Ord, TFunction<void()> Handling) -> FWidget { return Knapp(Navn, Tekst(Ord, 22.0f, S.Lys, true), StilGronn, MoveTemp(Handling), true, FMargin(24, 15)); };
	const auto Liten = [this, &S](const TCHAR* Navn, const FOrd& Ord, TFunction<void()> Handling) -> FWidget { return Knapp(Navn, Tekst(Ord, 19.0f, S.Lys, true), StilMork, MoveTemp(Handling), true, FMargin(24, 13)); };

	// Velkommen
	const TSharedRef<SVerticalBox> Velkommen = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Tekst(T(tekst::Velkommen), 46.0f, S.Gull, false, 0.0f, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 6, 0, 18)[Tekst(T(tekst::Maal), 19.0f, S.Dempet, false, 520.0f)];
	for (int32 I = 0; I < 3; ++I)
	{
		Velkommen->AddSlot().AutoHeight().Padding(0, 7)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(38.0f).HeightOverride(38.0f)[SNew(SBorder).BorderImage(&S.Merke).HAlign(HAlign_Center).VAlign(VAlign_Center)[Tekst(T(FString::FromInt(I + 1)), 19.0f, S.Gull, true)]]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(16, 0, 0, 0)[Tekst(T(tekst::Regler[I]), 19.0f, S.Lys, false, 460.0f)]
		];
	}
	Velkommen->AddSlot().AutoHeight().Padding(0, 24, 0, 0)[Stor(TEXT("lukk"), T(tekst::Start), [P] { P->Lukk(); })];

	// Oppgjøret
	const auto Regn = [P]() -> const kasino::Regnskap& { return P->Spill.Kvelden; };
	const TSharedRef<SVerticalBox> Oppgjor = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 14)[Tekst(TAttribute<FText>::CreateLambda([P] { return T(FString::Printf(tekst::Oppgjor, P->Spill.Kveld)); }), 36.0f, S.Gull, false, 0.0f, true)];
	const auto Post = [&](const TCHAR* Navn, TFunction<int32()> Verdi, bool bSkjulNull)
	{
		Oppgjor->AddSlot().AutoHeight()
		[
			SNew(SBox).Padding(FMargin(0, 5)).Visibility_Lambda([Verdi, bSkjulNull] { return bSkjulNull && Verdi() == 0 ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
			[
				Linje(T(Navn), TAttribute<FText>::CreateLambda([Verdi] { return T(tekst::Kr(Verdi(), true)); }),
					TAttribute<FSlateColor>::CreateLambda([Verdi, &S] { return FSlateColor(Verdi() >= 0 ? S.Gronn : S.Rod); }))
			]
		];
	};
	for (int32 I = 0; I < kasino::AntallTing; ++I) Post(tekst::Flertall[I], [Regn, I] { const size_t N = static_cast<size_t>(I); return Regn().Inn[N] - Regn().Ut[N]; }, true);
	Post(tekst::Lonn, [Regn] { return -Regn().Lonn; }, true);
	Post(tekst::Husleie, [Regn] { return -Regn().Husleie; }, true);
	Post(tekst::Avdrag, [Regn] { return -Regn().Avdrag; }, true);
	Oppgjor->AddSlot().AutoHeight().Padding(0, 12)[Skille()];
	Oppgjor->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)[Tekst(T(tekst::Resultat), 24.0f, S.Lys, true)]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			Tekst(TAttribute<FText>::CreateLambda([Regn] { return T(tekst::Kr(Regn().Resultat(), true)); }), 34.0f, TAttribute<FSlateColor>::CreateLambda([Regn, &S] { return FSlateColor(Regn().Resultat() >= 0 ? S.Gronn : S.Rod); }), false, 0.0f, true)
		]
	];
	Oppgjor->AddSlot().AutoHeight().Padding(0, 16, 0, 0)
	[
		Tekst(TAttribute<FText>::CreateLambda([P, Regn]
		{
			const kasino::Regnskap& R = Regn();
			return T(FString::Printf(tekst::Gjestelinje, R.Gjester, R.Fornoyde, R.Sure, R.Avviste) + TEXT("\n") + FString::Printf(tekst::Omdommelinje, FMath::RoundToInt32(R.OmdommeFor), FMath::RoundToInt32(P->Spill.Omdomme)));
		}), 17.0f, S.Dempet, false, 500.0f)
	];
	Oppgjor->AddSlot().AutoHeight().Padding(0, 14, 0, 22)
	[
		Tekst(TAttribute<FText>::CreateLambda([P, Regn]
		{
			const kasino::Regnskap& R = Regn();
			if (R.Avviste * 5 > R.Gjester) return T(tekst::RadPlass);
			if (R.Sure * 5 > R.Gjester * 2) return T(tekst::RadSur);
			int32 Spillresultat = 0;
			for (size_t I = 0; I < R.Inn.size(); ++I) Spillresultat += R.Inn[I] - R.Ut[I];
			if (Spillresultat < 0) return T(tekst::RadUflaks);
			if (R.Gjester < P->Spill.AntallPlasser() * 2) return T(tekst::RadFaa);
			return T(R.Resultat() >= 0 ? tekst::RadBra : tekst::RadFaa);
		}), 18.0f, S.Gul, false, 500.0f)
	];
	Oppgjor->AddSlot().AutoHeight()[Stor(TEXT("neste"), T(tekst::Neste), [P] { P->Neste(); })];

	// Konkurs
	const TSharedRef<SVerticalBox> Konkurs = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Tekst(T(tekst::Konkurs), 42.0f, S.Rod, false, 0.0f, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 24)[Tekst(T(tekst::OmKonkurs), 19.0f, S.Lys, false, 500.0f)]
		+ SVerticalBox::Slot().AutoHeight()[Stor(TEXT("prov"), T(tekst::Prov), [P] { P->ProvIgjen(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[Liten(TEXT("nytt2"), T(tekst::Nytt), [P] { P->NyttSpill(); })];

	// Pause
	const TSharedRef<SVerticalBox> Meny = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Tekst(T(tekst::Meny), 40.0f, S.Gull, false, 0.0f, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 4, 0, 20)[Tekst(T(tekst::OmMeny), 17.0f, S.Dempet)]
		+ SVerticalBox::Slot().AutoHeight()[Stor(TEXT("fortsett"), T(tekst::Fortsett), [P] { P->Lukk(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[Liten(TEXT("lyd"), TAttribute<FText>::CreateLambda([P] { return T(P->LydAv() ? tekst::LydAv : tekst::LydPaa); }), [P] { P->ByttLyd(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[Liten(TEXT("nytt"), T(tekst::Nytt), [P] { P->NyttSpill(); })]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 10, 0, 0)[Liten(TEXT("avslutt"), T(tekst::Avslutt), [P] { P->Avslutt(); })];

	// Seier
	const TSharedRef<SVerticalBox> Seier = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Tekst(T(tekst::Seier), 46.0f, S.Gull, false, 0.0f, true)]
		+ SVerticalBox::Slot().AutoHeight().Padding(0, 12, 0, 24)[Tekst(TAttribute<FText>::CreateLambda([P] { return T(FString::Printf(tekst::OmSeier, P->Spill.Kveld)); }), 19.0f, S.Lys, false, 500.0f)]
		+ SVerticalBox::Slot().AutoHeight()[Stor(TEXT("videre"), T(tekst::Fortsett), [P] { P->Lukk(); })];

	return SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot()[Vindu(Oppgjor, [P] { return P->Spill.Fase == EFase::Oppgjor && P->Vindu == EVindu::Ingen; }, 580.0f)]
		+ SOverlay::Slot()[Vindu(Konkurs, [P] { return P->Spill.Fase == EFase::Konkurs && P->Vindu == EVindu::Ingen; }, 580.0f)]
		+ SOverlay::Slot()[Vindu(Velkommen, [P] { return P->Vindu == EVindu::Velkommen; }, 600.0f)]
		+ SOverlay::Slot()[Vindu(Meny, [P] { return P->Vindu == EVindu::Meny; }, 440.0f)]
		+ SOverlay::Slot()[Vindu(Seier, [P] { return P->Vindu == EVindu::Seier; }, 580.0f)];
}
