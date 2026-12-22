#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"

enum class ESkrift : uint8 { Vanlig, Halvfet, Pasient };

/** Hovedknapp er grønn, Sand er de andre valgene, Mork ligger på mørk bunn, og Rad er gjennomsiktig til musen er over. */
enum class EKnapp : uint8 { Hoved, Sand, Mork, Rad };

/** Fargene, flatene og skriftene. Tallene er punkter på en skjerm som er 1080 høy. */
struct FStil
{
	static const FStil& Hent();
	FSlateFontInfo Skrift(ESkrift Type, float Punkter) const;
	const FButtonStyle& Knapp(EKnapp Type) const { return Knapper[static_cast<int32>(Type)]; }
	FLinearColor Knappetekst(EKnapp Type) const { return Type == EKnapp::Hoved || Type == EKnapp::Mork ? PaaMork : Blekk; }

	FLinearColor Papir, Blekk, Dempet, Mork, Gronn, Sand, Strek, LysGronn, Feil, PaaMork, DempetPaaMork;
	FLinearColor News[4];

	FSlateRoundedBoxBrush Papirflate, Morkflate, Lysflate, Feilflate, Tomflate, Tast, TastPaaMork, Skygge;
	FSlateRoundedBoxBrush Newsflate[4];
	FSlateColorBrush Linje, LinjePaaMork, Slor;
	FScrollBarStyle Rullefelt;

private:
	FStil();
	FButtonStyle Knapper[4];
};
