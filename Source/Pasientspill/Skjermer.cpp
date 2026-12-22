// Innholdet på hver skjerm. Rammen og byggeklossene ligger i Grensesnitt.cpp.
#include "Grensesnitt.h"

#include "HAL/PlatformProcess.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBackgroundBlur.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#include "Spill.h"

using kjerne::EFase;

namespace
{
constexpr float Kant = 36.0f;          // avstand fra kanten av skjermen
constexpr float Hovedbredde = 1130.0f; // panelet nederst til venstre
constexpr float Hovedtekst = Hovedbredde - 64.0f;
constexpr float Sidebredde = 560.0f;   // panelet til høyre
constexpr float Sidetekst = Sidebredde - 64.0f;

const FKey Siffer[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
FKey Sifferet(int32 I) { return I >= 0 && I < 9 ? Siffer[I] : EKeys::Invalid; }

FString Tall(int32 V) { return FString::FromInt(V); }

template <typename T>
int32 Antall(const std::vector<T>& Alle) { return static_cast<int32>(Alle.size()); }
template <typename T>
const T& Nr(const std::vector<T>& Alle, int32 I) { return Alle[static_cast<size_t>(I)]; }

FString Stedsnavn(const std::string& Sted)
{
	if (Sted == "rom") return TEXT("Rommet");
	FString S = Str(Sted);
	return S.Left(1).ToUpper() + S.Mid(1);
}

FString Kildenavn(const std::vector<kjerne::Kilde>& Alle, const std::string& Id)
{
	const kjerne::Kilde* K = kjerne::FinnId(Alle, Id);
	return K ? Str(K->Tittel) + TEXT(", ") + Str(K->Utgiver) : FString();
}

const kjerne::NewsRad* NewsRaden(const std::string& Id)
{
	for (const kjerne::NewsRad& R : kjerne::NewsRader()) if (Id == R.Id) return &R;
	return nullptr;
}
}

SGrensesnitt::FWidget SGrensesnitt::Innhold()
{
	const FStil& S = FStil::Hent();
	const bool bHeldekkende = Spill->Skjerm == ESkjerm::Valg || Spill->Skjerm == ESkjerm::Tilbake;
	const FWidget Midten = Spill->Skjerm == ESkjerm::Valg ? Valgskjerm()
		: Spill->Skjerm == ESkjerm::Rom ? Rommet()
		: Spill->Skjerm == ESkjerm::Tilbake ? Tilbakemeldingen()
		: HosPasienten();

	const TSharedRef<SOverlay> Lag = SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible);
	if (bHeldekkende)
	{
		Lag->AddSlot()[SNew(SBackgroundBlur).BlurStrength(12.0f).Padding(FMargin(0))[SNew(SImage).Image(&S.Slor)]];
	}
	Lag->AddSlot().HAlign(HAlign_Center)
	[
		SNew(SBox).WidthOverride(this, &SGrensesnitt::Lerretsbredde).Visibility(EVisibility::SelfHitTestInvisible)[Midten]
	];
	return Lag;
}

// ---------------------------------------------------------------- avdeling og pasient

SGrensesnitt::FWidget SGrensesnitt::Valgskjerm()
{
	const FStil& S = FStil::Hent();
	constexpr float Venstre = 420.0f, Hoyre = 920.0f;

	const TSharedRef<SVerticalBox> Avdelinger = SNew(SVerticalBox);
	Legg(Avdelinger, Tekst(TEXT("Pasientspillet"), 46, S.Blekk, Venstre, ESkrift::Halvfet));
	Legg(Avdelinger, Tekst(TEXT("Se, spør, mål og vurder. Du varsler, og legen stiller diagnosen."), 21, S.Dempet, Venstre), 10);
	Legg(Avdelinger, Overskrift(TEXT("Avdeling"), Venstre), 34);
	const TCHAR* Navn[] = {TEXT("Solbakken sykehjem"), TEXT("Sengepost"), TEXT("Akuttmottak"), TEXT("Hjemmesykepleie")};
	for (int32 I = 0; I < 4; ++I)
	{
		const TSharedRef<SVerticalBox> Linjer = SNew(SVerticalBox);
		Legg(Linjer, Tekst(Navn[I], 21, I == 0 ? S.PaaMork : S.Dempet, Venstre - 40, I == 0 ? ESkrift::Halvfet : ESkrift::Vanlig));
		Legg(Linjer, Tekst(I == 0 ? TEXT("3 pasienter") : TEXT("Kommer senere"), 17, I == 0 ? S.DempetPaaMork : S.Dempet, Venstre - 40), 2);
		if (I == 0) Legg(Avdelinger, SNew(SBox).WidthOverride(Venstre)[Boks(Linjer, S.Morkflate, FMargin(20, 13))], 12);
		else Legg(Avdelinger, SNew(SBox).WidthOverride(Venstre)[Boks(Linjer, S.Tomflate, FMargin(20, 11))], 10);
	}
	Legg(Avdelinger, Rekke({
		Knapp(TEXT("ordliste"), Rekke({Tastemerke(TEXT("O"), false), Tekst(TEXT("Ordliste"), 19, S.Blekk, 200)}, 10), EKnapp::Sand, [this] { Spill->VisOverlegg(EOverlegg::Ordliste); }, EKeys::O),
		Knapp(TEXT("meny"), Rekke({Tastemerke(TEXT("Esc"), false), Tekst(TEXT("Meny"), 19, S.Blekk, 200)}, 10), EKnapp::Sand, [this] { Spill->VisOverlegg(EOverlegg::Pause); }, EKeys::Escape)}, 10), 30);

	const TSharedRef<SVerticalBox> Liste = SNew(SVerticalBox);
	Legg(Liste, Overskrift(TEXT("Velg pasient"), Hoyre, 28));
	for (int32 I = 0; I < Antall(Spill->Pasienter); ++I)
	{
		const kjerne::Pasient& P = Nr(Spill->Pasienter, I);
		const auto Funnet = Spill->Fremgang.Beste.find(P.Id);
		const FString Resultat = Funnet == Spill->Fremgang.Beste.end() ? TEXT("Ikke prøvd ennå") : FString::Printf(TEXT("Beste resultat: %d %%"), Funnet->second);
		const TSharedRef<SVerticalBox> Linjer = SNew(SVerticalBox);
		Legg(Linjer, Overskrift(FString::Printf(TEXT("%s, %d år"), *Str(P.Navn), P.Alder), Hoyre - 110));
		Legg(Linjer, Tekst(FString::Printf(TEXT("Rom %s. %s"), *Str(P.Rom), *Resultat), 19, S.Dempet, Hoyre - 110), 4);
		Legg(Linjer, Tekst(TEXT("«") + Str(P.Rapport) + TEXT("»"), 21, S.Blekk, Hoyre - 110, ESkrift::Pasient), 10);
		const FWidget Rad = Rekke({Tastemerke(Tall(I + 1), false), Linjer}, 20);
		Legg(Liste, SNew(SBox).WidthOverride(Hoyre)[Knapp(FString::Printf(TEXT("pasient:%d"), I), Rad, EKnapp::Sand, [this, I] { Rulling.Reset(); Spill->StartPasient(I); }, Sifferet(I), FMargin(20, 16))], 14);
	}
	if (Spill->Pasienter.empty()) Legg(Liste, Tekst(TEXT("Ingen pasienter kunne lastes. Se i loggen hva som er galt."), 21, S.Feil, Hoyre), 14);

	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[Panel(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[Avdelinger]
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(56, 0, 0, 0))[Rull(TEXT("pasienter"), Liste, 840)], Venstre + Hoyre + 56 + 104 + 8, FMargin(52, 44))];
}

// ---------------------------------------------------------------- rommet

SGrensesnitt::FWidget SGrensesnitt::Topplinje()
{
	const FStil& S = FStil::Hent();
	const kjerne::Pasient& P = Spill->Okt->P;
	const auto Liten = [this, &S](const FString& Navn, const FString& Ord, const FString& Tast, EOverlegg Hva, FKey Hurtig)
	{
		return Knapp(Navn, Rekke({Tastemerke(Tast, true), Tekst(Ord, 19, S.PaaMork, 200)}, 10), EKnapp::Mork, [this, Hva] { Spill->VisOverlegg(Hva); }, Hurtig, FMargin(12, 7));
	};
	return Boks(Rekke({
		Tekst(FString::Printf(TEXT("%s, %d år"), *Str(P.Navn), P.Alder), 21, S.PaaMork, 500, ESkrift::Halvfet),
		Tekst(TEXT("Rom ") + Str(P.Rom), 21, S.DempetPaaMork, 200),
		Tekst(TEXT("kl. ") + Str(Spill->Okt->Klokkeslett()), 21, S.DempetPaaMork, 200),
		Liten(TEXT("journal"), TEXT("Journal"), TEXT("J"), EOverlegg::Journal, EKeys::J),
		Liten(TEXT("ordliste"), TEXT("Ordliste"), TEXT("O"), EOverlegg::Ordliste, EKeys::O),
		Liten(TEXT("meny"), TEXT("Meny"), TEXT("Esc"), EOverlegg::Pause, EKeys::Escape)}, 22), S.Morkflate, FMargin(24, 7, 12, 7));
}

SGrensesnitt::FWidget SGrensesnitt::Rommet()
{
	const FStil& S = FStil::Hent();
	const kjerne::Pasient& P = Spill->Okt->P;
	constexpr float Bredde = 640.0f, Inni = Bredde - 64.0f;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	Legg(Del, Overskrift(FString::Printf(TEXT("%s, %d år"), *Str(P.Navn), P.Alder), Inni, 30));
	Legg(Del, Tekst(TEXT("Fra nattevakten"), 21, S.Dempet, Inni), 6);
	Legg(Del, Tekst(TEXT("«") + Str(P.Rapport) + TEXT("»"), 25, S.Blekk, Inni, ESkrift::Pasient), 14);
	Legg(Del, Rekke({
		Knapp(TEXT("gaa_bort"), Tekst(TEXT("Gå bort til ") + Str(P.Fornavn()), 21, S.PaaMork, 400, ESkrift::Halvfet), EKnapp::Hoved, [this] { Spill->GaaTil(ESkjerm::Samtale); }, EKeys::Enter, FMargin(24, 12)),
		Knapp(TEXT("les_journal"), Tekst(TEXT("Les journalen"), 21, S.Blekk, 400), EKnapp::Sand, [this] { Spill->VisOverlegg(EOverlegg::Journal); }, EKeys::J, FMargin(20, 12))}, 16), 22);

	return SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(Kant, 30, 0, 0))[Topplinje()]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(Kant, 0, 0, Kant))[Panel(Del, Bredde)];
}

SGrensesnitt::FWidget SGrensesnitt::HosPasienten()
{
	const FWidget Hoyre = Spill->Skjerm == ESkjerm::Legen ? Begrunnelsen() : Spill->Skjerm == ESkjerm::Vurder ? Funnene() : Observasjoner();
	const ESkjerm V = Spill->Skjerm;
	const FWidget Nede = V == ESkjerm::Se ? Stedene()
		: V == ESkjerm::Maal ? Maalingen()
		: V == ESkjerm::Vurder ? Vurderingen()
		: V == ESkjerm::Tiltak ? Tiltakene()
		: V == ESkjerm::Isbar ? Isbaren()
		: V == ESkjerm::Legen ? Legen()
		: Samtalen();
	const TSharedRef<SVerticalBox> Venstre = SNew(SVerticalBox).Visibility(EVisibility::SelfHitTestInvisible);
	if (Spill->Okt->Fase() == EFase::Hos) Legg(Venstre, Faner());
	Legg(Venstre, Panel(Nede, Hovedbredde), 12);

	return SNew(SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(Kant, 30, 0, 0))[Topplinje()]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(FMargin(Kant, 0, 0, Kant))[Venstre]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0, 30, Kant, 0))[Panel(Hoyre, Sidebredde, FMargin(28, 24, 20, 24))];
}

SGrensesnitt::FWidget SGrensesnitt::Faner()
{
	const FStil& S = FStil::Hent();
	struct FFane { ESkjerm Skjerm; const TCHAR* Navn; const TCHAR* Ord; const TCHAR* Tast; FKey Hurtig; };
	const FFane Alle[] = {
		{ESkjerm::Se, TEXT("fane:se"), TEXT("Se"), TEXT("S"), EKeys::S},
		{ESkjerm::Samtale, TEXT("fane:samtale"), TEXT("Spør"), TEXT("P"), EKeys::P},
		{ESkjerm::Maal, TEXT("fane:maal"), TEXT("Mål"), TEXT("M"), EKeys::M},
		{ESkjerm::Tiltak, TEXT("fane:tiltak"), TEXT("Tiltak"), TEXT("T"), EKeys::T},
		{ESkjerm::Vurder, TEXT("fane:vurder"), TEXT("Vurder"), TEXT("V"), EKeys::V},
		{ESkjerm::Isbar, TEXT("fane:ring"), TEXT("Ring legen"), TEXT("R"), EKeys::R}};
	TArray<FWidget> Deler;
	for (const FFane& F : Alle)
	{
		const EKnapp Type = Spill->Skjerm == F.Skjerm ? EKnapp::Hoved : EKnapp::Mork;
		Deler.Add(Knapp(F.Navn, Rekke({Tastemerke(F.Tast, true), Tekst(F.Ord, 20, S.PaaMork, 200)}, 10), Type, [this, Ny = F.Skjerm] { Spill->GaaTil(Ny); }, F.Hurtig, FMargin(14, 8)));
	}
	// Tab går til neste fane
	Taster.Add(EKeys::Tab, [this]
	{
		const ESkjerm Runde[] = {ESkjerm::Se, ESkjerm::Samtale, ESkjerm::Maal, ESkjerm::Tiltak, ESkjerm::Vurder};
		int32 Naa = 0;
		for (int32 I = 0; I < 5; ++I) if (Runde[I] == Spill->Skjerm) Naa = I;
		Spill->GaaTil(Runde[(Naa + 1) % 5]);
	});
	return SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth()[Boks(Rekke(Deler, 6), S.Morkflate, FMargin(8, 7))];
}

SGrensesnitt::FWidget SGrensesnitt::Replikken(float Bredde, float Punkter)
{
	const FStil& S = FStil::Hent();
	const kjerne::Replikk& R = Spill->Okt->SisteReplikk();
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	const FString Hvem = R.Hvem == "parorende" ? TEXT("Pårørende svarer") : R.Hvem == "kollega" ? TEXT("Kollegaen svarer") : R.Hvem == "lege" ? TEXT("Legen svarer") : FString();
	if (!Hvem.IsEmpty()) Legg(Del, Tekst(Hvem, 19, S.Gronn, Bredde, ESkrift::Halvfet));

	// Hele replikken ligger usynlig under, så panelet har riktig høyde mens teksten skrives fram
	const FWidget Plass = Tekst(TEXT("«") + Str(R.Tekst) + TEXT("»"), Punkter, S.Blekk, Bredde, ESkrift::Pasient);
	Plass->SetVisibility(EVisibility::Hidden);
	Legg(Del, SNew(SOverlay)
		+ SOverlay::Slot()[Plass]
		+ SOverlay::Slot()
		[
			SNew(STextBlock)
			.Text_Lambda([this] { return FText::FromString(Spill->SynligReplikk()); })
			.Font(S.Skrift(ESkrift::Pasient, Punkter * Tekstskala))
			.ColorAndOpacity(FSlateColor(S.Blekk))
			.LineHeightPercentage(1.12f)
			.WrapTextAt(Bredde)
		]);
	if (!R.Anvisning.empty()) Legg(Del, Tekst(Str(R.Anvisning), 20, S.Dempet, Bredde), 8);
	return Del;
}

// ---------------------------------------------------------------- hos pasienten

SGrensesnitt::FWidget SGrensesnitt::Stedene()
{
	const kjerne::Okt& O = *Spill->Okt;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	const bool bValgt = Spill->ValgtSted >= 0 && Spill->ValgtSted < Antall(O.P.Ser);
	Legg(Del, Overskrift(bValgt ? Stedsnavn(Nr(O.P.Ser, Spill->ValgtSted).Sted) : TEXT("Hva vil du se nærmere på?"), Hovedtekst));
	if (bValgt) Legg(Del, Fagtekst(Nr(O.P.Ser, Spill->ValgtSted).Tekst, 23, Hovedtekst), 8);
	TArray<FWidget> Knapperad;
	for (int32 I = 0; I < Antall(O.P.Ser); ++I)
	{
		const EKnapp Type = I == Spill->ValgtSted ? EKnapp::Hoved : EKnapp::Sand;
		Knapperad.Add(Valgknapp(FString::Printf(TEXT("sted:%d"), I), Stedsnavn(Nr(O.P.Ser, I).Sted), (Hovedtekst - 20) / 3, Type,
			[this, I] { Spill->Okt->Se(I); Spill->ValgtSted = I; Spill->Endret(); }, Sifferet(I), O.HarSett(I) ? TEXT("Sett") : TEXT("")));
	}
	Legg(Del, Rutenett(Knapperad, 3, Hovedtekst), 18);
	return Del;
}

SGrensesnitt::FWidget SGrensesnitt::Samtalen()
{
	const kjerne::Okt& O = *Spill->Okt;
	constexpr float Rullbredde = Hovedtekst - 8.0f;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	Legg(Del, Replikken(Hovedtekst, 30));
	// Tastene 1 til 9 følger de første spørsmålene som ikke er stilt. Plassen til hvert spørsmål er fast.
	TArray<FWidget> Alle;
	int32 Neste = 0;
	for (int32 I = 0; I < Antall(O.P.Sporsmaal); ++I)
	{
		if (!O.KanSporres(I)) continue;
		const kjerne::Sporsmal& Q = Nr(O.P.Sporsmaal, I);
		const bool bSpurt = O.HarSpurt(I);
		FString Merke = Q.Hvem == "parorende" ? TEXT("Ring pårørende") : Q.Hvem == "kollega" ? TEXT("Spør en kollega") : TEXT("");
		if (bSpurt) Merke += Merke.IsEmpty() ? TEXT("Spurt") : TEXT(". Spurt");
		Alle.Add(Valgknapp(FString::Printf(TEXT("sporsmal:%d"), I), Str(Q.Tekst), (Rullbredde - 10) / 2, bSpurt ? EKnapp::Rad : EKnapp::Sand,
			[this, I] { Spill->Okt->Spor(I); Spill->Endret(); }, bSpurt ? EKeys::Invalid : Sifferet(Neste++), Merke));
	}
	Legg(Del, Rull(TEXT("sporsmal"), Rutenett(Alle, 2, Rullbredde), 330), 18);
	return Del;
}

SGrensesnitt::FWidget SGrensesnitt::Observasjoner()
{
	const FStil& S = FStil::Hent();
	const kjerne::Okt& O = *Spill->Okt;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	const int32 Sum = O.Poengsum();
	Legg(Del, SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().VAlign(VAlign_Center)[Overskrift(TEXT("Observasjoner"), 300, 25)]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
		[
			Tekst(Sum == kjerne::Okt::Ingen ? FString(TEXT("NEWS2")) : TEXT("NEWS2: ") + Tall(Sum), 21, Sum == kjerne::Okt::Ingen ? S.Dempet : S.Blekk, 300, Sum == kjerne::Okt::Ingen ? ESkrift::Vanlig : ESkrift::Halvfet)
		]);

	// NEWS2-målingene først, i fast rekkefølge, og så de andre
	TArray<int32> Rekkefolge;
	for (const kjerne::NewsRad& R : kjerne::NewsRader())
	{
		for (int32 I = 0; I < Antall(O.P.Maalinger); ++I) if (Nr(O.P.Maalinger, I).Id == R.Id) Rekkefolge.Add(I);
	}
	for (int32 I = 0; I < Antall(O.P.Maalinger); ++I) Rekkefolge.AddUnique(I);

	const TSharedRef<SVerticalBox> Rader = SNew(SVerticalBox);
	for (const int32 I : Rekkefolge)
	{
		const kjerne::Maaling& M = Nr(O.P.Maalinger, I);
		const kjerne::Avlesning* A = O.Avlest(M.Id);
		const kjerne::NewsRad* News = NewsRaden(M.Id);
		const FString Visning = A ? Str(A->V.Visning) : FString();
		const bool bLang = Visning.Len() > 9; // for eksempel svaret på en urinstiks, som får egen linje

		const TSharedRef<SVerticalBox> Venstre = SNew(SVerticalBox);
		Legg(Venstre, Tekst(Str(kjerne::Maalingsnavn(M.Id)), 20, S.Blekk, 300, ESkrift::Halvfet));
		if (bLang) Legg(Venstre, Tekst(Visning, 20, S.Blekk, 380, ESkrift::Halvfet), 1);
		else if (News) Legg(Venstre, Tekst(TEXT("0 poeng: ") + Str(News->Grenser[0]), 17, S.Dempet, 300), 1);

		const TSharedRef<SHorizontalBox> Rad = SNew(SHorizontalBox);
		Rad->AddSlot().VAlign(VAlign_Center)[Venstre];
		if (A && !bLang) Rad->AddSlot().AutoWidth().VAlign(VAlign_Center)[Rekke({Tekst(Visning, 28, S.Blekk, 260, ESkrift::Halvfet), Tekst(Str(M.Enhet), 17, S.Dempet, 90)}, 6)];
		if (!A) Rad->AddSlot().AutoWidth().VAlign(VAlign_Center)[Tekst(TEXT("Mål"), 19, S.Gronn, 80, ESkrift::Halvfet)];
		if (News)
		{
			const int32 Poeng = O.Poeng(M.Id);
			const bool bSatt = Poeng != kjerne::Okt::Ingen;
			const bool bFeil = bSatt && O.ErFeil(M.Id);
			Rad->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(14, 0, 0, 0))
			[
				SNew(SBox).WidthOverride(48.0f).HeightOverride(40.0f)
				[
					SNew(SBorder).BorderImage(bFeil ? &S.Feilflate : bSatt ? &S.Newsflate[Poeng] : &S.Tomflate).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(0))
					[
						Tekst(bSatt ? Tall(Poeng) : TEXT("?"), 20, bFeil ? S.Feil : bSatt ? S.Blekk : S.Dempet, 40, ESkrift::Halvfet)
					]
				]
			];
		}
		Legg(Rader, Strek(S.Linje));
		// Første trykk måler. Senere trykk viser målingen igjen.
		Legg(Rader, Knapp(FString::Printf(TEXT("maaling:%d"), I), Rad, EKnapp::Rad, [this, I, bMaalt = A != nullptr]
		{
			if (!bMaalt) { Spill->Maal(I); return; }
			Spill->GaaTil(ESkjerm::Maal);
			Spill->ValgtMaaling = I;
		}, EKeys::Invalid, FMargin(4, 7)));
	}
	Legg(Del, Rull(TEXT("observasjoner"), Rader, Hintet().empty() ? 920.0f : 780.0f), 10);
	Legg(Del, Hintboks(Sidetekst));
	return Del;
}

std::string SGrensesnitt::Hintet() const
{
	if (!Spill->Fremgang.Hint) return {};
	const ESkjerm V = Spill->Skjerm;
	return Spill->Okt->FinnHint(V == ESkjerm::Se ? "se" : V == ESkjerm::Maal ? "mal" : V == ESkjerm::Vurder ? "vurder" : V == ESkjerm::Tiltak ? "tiltak" : V == ESkjerm::Isbar ? "isbar" : "snakk");
}

SGrensesnitt::FWidget SGrensesnitt::Hintboks(float Bredde)
{
	const FStil& S = FStil::Hent();
	const std::string Hint = Hintet();
	if (Hint.empty()) return SNew(SBox);
	const TSharedRef<SVerticalBox> Linjer = SNew(SVerticalBox);
	Legg(Linjer, Tekst(TEXT("Hint"), 19, S.Blekk, Bredde - 36, ESkrift::Halvfet));
	Legg(Linjer, Fagtekst(Hint, 19, Bredde - 36), 2);
	return SNew(SBox).Padding(FMargin(0, 14, 8, 0))[Boks(Linjer, S.Lysflate, FMargin(18, 13))];
}

SGrensesnitt::FWidget SGrensesnitt::Maalingen()
{
	const FStil& S = FStil::Hent();
	const kjerne::Okt& O = *Spill->Okt;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	const int32 I = Spill->ValgtMaaling;
	const kjerne::Avlesning* A = I >= 0 && I < Antall(O.P.Maalinger) ? O.Avlest(Nr(O.P.Maalinger, I).Id) : nullptr;

	// Enter tar neste måling som mangler, så alt kan gjøres med tastaturet
	int32 Neste = INDEX_NONE;
	for (int32 J = Antall(O.P.Maalinger) - 1; J >= 0; --J) if (!O.Avlest(Nr(O.P.Maalinger, J).Id)) Neste = J;
	const auto NesteKnapp = [this, &S, &O, Neste]
	{
		return Knapp(TEXT("neste_maaling"), Rekke({Tastemerke(TEXT("Enter"), true), Tekst(TEXT("Mål neste: ") + Str(kjerne::Maalingsnavn(Nr(O.P.Maalinger, Neste).Id)), 20, S.PaaMork, 460, ESkrift::Halvfet)}, 12),
			EKnapp::Hoved, [this, Neste] { Spill->Maal(Neste); }, EKeys::Enter);
	};

	if (!A)
	{
		Legg(Del, Overskrift(TEXT("Hva vil du måle?"), Hovedtekst));
		Legg(Del, Tekst(TEXT("Trykk på en rad til høyre. Når du har målt, setter du NEWS2-poenget selv."), 21, S.Dempet, Hovedtekst), 8);
		if (Neste != INDEX_NONE) Legg(Del, Rekke({NesteKnapp()}, 0), 18);
		return Del;
	}

	const kjerne::Maaling& M = Nr(O.P.Maalinger, I);
	const kjerne::NewsRad* News = NewsRaden(M.Id);
	const int32 Mitt = O.Poeng(M.Id);
	const int32 Fasit = kjerne::NewsPoeng(M.Id, A->V);
	const bool bRiktig = Mitt == Fasit;
	Legg(Del, Overskrift(FString::Printf(TEXT("%s: %s %s"), *Str(kjerne::Maalingsnavn(M.Id)), *Str(A->V.Visning), *Str(M.Enhet)), Hovedtekst, 28));
	Legg(Del, Fagtekst(M.Slik, 20, Hovedtekst), 6);
	if (News)
	{
		Legg(Del, Overskrift(TEXT("Hvor mange NEWS2-poeng gir det?"), Hovedtekst, 21), 16);
		const FKey Poengtast[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three};
		TArray<FWidget> Valgene;
		for (int32 P = 0; P < 4; ++P)
		{
			const std::string& Grense = News->Grenser[static_cast<size_t>(P)];
			if (Grense.empty()) continue;
			const TSharedRef<SVerticalBox> Linjer = SNew(SVerticalBox);
			Legg(Linjer, Tekst(Tall(P) + TEXT(" poeng"), 20, S.Blekk, 180, ESkrift::Halvfet));
			Legg(Linjer, Tekst(Str(Grense), 17, S.Blekk, 180), 2);
			const FWidget Rad = Rekke({SNew(SBox).WidthOverride(34.0f).HeightOverride(34.0f)[Boks(SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[Tekst(Tall(P), 18, S.Blekk, 30, ESkrift::Halvfet)], S.Newsflate[P], FMargin(0))], Linjer}, 12);
			const FWidget Knappen = Knapp(FString::Printf(TEXT("poeng:%d"), P), Rad, Mitt == P ? EKnapp::Sand : EKnapp::Rad, [this, Id = M.Id, P] { Spill->Okt->SettPoeng(Id, P); Spill->Endret(); }, Poengtast[P], FMargin(10, 9));
			Valgene.Add(Boks(Knappen, S.Tomflate, FMargin(2)));
		}
		Legg(Del, Rutenett(Valgene, 4, Hovedtekst), 8);
		if (Mitt != kjerne::Okt::Ingen)
		{
			Legg(Del, Tekst(bRiktig ? TEXT("Riktig.") : TEXT("Ikke helt. Finn raden der verdien passer, og prøv igjen."), 21, bRiktig ? S.Gronn : S.Feil, Hovedtekst, ESkrift::Halvfet), 12);
		}
	}
	// Tolkningen røper poenget, så den vises først når poenget er riktig. Den gjelder verdien pasienten hadde først.
	if ((!News || bRiktig) && A->V.Visning == M.Maalt.Visning) Legg(Del, Fagtekst(M.Tolkning, 21, Hovedtekst), News ? 4 : 14);
	if (O.Poengsum() != kjerne::Okt::Ingen) Legg(Del, Tekst(Str(kjerne::NewsRaad(O.Poengsum(), O.HarTreer())), 21, S.Blekk, Hovedtekst, ESkrift::Halvfet), 10);

	TArray<FWidget> Bunn;
	if (Neste != INDEX_NONE) Bunn.Add(NesteKnapp());
	Bunn.Add(Knapp(TEXT("maal_igjen"), Rekke({Tekst(TEXT("Mål på nytt"), 20, S.Blekk, 300), Tekst(TEXT("Sist kl. ") + Str(kjerne::Okt::SomKlokke(A->Minutt)), 18, S.Dempet, 200)}, 12), EKnapp::Sand, [this, I] { Spill->Maal(I); }));
	Legg(Del, Rekke(Bunn, 12), 18);
	return Del;
}

SGrensesnitt::FWidget SGrensesnitt::Funnene()
{
	const FStil& S = FStil::Hent();
	const kjerne::Okt& O = *Spill->Okt;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	Legg(Del, Overskrift(TEXT("Dette har du funnet"), Sidetekst, 25));
	const TSharedRef<SVerticalBox> Rader = SNew(SVerticalBox);
	if (O.Poengsum() != kjerne::Okt::Ingen)
	{
		Legg(Rader, Tekst(TEXT("NEWS2: ") + Tall(O.Poengsum()), 21, S.Blekk, Sidetekst, ESkrift::Halvfet));
		Legg(Rader, Tekst(Str(kjerne::NewsRaad(O.Poengsum(), O.HarTreer())), 19, S.Dempet, Sidetekst), 2);
	}
	else Legg(Rader, Tekst(TEXT("NEWS2 er ikke ferdig utfylt."), 19, S.Dempet, Sidetekst));
	for (const std::string& Id : O.FunnIRekkefolge())
	{
		Legg(Rader, Strek(S.Linje), 9);
		Legg(Rader, Fagtekst(kjerne::FinnId(O.P.AlleFunn, Id)->Tekst, 20, Sidetekst), 9);
	}
	if (O.FunnIRekkefolge().empty()) Legg(Rader, Tekst(TEXT("Ingenting ennå. Se, spør og mål først."), 20, S.Blekk, Sidetekst), 12);
	Legg(Del, Rull(TEXT("funn"), Rader, 780), 12);
	Legg(Del, Hintboks(Sidetekst));
	return Del;
}

SGrensesnitt::FWidget SGrensesnitt::Vurderingen()
{
	const FStil& S = FStil::Hent();
	const kjerne::Okt& O = *Spill->Okt;
	constexpr float Halv = (Hovedtekst - 28.0f) / 2;
	const TSharedRef<SVerticalBox> Mistanke = SNew(SVerticalBox);
	Legg(Mistanke, Overskrift(TEXT("Hva mistenker du?"), Halv));
	int32 Tast = 0;
	for (const int I : O.Mistankerekke())
	{
		Legg(Mistanke, Valgknapp(FString::Printf(TEXT("mistanke:%d"), I), Str(Nr(O.P.Mistanke, I).Tekst), Halv, I == O.ValgtMistanke() ? EKnapp::Hoved : EKnapp::Sand,
			[this, I] { Spill->Okt->VelgMistanke(I); Spill->Endret(); }, Sifferet(Tast++)), 10);
	}
	const TSharedRef<SVerticalBox> Hast = SNew(SVerticalBox);
	Legg(Hast, Overskrift(TEXT("Hva gjør du, og hvor raskt?"), Halv));
	for (int32 I = 0; I < Antall(O.P.Hast); ++I)
	{
		Legg(Hast, Valgknapp(FString::Printf(TEXT("hast:%d"), I), Str(Nr(O.P.Hast, I).Tekst), Halv, I == O.ValgtHast() ? EKnapp::Hoved : EKnapp::Sand,
			[this, I] { Spill->Okt->VelgHast(I); Spill->Endret(); }, Sifferet(Tast++)), 10);
	}
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	if (!Spill->Beskjed.IsEmpty()) Legg(Del, SNew(SBox).Padding(FMargin(0, 0, 0, 14))[Tekst(Spill->Beskjed, 20, S.Feil, Hovedtekst, ESkrift::Halvfet)]);
	Legg(Del, SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[Mistanke]
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(28, 0, 0, 0))[Hast]);
	if (O.KanRinge())
	{
		Legg(Del, Tekst(TEXT("Gjør tiltakene du mener er riktige før du ringer. Etterpå kan du ikke gå tilbake til pasienten."), 19, S.Dempet, Hovedtekst), 16);
		Legg(Del, Rekke({Knapp(TEXT("ring"), Rekke({Tastemerke(TEXT("Enter"), true), Tekst(TEXT("Ring legen"), 21, S.PaaMork, 300, ESkrift::Halvfet)}, 12), EKnapp::Hoved, [this] { Spill->GaaTil(ESkjerm::Isbar); }, EKeys::Enter)}, 0), 12);
	}
	return Del;
}

SGrensesnitt::FWidget SGrensesnitt::Tiltakene()
{
	const FStil& S = FStil::Hent();
	const kjerne::Okt& O = *Spill->Okt;
	constexpr float Rullbredde = Hovedtekst - 8.0f;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	if (!Spill->Beskjed.IsEmpty()) Legg(Del, Tekst(Spill->Beskjed, 21, S.Feil, Hovedtekst, ESkrift::Halvfet));
	else if (!O.SisteEndring().empty())
	{
		Legg(Del, Replikken(Hovedtekst, 26));
		Legg(Del, Fagtekst(O.SisteEndring(), 20, Hovedtekst), 8);
	}
	else Legg(Del, Overskrift(TEXT("Hva gjør du mens du venter på hjelp?"), Hovedtekst));
	TArray<FWidget> Alle;
	int32 Neste = 0;
	for (const int I : O.Tiltaksrekke())
	{
		const bool bGjort = O.HarGjort(I);
		Alle.Add(Valgknapp(FString::Printf(TEXT("tiltak:%d"), I), Str(Nr(O.P.AlleTiltak, I).Tekst), (Rullbredde - 10) / 2, bGjort ? EKnapp::Rad : EKnapp::Sand,
			[this, I] { Spill->Beskjed = Str(Spill->Okt->Utfor(I)); Spill->Endret(); }, bGjort ? EKeys::Invalid : Sifferet(Neste++), bGjort ? TEXT("Gjort") : TEXT("")));
	}
	Legg(Del, Rull(TEXT("tiltak"), Rutenett(Alle, 2, Rullbredde), 390), 18);
	return Del;
}

// ---------------------------------------------------------------- legen

SGrensesnitt::FWidget SGrensesnitt::Isbaren()
{
	const FStil& S = FStil::Hent();
	const kjerne::Okt& O = *Spill->Okt;
	struct FBokstav { const TCHAR* Navn; const TCHAR* Sporsmal; };
	const FBokstav Bokstaver[] = {
		{TEXT("Identifikasjon"), TEXT("Hvem er du, og hvem gjelder det?")},
		{TEXT("Situasjon"), TEXT("Hva skjer nå?")},
		{TEXT("Bakgrunn"), TEXT("Hva må legen vite om pasienten?")},
		{TEXT("Aktuell tilstand"), TEXT("Hva har du målt, og hva tror du?")},
		{TEXT("Råd"), TEXT("Hva ber du om?")}};
	const int32 Naa = O.IsbarNr();
	const TSharedRef<SHorizontalBox> Stige = SNew(SHorizontalBox);
	for (int32 I = 0; I < 5; ++I)
	{
		const bool bNaa = I == Naa;
		Stige->AddSlot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
		[
			SNew(SBox).WidthOverride(44.0f).HeightOverride(44.0f)
			[
				SNew(SBorder).BorderImage(I < Naa ? &S.Lysflate : bNaa ? &S.Morkflate : &S.Tomflate).HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(FMargin(0))
				[
					Tekst(FString::Chr(TEXT("ISBAR")[I]), 21, bNaa ? S.PaaMork : S.Blekk, 40, ESkrift::Halvfet)
				]
			]
		];
	}
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	Legg(Del, Stige);
	Legg(Del, Overskrift(FString::Printf(TEXT("%s: %s"), Bokstaver[Naa].Navn, Bokstaver[Naa].Sporsmal), Hovedtekst), 14);
	int32 Tast = 0;
	for (const int I : O.Isbarrekke(Naa))
	{
		Legg(Del, Valgknapp(FString::Printf(TEXT("isbar:%d"), I), Str(Nr(Nr(O.P.Isbar, Naa), I).Tekst), Hovedtekst, EKnapp::Sand, [this, I]
		{
			Spill->Okt->VelgIsbar(I);
			if (Spill->Okt->Fase() == EFase::Legen) Spill->Skjerm = ESkjerm::Legen;
			Spill->Endret();
		}, Sifferet(Tast++)), 10);
	}
	return Del;
}

SGrensesnitt::FWidget SGrensesnitt::Legen()
{
	const FStil& S = FStil::Hent();
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	Legg(Del, Replikken(Hovedtekst, 25));
	Legg(Del, Rekke({Knapp(TEXT("tilbakemelding"), Rekke({Tastemerke(TEXT("Enter"), true), Tekst(TEXT("Se tilbakemeldingen"), 21, S.PaaMork, 400, ESkrift::Halvfet)}, 12), EKnapp::Hoved, [this] { Spill->Avslutt(); }, EKeys::Enter)}, 0), 20);
	return Del;
}

SGrensesnitt::FWidget SGrensesnitt::Begrunnelsen()
{
	const FStil& S = FStil::Hent();
	const kjerne::Pasient& P = Spill->Okt->P;
	const TSharedRef<SVerticalBox> Rader = SNew(SVerticalBox);
	Legg(Rader, Overskrift(TEXT("Dette pekte i riktig retning"), Sidetekst));
	for (const std::string& Id : P.TalerFor)
	{
		Legg(Rader, Strek(S.Linje), 9);
		Legg(Rader, Fagtekst(kjerne::FinnId(P.AlleFunn, Id)->Tekst, 20, Sidetekst), 9);
	}
	if (!P.TalerMot.empty()) Legg(Rader, Overskrift(TEXT("Dette svekket andre forklaringer"), Sidetekst), 26);
	for (const kjerne::Motfunn& M : P.TalerMot)
	{
		Legg(Rader, Strek(S.Linje), 9);
		Legg(Rader, Tekst(Str(kjerne::FinnId(P.AlleFunn, M.Funn)->Tekst), 20, S.Gronn, Sidetekst, ESkrift::Halvfet), 9);
		Legg(Rader, Fagtekst(M.Hva, 20, Sidetekst), 2);
	}
	return Rull(TEXT("begrunnelse"), Rader, 940);
}

// ---------------------------------------------------------------- tilbakemelding

SGrensesnitt::FWidget SGrensesnitt::Punktliste(const std::vector<kjerne::Punkt>& Punkter, const FLinearColor& Farge, float Bredde)
{
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	for (const kjerne::Punkt& P : Punkter)
	{
		Legg(Del, Strek(FStil::Hent().Linje), 12);
		Legg(Del, Tekst(Str(P.Tittel), 20, Farge, Bredde, ESkrift::Halvfet), 12);
		Legg(Del, Fagtekst(P.Tekst, 20, Bredde), 2);
	}
	return Del;
}

SGrensesnitt::FWidget SGrensesnitt::Tilbakemeldingen()
{
	const FStil& S = FStil::Hent();
	const kjerne::Tilbakemelding& T = Spill->Resultat;
	const kjerne::Pasient& P = Spill->Okt->P;
	constexpr float Side = 1620.0f, Inni = Side - 104.0f, Mork = 430.0f, Spalte = (Inni - Mork - 88.0f - 8.0f) / 2;

	const TSharedRef<SVerticalBox> Topp = SNew(SVerticalBox);
	Legg(Topp, Overskrift(Str(T.Tittel), Inni, 38));
	Legg(Topp, Tekst(FString::Printf(TEXT("Du fikk med deg %d %% av det viktigste."), T.Prosent), 21, S.Dempet, Inni), 6);

	const TSharedRef<SVerticalBox> Bra = SNew(SVerticalBox);
	Legg(Bra, Overskrift(TEXT("Dette fanget du opp"), Spalte));
	Legg(Bra, T.Fanget.empty() ? Tekst(TEXT("Ingenting denne gangen. Prøv igjen, og se, spør og mål før du ringer."), 20, S.Blekk, Spalte) : Punktliste(T.Fanget, S.Gronn, Spalte), 6);

	const TSharedRef<SVerticalBox> Laer = SNew(SVerticalBox);
	if (!T.Feil.empty())
	{
		Legg(Laer, Overskrift(TEXT("Dette kan du gjøre annerledes"), Spalte));
		Legg(Laer, Punktliste(T.Feil, S.Feil, Spalte), 6);
	}
	if (!T.Glipp.empty())
	{
		Legg(Laer, Overskrift(TEXT("Dette gikk du glipp av"), Spalte), T.Feil.empty() ? 0.0f : 28.0f);
		Legg(Laer, Punktliste(T.Glipp, S.Feil, Spalte), 6);
	}
	const TSharedRef<SVerticalBox> Husk = SNew(SVerticalBox);
	Legg(Husk, Overskrift(TEXT("Husk"), Spalte - 40, 21));
	for (const std::string& H : P.Husk) Legg(Husk, Fagtekst(H, 20, Spalte - 40), 6);
	Legg(Laer, Boks(Husk, S.Lysflate, FMargin(20, 16)), T.Feil.empty() && T.Glipp.empty() ? 0.0f : 24.0f);

	const float Morktekst = Mork - 56.0f;
	const TSharedRef<SVerticalBox> News = SNew(SVerticalBox);
	Legg(News, Tekst(TEXT("NEWS2 da du kom"), 21, S.DempetPaaMork, Morktekst));
	Legg(News, Rekke({Tekst(Tall(T.Newssum), 76, S.PaaMork, 120, ESkrift::Halvfet), Tekst(Str(T.Newsraad), 20, S.PaaMork, Morktekst - 130)}, 18), 2);
	for (const kjerne::NewsLinje& N : T.News)
	{
		Legg(News, Strek(S.LinjePaaMork), 7);
		Legg(News, SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()[Tekst(Str(kjerne::Maalingsnavn(N.Id)) + TEXT(", ") + Str(N.Visning), 19, S.PaaMork, Morktekst - 40)]
			+ SHorizontalBox::Slot().AutoWidth()[Tekst(Tall(N.Poeng), 19, S.PaaMork, 40, ESkrift::Halvfet)], 7);
	}
	const TSharedRef<SVerticalBox> Kilder = SNew(SVerticalBox);
	Legg(Kilder, Overskrift(TEXT("Kilder"), Mork, 21));
	for (const std::string& Id : T.Kilder)
	{
		const kjerne::Kilde* K = kjerne::FinnId(Spill->Kilder, Id);
		if (!K) continue;
		const FString Adresse = Str(K->Url);
		Legg(Kilder, Knapp(TEXT("kilde:") + Str(Id), Tekst(Kildenavn(Spill->Kilder, Id), 17, S.Gronn, Mork - 24), EKnapp::Rad, [Adresse]
		{
			if (Adresse.StartsWith(TEXT("https://"))) FPlatformProcess::LaunchURL(*Adresse, nullptr, nullptr);
		}, EKeys::Invalid, FMargin(8, 5)), 2);
	}
	const TSharedRef<SVerticalBox> Hoyre = SNew(SVerticalBox);
	Legg(Hoyre, Boks(News, S.Morkflate, FMargin(28, 22)));
	Legg(Hoyre, Kilder, 20);

	const TSharedRef<SVerticalBox> Alt = SNew(SVerticalBox);
	if (!T.Alvorlig.empty())
	{
		// Det som kunne skadet pasienten, kommer alltid først
		const TSharedRef<SVerticalBox> Viktigst = SNew(SVerticalBox);
		Legg(Viktigst, Overskrift(TEXT("Viktigst å lære: dette kunne skadet pasienten"), Inni - 60));
		Legg(Viktigst, Punktliste(T.Alvorlig, S.Feil, Inni - 60), 0);
		Legg(Alt, SNew(SBox).Padding(FMargin(0, 0, 0, 26))[Boks(Viktigst, S.Feilflate, FMargin(26, 20))]);
	}
	const TSharedRef<SVerticalBox> Kropp = SNew(SVerticalBox);
	Legg(Kropp, Overskrift(TEXT("Hva skjedde i kroppen?"), Inni - 8));
	Legg(Kropp, Fagtekst(P.Forklaring, 21, Inni - 8), 6);
	Legg(Alt, SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(Spalte)[Bra]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(44, 0))[SNew(SBox).WidthOverride(Spalte)[Laer]]
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(Mork)[Hoyre]]);
	Legg(Alt, Kropp, 30);

	const FWidget Bunn = Rekke({
		Knapp(TEXT("ny_pasient"), Rekke({Tastemerke(TEXT("Enter"), true), Tekst(TEXT("Velg ny pasient"), 21, S.PaaMork, 300, ESkrift::Halvfet)}, 12), EKnapp::Hoved, [this] { Spill->TilValg(); }, EKeys::Enter),
		Knapp(TEXT("prov_igjen"), Rekke({Tastemerke(TEXT("P"), false), Tekst(TEXT("Prøv igjen"), 21, S.Blekk, 300)}, 12), EKnapp::Sand, [this] { Rulling.Reset(); Spill->StartPasient(Spill->Pasientnr); }, EKeys::P)}, 14);
	Taster.Add(EKeys::O, [this] { Spill->VisOverlegg(EOverlegg::Ordliste); });
	Taster.Add(EKeys::Escape, [this] { Spill->VisOverlegg(EOverlegg::Pause); });

	const TSharedRef<SVerticalBox> Ark = SNew(SVerticalBox);
	Legg(Ark, Topp);
	Ark->AddSlot().FillHeight(1.0f).Padding(FMargin(0, 24, 0, 22))[Rull(TEXT("tilbake"), Alt, 2000)];
	Legg(Ark, Bunn);
	return SNew(SBox).HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).HeightOverride(980.0f)[Panel(Ark, Side, FMargin(52, 40, 44, 36))]];
}

// ---------------------------------------------------------------- vinduer over skjermen

SGrensesnitt::FWidget SGrensesnitt::Overlegget()
{
	const FWidget Vindu = Spill->Overlegg == EOverlegg::Journal ? Journalen() : Spill->Overlegg == EOverlegg::Ordliste ? Ordlisten() : Pausen();
	Taster.Add(EKeys::Escape, [this] { Spill->VisOverlegg(EOverlegg::Ingen); });
	return SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SImage).Image(&FStil::Hent().Slor)]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[Vindu];
}

SGrensesnitt::FWidget SGrensesnitt::Journalen()
{
	const FStil& S = FStil::Hent();
	const kjerne::Pasient& P = Spill->Okt->P;
	constexpr float Bredde = 860.0f;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	const auto Avsnitt = [this, &Del](const TCHAR* Tittel, const std::string& Ord)
	{
		Legg(Del, Overskrift(Tittel, Bredde, 21), 20);
		Legg(Del, Fagtekst(Ord, 21, Bredde), 4);
	};
	Legg(Del, Overskrift(FString::Printf(TEXT("Journal: %s, %d år, rom %s"), *Str(P.Navn), P.Alder, *Str(P.Rom)), Bredde, 28));
	Avsnitt(TEXT("Slik er det til vanlig"), P.Vanlig);
	Legg(Del, Overskrift(TEXT("Kjente sykdommer"), Bredde, 21), 20);
	for (const std::string& D : P.Diagnoser) Legg(Del, Fagtekst(D, 21, Bredde), 4);
	Legg(Del, Overskrift(TEXT("Faste medisiner"), Bredde, 21), 20);
	for (const kjerne::Medisin& M : P.Medisiner)
	{
		Legg(Del, Tekst(Str(M.Navn), 21, S.Gronn, Bredde, ESkrift::Halvfet), 6);
		Legg(Del, Fagtekst(M.Hvorfor, 20, Bredde), 1);
	}
	Avsnitt(TEXT("Allergier"), P.Allergier);
	Avsnitt(TEXT("Fra nattevakten"), P.Rapport);

	const TSharedRef<SVerticalBox> Vindu = SNew(SVerticalBox);
	Legg(Vindu, Rull(TEXT("journal"), Del, 780));
	Legg(Vindu, Rekke({Knapp(TEXT("lukk"), Rekke({Tastemerke(TEXT("Esc"), true), Tekst(TEXT("Lukk"), 21, S.PaaMork, 200, ESkrift::Halvfet)}, 12), EKnapp::Hoved, [this] { Spill->VisOverlegg(EOverlegg::Ingen); }, EKeys::J)}, 0), 22);
	return Panel(Vindu, Bredde + 88, FMargin(44, 36, 36, 32));
}

SGrensesnitt::FWidget SGrensesnitt::Ordlisten()
{
	const FStil& S = FStil::Hent();
	constexpr float Venstre = 330.0f, Hoyre = 700.0f;
	TArray<int32> Rekkefolge;
	for (int32 I = 0; I < Antall(Spill->Ordliste); ++I) Rekkefolge.Add(I);
	Rekkefolge.Sort([this](int32 A, int32 B) { return Str(Nr(Spill->Ordliste, A).Navn).Compare(Str(Nr(Spill->Ordliste, B).Navn), ESearchCase::IgnoreCase) < 0; });
	if (Spill->ValgtOrd == INDEX_NONE && Rekkefolge.Num() > 0) Spill->ValgtOrd = Rekkefolge[0];

	const TSharedRef<SVerticalBox> Liste = SNew(SVerticalBox);
	for (const int32 I : Rekkefolge)
	{
		const bool bValgt = I == Spill->ValgtOrd;
		Legg(Liste, Knapp(FString::Printf(TEXT("ord:%d"), I), Tekst(Str(Nr(Spill->Ordliste, I).Navn), 20, bValgt ? S.PaaMork : S.Blekk, Venstre - 30), bValgt ? EKnapp::Hoved : EKnapp::Rad, [this, I] { Spill->VisOrd(I); }, EKeys::Invalid, FMargin(12, 7)), 2);
	}
	// Pil opp og ned blar i listen
	const int32 Sted = Rekkefolge.IndexOfByKey(Spill->ValgtOrd);
	if (Rekkefolge.IsValidIndex(Sted + 1)) Taster.Add(EKeys::Down, [this, I = Rekkefolge[Sted + 1]] { Spill->VisOrd(I); });
	if (Rekkefolge.IsValidIndex(Sted - 1)) Taster.Add(EKeys::Up, [this, I = Rekkefolge[Sted - 1]] { Spill->VisOrd(I); });

	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	if (Spill->ValgtOrd >= 0 && Spill->ValgtOrd < Antall(Spill->Ordliste))
	{
		const kjerne::Ord& O = Nr(Spill->Ordliste, Spill->ValgtOrd);
		Legg(Del, Overskrift(Str(O.Navn), Hoyre, 32));
		FString Ogsa;
		for (const std::string& A : O.Ogsa) Ogsa += (Ogsa.IsEmpty() ? TEXT("Også kalt ") : TEXT(", ")) + Str(A);
		if (!Ogsa.IsEmpty()) Legg(Del, Tekst(Ogsa, 19, S.Dempet, Hoyre), 6);
		Legg(Del, Tekst(Str(O.Forklaring), 23, S.Blekk, Hoyre), 16);
		if (!O.Normalt.empty())
		{
			const TSharedRef<SVerticalBox> Normalt = SNew(SVerticalBox);
			Legg(Normalt, Overskrift(TEXT("Vanlige verdier"), Hoyre - 40, 20));
			Legg(Normalt, Tekst(Str(O.Normalt), 21, S.Blekk, Hoyre - 40), 2);
			Legg(Del, Boks(Normalt, S.Lysflate, FMargin(20, 14)), 18);
		}
		Legg(Del, Tekst(TEXT("Kilde: ") + Kildenavn(Spill->Kilder, O.Kilde), 17, S.Dempet, Hoyre), 18);
	}
	const TSharedRef<SVerticalBox> Vindu = SNew(SVerticalBox);
	Legg(Vindu, Overskrift(TEXT("Ordliste"), 400, 28));
	Legg(Vindu, SNew(SBox).HeightOverride(700.0f)[SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(Venstre + 8)[Rull(TEXT("ordliste"), Liste, 700)]]
		+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(40, 0, 0, 0))[Del]], 18);
	Legg(Vindu, Rekke({Knapp(TEXT("lukk"), Rekke({Tastemerke(TEXT("Esc"), true), Tekst(TEXT("Lukk"), 21, S.PaaMork, 200, ESkrift::Halvfet)}, 12), EKnapp::Hoved, [this] { Spill->VisOverlegg(EOverlegg::Ingen); }, EKeys::O)}, 0), 22);
	return Panel(Vindu, Venstre + Hoyre + 48 + 88, FMargin(44, 36));
}

SGrensesnitt::FWidget SGrensesnitt::Pausen()
{
	constexpr float Bredde = 460.0f;
	const TSharedRef<SVerticalBox> Del = SNew(SVerticalBox);
	const TCHAR* Storrelser[] = {TEXT("vanlig"), TEXT("stor"), TEXT("størst")};
	Legg(Del, Overskrift(TEXT("Meny"), Bredde, 30));
	Legg(Del, Valgknapp(TEXT("fortsett"), TEXT("Fortsett"), Bredde, EKnapp::Hoved, [this] { Spill->VisOverlegg(EOverlegg::Ingen); }, EKeys::One), 18);
	Legg(Del, Valgknapp(TEXT("tekst"), FString(TEXT("Tekststørrelse: ")) + Storrelser[Spill->Fremgang.Tekststorrelse], Bredde, EKnapp::Sand, [this]
	{
		Spill->Fremgang.Tekststorrelse = (Spill->Fremgang.Tekststorrelse + 1) % 3;
		Spill->Lagre();
		Spill->Endret();
	}, EKeys::Two), 10);
	Legg(Del, Valgknapp(TEXT("hint"), Spill->Fremgang.Hint ? TEXT("Hint: på") : TEXT("Hint: av"), Bredde, EKnapp::Sand, [this]
	{
		Spill->Fremgang.Hint = !Spill->Fremgang.Hint;
		Spill->Lagre();
		Spill->Endret();
	}, EKeys::Three), 10);
	if (Spill->Okt) Legg(Del, Valgknapp(TEXT("til_valg"), TEXT("Tilbake til pasientvalg"), Bredde, EKnapp::Sand, [this] { Spill->TilValg(); }, EKeys::Four), 10);
	Legg(Del, Valgknapp(TEXT("avslutt"), TEXT("Avslutt spillet"), Bredde, EKnapp::Sand, [this] { Spill->bAvslutt = true; }, EKeys::Five), 10);
	return Panel(Del, Bredde + 72, FMargin(36, 32));
}
