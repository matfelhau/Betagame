#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Styling/SlateStyle.h"
#include "Widgets/SCompoundWidget.h"

#include "Kjerne/Pasientfil.h"
#include "Stil.h"

class FSpill;
class SBox;
class SScrollBox;
class SVerticalBox;
namespace kjerne { struct Punkt; }

/**
 * Alt spilleren ser foran rommet. Skjermen bygges på nytt hver gang FSpill sier at noe er endret, så ingen deler
 * trenger å holdes i takt med hverandre. Alle knapper har et navn, som selvtesten bruker for å finne dem.
 */
class SGrensesnitt : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SGrensesnitt) {}
		SLATE_ARGUMENT(TSharedPtr<FSpill>, Spill)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	/** Gir true hvis tasten betydde noe på skjermen som vises. */
	bool Trykk(FKey Knapp);

	/** For selvtesten. RullTil gjør at knappen er synlig fra neste bilde. */
	bool RullTil(const FString& Navn);
	bool FinnMidten(const FString& Navn, FVector2D& Ut) const;

private:
	using FHandling = TFunction<void()>;
	using FWidget = TSharedRef<SWidget>;

	/** Et fagord kan trykkes på. Størrelsen på lenken må være lik teksten rundt, så hver størrelse har sin stil. */
	struct FFagstil { FTextBlockStyle Vanlig; FSlateStyleSet Sett{FName(TEXT("Fagord"))}; };

	// Rammen
	void Bygg();
	float Skala() const;
	FOptionalSize Lerretsbredde() const;

	// Byggeklosser. Bredde er bredden på teksten før den brytes.
	FWidget Tekst(const FString& Ord, float Punkter, const FLinearColor& Farge, float Bredde, ESkrift Skrift = ESkrift::Vanlig) const;
	FWidget Overskrift(const FString& Ord, float Bredde, float Punkter = 24.0f) const;
	FWidget Fagtekst(const std::string& Ord, float Punkter, float Bredde);
	FWidget Panel(const FWidget& Del, float Bredde, const FMargin& Luft = FMargin(32, 26, 32, 24)) const;
	FWidget Boks(const FWidget& Del, const FSlateBrush& Flate, const FMargin& Luft) const;
	FWidget Strek(const FSlateBrush& Farge) const;
	FWidget Tastemerke(const FString& Ord, bool bPaaMork) const;
	FWidget Rull(const FString& Navn, const FWidget& Del, float Hoyde);
	FWidget Knapp(const FString& Navn, const FWidget& Del, EKnapp Type, FHandling Handling, FKey Hurtig = EKeys::Invalid, const FMargin& Luft = FMargin(16, 11));
	/** Knapp med tast foran og tekst som brytes. Merke er en liten tekst under. */
	FWidget Valgknapp(const FString& Navn, const FString& Ord, float Bredde, EKnapp Type, FHandling Handling, FKey Hurtig, const FString& Merke = FString());
	/** Legger knappene i to eller flere kolonner, rad for rad. */
	FWidget Rutenett(const TArray<FWidget>& Deler, int32 Kolonner, float Bredde) const;
	static void Legg(const TSharedRef<SVerticalBox>& I, const FWidget& Del, float Over = 0.0f);
	static FWidget Rekke(const TArray<FWidget>& Deler, float Mellom);

	// Skjermene, se Skjermer.cpp
	FWidget Innhold();
	FWidget Valgskjerm();
	FWidget Rommet();
	FWidget HosPasienten();
	FWidget Tilbakemeldingen();
	FWidget Topplinje();
	FWidget Faner();
	FWidget Replikken(float Bredde, float Punkter);
	FWidget Stedene();
	FWidget Samtalen();
	FWidget Maalingen();
	FWidget Vurderingen();
	FWidget Tiltakene();
	FWidget Isbaren();
	FWidget Legen();
	FWidget Observasjoner();
	FWidget Funnene();
	FWidget Begrunnelsen();
	FWidget Hintboks(float Bredde);
	FWidget Punktliste(const std::vector<kjerne::Punkt>& Punkter, const FLinearColor& Farge, float Bredde);
	FWidget Overlegget();
	FWidget Journalen();
	FWidget Ordlisten();
	FWidget Pausen();

	TSharedPtr<FSpill> Spill;
	TSharedPtr<SBox> Lerret;
	int32 ByggetVersjon = INDEX_NONE;

	// Fylles på nytt hver gang skjermen bygges
	TMap<FKey, FHandling> Taster;
	struct FNavngitt { TWeakPtr<SWidget> Knapp; TWeakPtr<SScrollBox> Rull; };
	TMap<FString, FNavngitt> Knapper;
	TWeakPtr<SScrollBox> SisteRull;

	/** Hvor langt hver liste er rullet, så den står stille når skjermen bygges på nytt. */
	TMap<FString, float> Rulling;
	TMap<FString, TSharedPtr<FFagstil>> Fagstiler;
	float Tekstskala = 1.0f;

	/** 0 er skjult, 1 viser hintet og 2 viser hva man kan gjøre. */
	int32 Hinttrinn = 0;
	std::string VistHint;
};
