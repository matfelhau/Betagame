#include "Stil.h"

#include "Brushes/SlateNoResource.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"

namespace
{
FLinearColor Farge(uint32 Rgb, float Dekning = 1.0f)
{
	const FColor C(static_cast<uint8>(Rgb >> 16), static_cast<uint8>((Rgb >> 8) & 255), static_cast<uint8>(Rgb & 255));
	return FLinearColor::FromSRGBColor(C).CopyWithNewOpacity(Dekning);
}

FButtonStyle LagKnapp(const FLinearColor& Vanlig, const FLinearColor& Over, const FLinearColor& Nede)
{
	FButtonStyle S;
	S.SetNormal(FSlateRoundedBoxBrush(Vanlig, 9.0f));
	S.SetHovered(FSlateRoundedBoxBrush(Over, 9.0f));
	S.SetPressed(FSlateRoundedBoxBrush(Nede, 9.0f));
	S.SetDisabled(FSlateRoundedBoxBrush(Vanlig, 9.0f));
	S.SetNormalPadding(FMargin(0));
	S.SetPressedPadding(FMargin(0));
	return S;
}
}

const FStil& FStil::Hent()
{
	static const FStil S;
	return S;
}

FStil::FStil()
	: Papir(Farge(0xFAF7F0)), Blekk(Farge(0x1D2B28)), Dempet(Farge(0x5D6B66)), Mork(Farge(0x12312B)), Gronn(Farge(0x1F6B58)), Sand(Farge(0xECE7DA))
	, Strek(Farge(0xDDD6C6)), LysGronn(Farge(0xE4ECE6)), Feil(Farge(0xA5432F)), PaaMork(Farge(0xF4F1E8)), DempetPaaMork(Farge(0xA9C0B8))
	, News{Farge(0xE4ECE6), Farge(0xF6E39B), Farge(0xF3B76B), Farge(0xDD6B5A)}
	, Papirflate(Papir, 14.0f), Morkflate(Mork, 12.0f), Lysflate(LysGronn, 10.0f), Feilflate(Farge(0xF6E4DE), 10.0f)
	, Tomflate(FLinearColor::Transparent, 8.0f, Farge(0xB9B2A0), 2.0f), Tast(Farge(0xE0DACA), 7.0f), TastPaaMork(Farge(0xFFFFFF, 0.18f), 7.0f)
	, Skygge(Farge(0x0D1F1B, 0.045f), 22.0f)
	, Newsflate{FSlateRoundedBoxBrush(News[0], 8.0f), FSlateRoundedBoxBrush(News[1], 8.0f), FSlateRoundedBoxBrush(News[2], 8.0f), FSlateRoundedBoxBrush(News[3], 8.0f)}
	, Linje(Strek), LinjePaaMork(Farge(0xFFFFFF, 0.14f)), Slor(Farge(0x0D1F1B, 0.55f))
	, Rullefelt(FCoreStyle::Get().GetWidgetStyle<FScrollBarStyle>(TEXT("ScrollBar")))
	, Knapper{
		LagKnapp(Gronn, Farge(0x267F69), Farge(0x185646)),
		LagKnapp(Sand, Farge(0xE1DACA), Farge(0xD5CDBA)),
		LagKnapp(Mork, Farge(0x1D463E), Farge(0x0C231F)),
		LagKnapp(Farge(0xECE7DA, 0.0f), Farge(0xECE7DA, 0.7f), Sand)}
{
	const FSlateNoResource Ingenting;
	const FSlateRoundedBoxBrush Haandtak(Farge(0xB9B2A0), 3.0f);
	Rullefelt.SetVerticalBackgroundImage(Ingenting);
	Rullefelt.SetVerticalTopSlotImage(Ingenting);
	Rullefelt.SetVerticalBottomSlotImage(Ingenting);
	Rullefelt.SetNormalThumbImage(Haandtak);
	Rullefelt.SetHoveredThumbImage(Haandtak);
	Rullefelt.SetDraggedThumbImage(Haandtak);
}

FSlateFontInfo FStil::Skrift(ESkrift Type, float Punkter) const
{
	const auto Les = [](const TCHAR* Fil) -> TSharedPtr<const FCompositeFont>
	{
		return MakeShared<FCompositeFont>(NAME_None, FPaths::ProjectContentDir() / TEXT("Skrift") / Fil, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
	};
	static const TSharedPtr<const FCompositeFont> Skrifter[] = {Les(TEXT("Inter.ttf")), Les(TEXT("InterHalvfet.ttf")), Les(TEXT("News.ttf"))};
	return FSlateFontInfo(Skrifter[static_cast<int32>(Type)], Punkter * 0.75f); // Slate regner i 96 punkter per tomme
}
