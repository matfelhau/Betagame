#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class ASpiller;
struct FSlateBrush;

/** Alt som ligger oppå kasinogulvet: panelene, knappene og beløpene som svever opp. */
class SGrensesnitt : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGrensesnitt) {}
		SLATE_ARGUMENT(ASpiller*, Spiller)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Midten av en navngitt knapp i skjermkoordinater, til selvtesten. */
	bool FinnMidten(const FString& Navn, FVector2D& Ut) const;

	/** Bredden på høyre panel i skjermpunkter. */
	double Hoyrepanel() const;

private:
	using FWidget = TSharedRef<SWidget>;
	using FOrd = TAttribute<FText>;
	using FFarge = TAttribute<FSlateColor>;

	float Skala() const;
	FWidget Tekst(const FOrd& Ord, float Punkter, const FFarge& Farge, bool bHalvfet = false, float Bredde = 0.0f, bool bSerif = false) const;
	FWidget Linje(const FOrd& Venstre, const FOrd& Hoyre, const FFarge& Farge, bool bHalvfet = false) const;
	FWidget Knapp(const FString& Navn, const FWidget& Innhold, int32 Stil, TFunction<void()> Handling, TAttribute<bool> Paa = true, const FMargin& Luft = FMargin(18.0f, 10.0f));
	FWidget Flate(const FWidget& Innhold, const FMargin& Luft = FMargin(22.0f, 18.0f)) const;
	FWidget Skille() const;

	FWidget Topplinje();
	FWidget Butikk();
	FWidget Kort(int32 Nr);
	FWidget Planpanel();
	FWidget Kveldspanel();
	FWidget Valgtpanel();
	FWidget Vinduer();
	FWidget Vindu(const FWidget& Innhold, TFunction<bool()> Synlig, float Bredde) const;

	TWeakObjectPtr<ASpiller> Spiller;
	TMap<FString, TWeakPtr<SWidget>> Knapper;
};
