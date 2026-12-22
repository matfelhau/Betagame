#include "Maskin.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace kjerne
{
namespace
{
constexpr int LinjeHoyde = 38;                 // oppgavelinjen
constexpr int LagLinje = 100, LagMeny = 200, LagDialog = 300;
constexpr int TittelH = 24;
const double Minutter[] = {0, 1, 6, 30};       // spillminutter per sekund for hver fart
constexpr EProgram Alle[] = {EProgram::Megler, EProgram::Nyheter, EProgram::Epost, EProgram::Butikk};
const char* Navn[] = {"Broker", "Market Post", "Mail", "Store"};
EBilde IkonL(int I) { return static_cast<EBilde>(static_cast<int>(EBilde::Megler) + 2 * I); }
EBilde IkonS(int I) { return static_cast<EBilde>(static_cast<int>(EBilde::MeglerS) + 2 * I); }
}

std::string Tall(double V, int Des)
{
	char B[64];
	std::snprintf(B, sizeof B, "%.*f", Des, std::fabs(V));
	std::string S = B;
	size_t P = S.find('.');
	if (P != std::string::npos) S[P] = '.'; else P = S.size();
	for (int I = static_cast<int>(P) - 3; I > 0; I -= 3) S.insert(static_cast<size_t>(I), ",");
	if (V < 0 && S.find_first_of("123456789") != std::string::npos) S = "-" + S;
	return S;
}
std::string Dollar(double V)
{
	const std::string S = Tall(V);
	return S[0] == '-' ? "-$" + S.substr(1) : "$" + S;
}
std::string Prosent(double A)
{
	const std::string S = Tall(A * 100, 1);
	return (S[0] != '-' && S != "0.0" ? "+" : "") + S + "%";
}

// ---------------------------------------------------------------- oppsett

void Maskin::Nullstill()
{
	Vinduer[0] = {"Broker", EBilde::MeglerS, {104, 14, 904, 700}, {}, 700, 500, false, false, false};
	Vinduer[1] = {"The Market Post", EBilde::NyheterS, {150, 60, 760, 560}, {}, 560, 360, false, false, false};
	Vinduer[2] = {"Mail", EBilde::EpostS, {200, 90, 700, 540}, {}, 480, 360, false, false, false};
	Vinduer[3] = {"Store", EBilde::ButikkS, {170, 70, 740, 520}, {}, 560, 400, false, false, false};
	Rekke.clear(); Dialoger.clear(); Hendelser.clear();
	Hoyreklikk = Meny(); Ballong = Sprett();
	StartAapen = Ned = Spoler = DraGraf = false;
	DraVindu = StrekkVindu = -1; DraLinje = 0;
	Fart = FartFoer = 1; Rest = 0;
	Valgt = 0; Antall = 10; NyValgt = PostValgt = -1; NyRull = PostRull = 0;
	Status.clear(); YInstr = -1;
	SettNyheter = M.Nyheter.size(); SettPost = M.Post.size();
	Folg = true;
	SettUtsnitt(1);
	Aapne(EProgram::Megler);
}

void Maskin::Start(uint64_t Fro, bool Hopp)
{
	M.NyttSpill(Fro);
	Nullstill();
	SettPost = 0; // velkomsten skal sprette opp
	OppstartTid = Hopp ? 0 : 5.0;
	if (!Hopp) Lyder.push_back(ELyd::Oppstart);
}
bool Maskin::Fortsett(const std::vector<uint8_t>& D)
{
	if (!M.Last(D)) return false;
	Nullstill();
	OppstartTid = 5.0;
	Lyder.push_back(ELyd::Oppstart);
	return true;
}

void Maskin::Si(const std::string& Ti, const std::string& Tk, int Type, int I)
{
	Dialoger.push_back({Ti, Tk, Type, I});
	Lyder.push_back(ELyd::Beskjed);
}

void Maskin::Aapne(EProgram P)
{
	const int I = static_cast<int>(P);
	Vindu& V = Vinduer[I];
	if (!V.Aapen)
	{
		int N = 0;
		for (const Vindu& W : Vinduer) N += W.Aapen;
		if (N >= 2 && !M.Har(EOppgradering::Minne))
		{
			Dialoger.push_back({"Not enough memory", "Your computer can only run two programs at a time. Close one of them first. You can buy more memory in the Store.", 0, -1});
			Lyder.push_back(ELyd::Feil);
			return;
		}
		V.Aapen = true;
	}
	V.Nede = false;
	Rekke.erase(std::remove(Rekke.begin(), Rekke.end(), I), Rekke.end());
	Rekke.push_back(I);
	if (P == EProgram::Nyheter && NyValgt < 0 && !M.Nyheter.empty()) NyValgt = static_cast<int>(M.Nyheter.size()) - 1;
	if (P == EProgram::Epost && PostValgt < 0 && !M.Post.empty()) PostValgt = static_cast<int>(M.Post.size()) - 1;
}

// ---------------------------------------------------------------- mus

int Maskin::LagUnder(int X, int Y) const
{
	if (!Dialoger.empty()) return LagDialog;
	if (Hoyreklikk.Aapen || StartAapen) return LagMeny;
	if (Y >= SkjermH - LinjeHoyde) return LagLinje;
	for (size_t K = Rekke.size(); K-- > 0;)
	{
		const Vindu& V = Vinduer[Rekke[K]];
		if (V.Aapen && !V.Nede && V.R.Inni(X, Y)) return 1 + Rekke[K];
	}
	return 0;
}
bool Maskin::Over(const Rekt& R) const { return Lag == VarmtLag && R.Inni(Mx, My) && L.Klippet().Inni(Mx, My); }
bool Maskin::Trykket(const Rekt& R) const { return NyNed && Over(R); }
bool Maskin::Holdt(const Rekt& R) const { return Ned && TrykkLag == Lag && R.Inni(Tx, Ty) && Over(R); }
bool Maskin::Klikket(const Rekt& R) const { return NyOpp && TrykkLag == Lag && R.Inni(Tx, Ty) && Over(R); }

// ---------------------------------------------------------------- byggeklosser

void Maskin::Hevet(const Rekt& R, uint32_t F, bool Inn)
{
	L.Fyll(R, F);
	const uint32_t A = Inn ? T.Mork : T.Lys, B = Inn ? T.Lys : T.Mork;
	L.Fyll({R.X, R.Y, R.B, 1}, A); L.Fyll({R.X, R.Y, 1, R.H}, A);
	L.Fyll({R.X, R.Y + R.H - 1, R.B, 1}, B); L.Fyll({R.X + R.B - 1, R.Y, 1, R.H}, B);
	const Rekt I = R.Krymp(1);
	if (!Inn) { L.Fyll({I.X, I.Y + I.H - 1, I.B, 1}, T.Skygge); L.Fyll({I.X + I.B - 1, I.Y, 1, I.H}, T.Skygge); }
	else { L.Fyll({I.X, I.Y, I.B, 1}, T.Skygge); L.Fyll({I.X, I.Y, 1, I.H}, T.Skygge); }
}
void Maskin::Senket(const Rekt& R, uint32_t F) { Hevet(R, F, true); }

bool Maskin::Knapp(const Rekt& R, const std::string& Tk, bool Vlg, bool Paa, uint32_t F, uint32_t Tf, ESkrift S)
{
	const bool Inn = Vlg || (Paa && Holdt(R));
	uint32_t Fl = F ? F : Vlg ? Bland(T.Flate, T.Lys, 0.6) : T.Flate;
	if (Paa && !Inn && Over(R)) Fl = Bland(Fl, T.Lys, 0.35);
	if (!Paa && F) Fl = Bland(F, T.Flate, 0.75);
	Hevet(R, Fl, Inn);
	if (!Paa) L.TekstM(S, {R.X + 1, R.Y + 1, R.B, R.H}, Tk, T.Lys);
	L.TekstM(S, {R.X + (Inn ? 1 : 0), R.Y + (Inn ? 1 : 0), R.B, R.H}, Tk, Paa ? (Tf ? Tf : T.Blekk) : T.Skygge);
	const bool K = Paa && Klikket(R);
	if (K) Lyder.push_back(ELyd::Klikk);
	return K;
}

void Maskin::Rullefelt(const Rekt& R, int& Rull, int Tot)
{
	const int Maks = std::max(0, Tot - R.H);
	const Rekt Spor{R.X + R.B - 16, R.Y, 16, R.H};
	if (Hjul && Over(R)) Rull -= Hjul * 48;
	Rull = std::clamp(Rull, 0, Maks);
	L.Overgang(Spor, T.Flate, T.Lys);
	if (Maks <= 0) return;
	const int H = std::max(28, R.H * R.H / Tot);
	if (Ned && TrykkLag == Lag && Spor.Inni(Tx, Ty))
		Rull = std::clamp(static_cast<int>(static_cast<double>(My - R.Y - H / 2) / std::max(1, R.H - H) * Maks), 0, Maks);
	Hevet({Spor.X, R.Y + static_cast<int>(static_cast<double>(R.H - H) * Rull / Maks), 16, H}, T.Flate);
}

// ---------------------------------------------------------------- hovedløkke

void Maskin::Oppdater(double Dt)
{
	Klokke += Dt;
	NyNed = NyOpp = HNyOpp = Dobbel = false;
	Hjul = 0;
	while (!Hendelser.empty())
	{
		const Hendelse H = Hendelser.front();
		Hendelser.pop_front();
		if (H.Type == 0) { Mx = std::clamp(H.A, 0, SkjermB - 1); My = std::clamp(H.B, 0, SkjermH - 1); }
		else if (H.Type == 1)
		{
			if (static_cast<bool>(H.A) == Ned) continue;
			Ned = H.A != 0;
			if (Ned)
			{
				NyNed = true;
				Dobbel = Klokke - SisteKlikk < 0.45 && std::abs(Mx - SisteX) + std::abs(My - SisteY) < 6;
				SisteKlikk = Dobbel ? -1 : Klokke;
				SisteX = Tx = Mx; SisteY = Ty = My;
				TrykkLag = LagUnder(Mx, My);
			}
			else NyOpp = true;
			break; // ett knappetrykk per bilde, slik at raske klikk ikke forsvinner
		}
		else if (H.Type == 2) { if (!H.A) { HNyOpp = true; break; } }
		else if (H.Type == 3) Hjul += H.A;
		else if (H.Type == 4)
		{
			const ETast Ta = static_cast<ETast>(H.A);
			if (Ta == ETast::Mellomrom && Dialoger.empty()) { Spoler = false; if (Fart) { FartFoer = Fart; Fart = 0; } else Fart = FartFoer; }
			if (Ta == ETast::Slett) { Antall /= 10; NyttTall = false; }
			if (Ta == ETast::Escape) { if (Hoyreklikk.Aapen || StartAapen) Hoyreklikk.Aapen = StartAapen = false; else StartAapen = true; }
			if (Ta == ETast::Enter && !Dialoger.empty() && Dialoger.front().Type == 0) Dialoger.pop_front();
		}
		else if (H.Type == 5)
		{
			if (NyttTall) Antall = 0;
			NyttTall = false;
			if (Antall < 1000000) Antall = Antall * 10 + H.A;
		}
	}
	L.IngenKlipp();
	if (OppstartTid > 0)
	{
		OppstartTid -= Dt;
		if (NyNed) OppstartTid = 0;
		Oppstart();
		return;
	}

	// Tiden står stille mens en beskjed venter på svar.
	if (Dialoger.empty())
	{
		const bool Var = M.Aapent();
		Rest += Dt * (Spoler ? 900 : Minutter[Fart]);
		for (int N = 0; Rest >= 1 && N < 120; ++N)
		{
			Rest -= 1;
			M.Minutt();
			if (Spoler && !Var && M.Aapent()) { Spoler = false; Fart = 1; Rest = 0; }
			if (!M.Beskjeder.empty()) { Spoler = false; Rest = 0; }
		}
		Rest = std::min(Rest, 2.0);
	}
	for (const Beskjed& B : M.Beskjeder) Si(B.Tittel, B.Tekst, 0, B.Instr);
	M.Beskjeder.clear();
	if (SettNyheter < M.Nyheter.size())
	{
		SettNyheter = M.Nyheter.size();
		if (!ErAapen(EProgram::Nyheter)) { Ballong = {"Breaking news", M.Nyheter.back().Tittel, EProgram::Nyheter, 7, static_cast<int>(SettNyheter) - 1}; Lyder.push_back(ELyd::Beskjed); }
	}
	if (SettPost < M.Post.size())
	{
		SettPost = M.Post.size();
		Ballong = {"New mail from " + M.Post.back().Fra, M.Post.back().Emne, EProgram::Epost, 7, static_cast<int>(SettPost) - 1};
		Lyder.push_back(ELyd::Epost);
	}
	if (StatusTid > 0) StatusTid -= Dt;
	if (Ballong.Tid > 0) Ballong.Tid -= Dt;

	// Et trykk utenfor en meny lukker den, og et trykk på et vindu henter det fram.
	VarmtLag = LagUnder(Mx, My);
	if (NyNed && VarmtLag >= 1 && VarmtLag < LagLinje && Rekke.back() != VarmtLag - 1)
	{
		const int I = VarmtLag - 1;
		Rekke.erase(std::remove(Rekke.begin(), Rekke.end(), I), Rekke.end());
		Rekke.push_back(I);
	}

	// Flytting og strekking av vinduer
	if (!Ned) DraVindu = StrekkVindu = -1;
	if (DraVindu >= 0)
	{
		Rekt& R = Vinduer[DraVindu].R;
		R.X = std::clamp(Mx - DraX, 60 - R.B, SkjermB - 60);
		R.Y = std::clamp(My - DraY, 0, SkjermH - LinjeHoyde - TittelH);
	}
	if (StrekkVindu >= 0)
	{
		Vindu& V = Vinduer[StrekkVindu];
		V.R.B = std::clamp(Mx - V.R.X + DraX, V.MinB, SkjermB);
		V.R.H = std::clamp(My - V.R.Y + DraY, V.MinH, SkjermH - LinjeHoyde);
	}

	Lag = 0;
	Skrivebord();
	const std::vector<int> Orden = Rekke;
	for (int I : Orden)
		if (Vinduer[I].Aapen && !Vinduer[I].Nede) { Lag = 1 + I; TegnVindu(I); }
	L.IngenKlipp();
	Lag = LagLinje;
	Oppgavelinje();
	TegnSprett();
	Lag = LagMeny;
	if (StartAapen) Startmeny();
	if (Hoyreklikk.Aapen) TegnMeny();
	Lag = LagDialog;
	if (!Dialoger.empty()) TegnDialog();
	Peker();
}

void Maskin::Oppstart()
{
	L.Fyll({0, 0, SkjermB, SkjermH}, Farge(0x050606));
	const double G = 5.0 - OppstartTid;
	const uint32_t F = Farge(0xC9D6CF);
	auto Linje = [&](double Naar, int Y, const std::string& S, uint32_t Fg) { if (G >= Naar) L.Tekst(ESkrift::Kode, 40, Y, S, Fg); };
	if (G < 2.7)
	{
		L.Bilde(EBilde::Maskin, SkjermB - 110, 36);
		Linje(0.1, 40, "FJORD BIOS 4.51  (C) 1995 Fjord Data AS", F);
		Linje(0.3, 80, "Processor: 486DX4, 100 MHz", F);
		char B[64];
		const int Kap = M.Har(EOppgradering::Minne) ? 16384 : 4096;
		std::snprintf(B, sizeof B, "Memory test: %d kB%s", std::min(Kap, static_cast<int>(G / 1.4 * Kap)), G > 1.4 ? "  OK" : "");
		Linje(0.4, 104, B, F);
		Linje(1.5, 144, "Hard disk 0: 540 MB", F);
		Linje(1.7, 168, std::string("Modem: ") + (M.Har(EOppgradering::Modem) ? "33,600" : "14,400") + " bps", F);
		Linje(2.1, 208, "Starting FjordOS ...", T.Gul);
		if (std::fmod(G, 0.6) < 0.3) L.Fyll({40, 240, 10, 16}, F);
		return;
	}
	L.Bilde(EBilde::Bakgrunn, 0, 0);
	L.FyllAlfa({0, 0, SkjermB, SkjermH}, Farge(0x050814), 0.45);
	L.TekstM(ESkrift::AvisSvaer, {2, 252, SkjermB, 60}, "FjordOS 4", Farge(0x000000));
	L.TekstM(ESkrift::AvisSvaer, {0, 250, SkjermB, 60}, "FjordOS 4", T.Lys);
	const Rekt B{362, 340, 300, 20};
	Senket(B, Farge(0x10191C));
	const int N = static_cast<int>(std::clamp((G - 2.7) / 2.0, 0.0, 1.0) * 24);
	for (int I = 0; I < N; ++I) L.Overgang({B.X + 4 + I * 12 + 2, B.Y + 4, 9, 12}, T.Tittel2, T.Tittel1, true);
}

// ---------------------------------------------------------------- skrivebord

void Maskin::Skrivebord()
{
	L.Bilde(EBilde::Bakgrunn, 0, 0);
	for (EProgram P : Alle)
	{
		const int I = static_cast<int>(P);
		const Rekt R{8, 16 + I * 100, 88, 92};
		if (Over(R)) L.FyllAlfa(R, T.Tittel2, 0.35);
		L.Bilde(IkonL(I), R.X + 16, R.Y + 4, true);
		const Rekt Tk{R.X, R.Y + 64, R.B, 20};
		L.TekstM(ESkrift::Normal, {Tk.X + 1, Tk.Y + 1, Tk.B, Tk.H}, Navn[I], Farge(0));
		L.TekstM(ESkrift::Normal, Tk, Navn[I], T.Lys);
		const int U = P == EProgram::Nyheter ? M.UlesteNyheter() : P == EProgram::Epost ? M.UlestEpost() : 0;
		if (U)
		{
			const Rekt Me{R.X + 60, R.Y + 2, 22, 17};
			L.Fyll(Me, T.Minus); L.Ramme(Me, T.Lys);
			L.TekstM(ESkrift::LitenFet, Me, U > 99 ? "99" : Tall(U), T.Lys);
		}
		if (Klikket(R)) { Lyder.push_back(ELyd::Klikk); Aapne(P); }
	}
}

void Maskin::Oppgavelinje()
{
	const Rekt R{0, SkjermH - LinjeHoyde, SkjermB, LinjeHoyde};
	L.Fyll(R, T.Flate);
	L.Fyll({0, R.Y, SkjermB, 1}, T.Mork); L.Fyll({0, R.Y + 1, SkjermB, 1}, T.Lys);
	const Rekt St{4, R.Y + 5, 84, 29};
	if (Knapp(St, "      Start", StartAapen, true, 0, 0, ESkrift::Fet)) StartAapen = true;
	L.Bilde(EBilde::MaskinS, St.X + 6, St.Y + 3);

	int X = 96;
	for (EProgram P : Alle)
	{
		const int I = static_cast<int>(P);
		Vindu& V = Vinduer[I];
		if (!V.Aapen) continue;
		const bool Fremst = !V.Nede && !Rekke.empty() && Rekke.back() == I;
		const Rekt B{X, R.Y + 5, 108, 29};
		if (Knapp(B, "", Fremst))
		{
			if (Fremst)
			{
				V.Nede = true;
				Rekke.erase(std::remove(Rekke.begin(), Rekke.end(), I), Rekke.end());
				Rekke.insert(Rekke.begin(), I);
			}
			else Aapne(P);
		}
		L.Bilde(IkonS(I), B.X + 4, B.Y + 3);
		L.TekstKutt(ESkrift::Normal, B.X + 29, B.Y + 6, B.B - 32, V.Tittel, T.Blekk);
		X += 111;
	}

	// Klokke, dato og fart
	const Rekt U{SkjermB - 170, R.Y + 5, 166, 29};
	Senket(U, T.Flate);
	L.Tekst(ESkrift::Normal, U.X + 8, U.Y + 6, Marked::Dato(M.Naa), T.Blekk);
	L.TekstH(ESkrift::Fet, U.X + U.B - 8, U.Y + 6, Marked::Klokkeslett(M.Naa), T.Blekk);
	const Rekt F{U.X - 250, R.Y + 5, 244, 29};
	for (int I = 0; I < 4; ++I)
	{
		const Rekt B{F.X + I * 38, F.Y, 36, 29};
		if (Knapp(B, "", !Spoler && Fart == I)) { Fart = I; if (I) FartFoer = I; Spoler = false; }
		const int Cy = B.Y + 14;
		if (I == 0) { L.Fyll({B.X + 12, Cy - 6, 4, 13}, T.Blekk); L.Fyll({B.X + 20, Cy - 6, 4, 13}, T.Blekk); }
		else
			for (int K = 0; K < I; ++K)
				for (int D = 0; D < 7; ++D) L.Fyll({B.X + 18 - I * 5 + K * 9 + D, Cy - 6 + D, 1, 13 - 2 * D}, T.Blekk);
	}
	const bool Aap = M.Aapent();
	if (Knapp({F.X + 154, F.Y, 90, 29}, Aap ? "Open now" : "To opening", Spoler, !Aap)) Spoler = true;
}

void Maskin::Startmeny()
{
	const Rekt R{4, SkjermH - LinjeHoyde - 296, 236, 296};
	Hevet(R, T.Flate);
	L.Overgang({R.X + 3, R.Y + 3, 28, R.H - 6}, T.Tittel2, T.Tittel1, true);
	int Y = R.Y + 6;
	auto Valg = [&](EBilde I, const char* S) {
		const Rekt V{R.X + 34, Y, R.B - 38, 32};
		const bool O = Over(V);
		if (O) L.Fyll(V, T.Valg);
		L.Bilde(I, V.X + 6, V.Y + 5);
		L.Tekst(ESkrift::Normal, V.X + 38, V.Y + 8, S, O ? T.Lys : T.Blekk);
		Y += 34;
		return Klikket(V);
	};
	bool Lukk = NyOpp && !R.Inni(Mx, My);
	for (EProgram P : Alle) if (Valg(IkonS(static_cast<int>(P)), Navn[static_cast<int>(P)])) { StartAapen = false; Aapne(P); return; }
	L.Fyll({R.X + 38, Y + 3, R.B - 46, 1}, T.Skygge); L.Fyll({R.X + 38, Y + 4, R.B - 46, 1}, T.Lys); Y += 8;
	if (Valg(EBilde::DiskS, "Save game")) { OnskerLagring = true; Ballong = {"Saved", "Your game is saved to the floppy.", EProgram::Antall, 3, 0}; Lukk = true; }
	if (Valg(EBilde::MaskinS, "New game")) { Si("New game", "Do you want to start over? Anything you haven't saved will be lost.", 1); Lukk = true; }
	if (Valg(EBilde::MaskinS, "Save and shut down")) { OnskerLagring = OnskerAvslutning = true; Lukk = true; }
	if (Lukk) StartAapen = false;
}

void Maskin::TegnSprett()
{
	if (Ballong.Tid <= 0) return;
	const Rekt R{SkjermB - 336, SkjermH - LinjeHoyde - 74, 328, 66};
	L.FyllAlfa({R.X + 4, R.Y + 4, R.B, R.H}, Farge(0), 0.35);
	Hevet(R, Farge(0xFFF3C4));
	if (Ballong.Program != EProgram::Antall) L.Bilde(IkonL(static_cast<int>(Ballong.Program)), R.X + 5, R.Y + 5); else L.Bilde(EBilde::Disk, R.X + 5, R.Y + 5);
	L.TekstKutt(ESkrift::Fet, R.X + 68, R.Y + 12, R.B - 76, Ballong.Tittel, T.Blekk);
	L.TekstKutt(ESkrift::Normal, R.X + 68, R.Y + 34, R.B - 76, Ballong.Tekst, T.Blekk);
	// Boblen ligger over vinduene, så den spør om musen selv.
	const bool Fri = Dialoger.empty() && !StartAapen && !Hoyreklikk.Aapen;
	if (Fri && NyOpp && R.Inni(Mx, My) && R.Inni(Tx, Ty) && Ballong.Program != EProgram::Antall)
	{
		if (Ballong.Program == EProgram::Nyheter) NyValgt = Ballong.Indeks; else PostValgt = Ballong.Indeks;
		Ballong.Tid = 0;
		Aapne(Ballong.Program);
	}
}

void Maskin::TegnDialog()
{
	const Dialog D = Dialoger.front();
	L.FyllAlfa({0, 0, SkjermB, SkjermH}, Farge(0x061014), 0.28);
	const int Th = L.TekstAvsnitt(ESkrift::Normal, {0, 0, 300, 0}, D.Tekst, 0, 3, true);
	const int H = std::max(Th, 56) + 108;
	const Rekt R{(SkjermB - 420) / 2, (SkjermH - H) / 2 - 30, 420, H};
	L.FyllAlfa({R.X + 6, R.Y + 6, R.B, R.H}, Farge(0), 0.4);
	Hevet(R, T.Flate);
	L.Overgang({R.X + 3, R.Y + 3, R.B - 6, TittelH - 2}, T.Tittel1, T.Tittel2);
	L.Tekst(ESkrift::Fet, R.X + 10, R.Y + 6, D.Tittel, T.Lys);
	L.Bilde(D.Instr >= 0 ? EBilde::Megler : EBilde::Maskin, R.X + 20, R.Y + 42);
	L.TekstAvsnitt(ESkrift::Normal, {R.X + 96, R.Y + 46, 300, 200}, D.Tekst, T.Blekk, 3);
	const int Y = R.Y + R.H - 42;
	if (D.Type == 1)
	{
		if (Knapp({R.X + 96, Y, 120, 28}, "New game")) { Dialoger.pop_front(); Start(static_cast<uint64_t>(Klokke * 1000) + M.Rng.S, false); return; }
		if (Knapp({R.X + 226, Y, 120, 28}, "Cancel")) Dialoger.pop_front();
	}
	else if (D.Instr >= 0)
	{
		if (Knapp({R.X + 96, Y, 120, 28}, "View chart")) { Dialoger.pop_front(); VisGraf(D.Instr); return; }
		if (Knapp({R.X + 226, Y, 120, 28}, "OK")) Dialoger.pop_front();
	}
	else if (Knapp({R.X + 150, Y, 120, 28}, "OK")) Dialoger.pop_front();
}

void Maskin::Peker()
{
	static const char* Pil[] = {
		"X           ", "XX          ", "X.X         ", "X..X        ", "X...X       ", "X....X      ", "X.....X     ", "X......X    ", "X.......X   ",
		"X........X  ", "X.........X ", "X......XXXXX", "X...X..X    ", "X..XX..X    ", "X.X  X..X   ", "XX   X..X   ", "X     X..X  ", "      X..X  ", "       XX   "};
	for (int Y = 0; Y < 19; ++Y)
		for (int X = 0; X < 12; ++X)
			if (Pil[Y][X] != ' ') { L.FyllAlfa({Mx + X + 2, My + Y + 2, 1, 1}, Farge(0), 0.25); }
	for (int Y = 0; Y < 19; ++Y)
		for (int X = 0; X < 12; ++X)
			if (Pil[Y][X] != ' ') L.Fyll({Mx + X, My + Y, 1, 1}, Pil[Y][X] == 'X' ? Farge(0) : Farge(0xFFFFFF));
}

void Maskin::TegnVindu(int I)
{
	Vindu& V = Vinduer[I];
	const bool Fremst = Rekke.back() == I;
	L.IngenKlipp();
	if (!V.Full) L.FyllAlfa({V.R.X + 5, V.R.Y + 5, V.R.B, V.R.H}, Farge(0), 0.35);
	Hevet(V.R, T.Flate);
	const Rekt Ti{V.R.X + 3, V.R.Y + 3, V.R.B - 6, TittelH - 2};
	L.Overgang(Ti, Fremst ? T.Tittel1 : T.TittelAv1, Fremst ? T.Tittel2 : T.TittelAv2);
	L.Bilde(V.Ikon, Ti.X + 3, Ti.Y);
	L.Tekst(ESkrift::Fet, Ti.X + 29, Ti.Y + 3, V.Tittel, T.Lys);

	const Rekt KLukk{Ti.X + Ti.B - 20, Ti.Y + 2, 18, 18}, KFull{KLukk.X - 20, KLukk.Y, 18, 18}, KNed{KFull.X - 18, KLukk.Y, 18, 18};
	auto Full = [&] {
		if (V.Full) V.R = V.Foer; else { V.Foer = V.R; V.R = {0, 0, SkjermB, SkjermH - LinjeHoyde}; }
		V.Full = !V.Full;
	};
	const bool Lukk = Knapp(KLukk, ""), Stor = Knapp(KFull, ""), Mini = Knapp(KNed, "");
	for (int K = 0; K < 8; ++K) { L.Fyll({KLukk.X + 5 + K, KLukk.Y + 5 + K, 2, 1}, T.Blekk); L.Fyll({KLukk.X + 12 - K, KLukk.Y + 5 + K, 2, 1}, T.Blekk); }
	L.Ramme({KFull.X + 4, KFull.Y + 4, 10, 10}, T.Blekk); L.Fyll({KFull.X + 4, KFull.Y + 5, 10, 1}, T.Blekk);
	L.Fyll({KNed.X + 5, KNed.Y + 12, 8, 2}, T.Blekk);
	if (Lukk) { V.Aapen = false; Rekke.erase(std::remove(Rekke.begin(), Rekke.end(), I), Rekke.end()); return; }
	if (Mini) { V.Nede = true; Rekke.erase(std::remove(Rekke.begin(), Rekke.end(), I), Rekke.end()); Rekke.insert(Rekke.begin(), I); return; }
	if (Stor) { Full(); return; }
	const Rekt Tak{Ti.X, Ti.Y, Ti.B - 60, Ti.H};
	if (Trykket(Tak))
	{
		if (Dobbel) { Full(); return; }
		if (!V.Full) { DraVindu = I; DraX = Mx - V.R.X; DraY = My - V.R.Y; }
	}
	const Rekt Hjorne{V.R.X + V.R.B - 16, V.R.Y + V.R.H - 16, 16, 16};
	if (!V.Full && Trykket(Hjorne)) { StrekkVindu = I; DraX = V.R.X + V.R.B - Mx; DraY = V.R.Y + V.R.H - My; }

	const Rekt Inni{V.R.X + 5, V.R.Y + TittelH + 5, V.R.B - 10, V.R.H - TittelH - 10};
	L.Klipp(Inni);
	switch (static_cast<EProgram>(I))
	{
	case EProgram::Megler: TegnMegler(Inni); break;
	case EProgram::Nyheter: TegnNyheter(Inni); break;
	case EProgram::Epost: TegnEpost(Inni); break;
	case EProgram::Butikk: TegnButikk(Inni); break;
	default: break;
	}
	L.IngenKlipp();
	if (!V.Full)
		for (int K = 0; K < 3; ++K) L.Linje(V.R.X + V.R.B - 5 - K * 4, V.R.Y + V.R.H - 3, V.R.X + V.R.B - 3, V.R.Y + V.R.H - 5 - K * 4, T.Skygge);
}

// ---------------------------------------------------------------- Megleren

void Maskin::SettUtsnitt(int Dager)
{
	Utsnitt = Dager;
	MinPerPx = Dager * MinPerDag / 600.0;
	Folg = true;
}
void Maskin::VisGraf(int I)
{
	Valgt = I;
	Folg = true;
	Aapne(EProgram::Megler);
}

void Maskin::TegnMegler(const Rekt& R)
{
	const int ListeB = 232, HandelH = 112;
	// Kontolinje øverst
	const Rekt Topp{R.X, R.Y, R.B, 44};
	const double Formue = M.Formue();
	auto Felt = [&](int X, const char* Nv, const std::string& V, uint32_t F) {
		L.Tekst(ESkrift::Liten, X, Topp.Y + 3, Nv, T.Svak);
		L.Tekst(ESkrift::Stor, X, Topp.Y + 17, V, F);
	};
	Felt(Topp.X + 6, "Cash", Dollar(M.Kontanter), M.Kontanter < 0 ? T.Minus : T.Blekk);
	Felt(Topp.X + 170, "Net worth", Dollar(Formue), T.Blekk);
	Felt(Topp.X + 334, "Since start", Prosent(Formue / StartKontanter - 1), Formue >= StartKontanter ? T.Pluss : T.Minus);
	const char* Tilstand = M.Aapent() ? "Market open until 16:30" : "Market closed";
	const int Tb = L.Bredde(ESkrift::Normal, Tilstand);
	L.Tekst(ESkrift::Normal, Topp.X + Topp.B - Tb - 8, Topp.Y + 14, Tilstand, T.Blekk);
	L.Fyll({Topp.X + Topp.B - Tb - 24, Topp.Y + 18, 9, 9}, M.Aapent() ? T.Knapp1 : T.Knapp2);

	// Liste over selskaper og fond
	const Rekt Li{R.X, R.Y + 46, ListeB, R.H - 46};
	Senket(Li, T.Papir);
	int Y = Li.Y + 2;
	const int Rh = std::min(76, (Li.H - 4) / static_cast<int>(M.Instr.size()));
	for (size_t K = 0; K < M.Instr.size(); ++K)
	{
		const int I = static_cast<int>(K);
		const Instrument& In = M.Instr[K];
		const Rekt Rad{Li.X + 2, Y, Li.B - 4, Rh};
		const bool V = I == Valgt;
		if (V) L.Overgang(Rad, T.Tittel1, T.Valg);
		else if (Over(Rad)) L.Fyll(Rad, Bland(T.Papir, T.Tittel2, 0.18));
		const uint32_t Fg = V ? T.Lys : T.Blekk;
		const double E = M.Endring(I);
		const uint32_t Fe = E >= 0 ? (V ? T.GrafPluss : T.Pluss) : (V ? T.GrafMinus : T.Minus);
		const int Ty0 = Rad.Y + (Rh - 48) / 2;
		L.Tekst(ESkrift::Fet, Rad.X + 8, Ty0, In.Navn, Fg);
		L.Tekst(ESkrift::Normal, Rad.X + 8, Ty0 + 22, Tall(In.Kurs, 2), Fg);
		L.TekstH(ESkrift::Normal, Rad.X + 142, Ty0 + 22, Prosent(E), Fe);
		if (M.Pos[K].Antall) L.TekstH(ESkrift::Liten, Rad.X + Rad.B - 8, Ty0 + 2, Tall(static_cast<double>(M.Pos[K].Antall)) + " pcs", V ? T.Gul : T.Svak);
		// Liten kurve for de siste fem dagene
		const auto& H = In.Historikk;
		const int N = std::min<int>(5 * MinPerDag, static_cast<int>(H.size())), Gb = 72, Gh = 22;
		float Lo = 1e9f, Ho = 0;
		for (size_t J = H.size() - N; J < H.size(); J += 30) { Lo = std::min(Lo, H[J]); Ho = std::max(Ho, H[J]); }
		double Px = 0, Py = 0;
		for (int J = 0; J <= 36; ++J)
		{
			const double Vd = J == 36 ? H.back() : H[H.size() - N + static_cast<size_t>(J) * (N - 1) / 36];
			const double Qx = Rad.X + Rad.B - 8 - Gb + J * 2.0, Qy = Ty0 + 44 - std::clamp((Vd - Lo) / std::max(0.001f, Ho - Lo), 0.0, 1.0) * Gh;
			if (J) L.Linje(Px, Py, Qx, Qy, Fe, 1.2);
			Px = Qx; Py = Qy;
		}
		L.Fyll({Rad.X + 6, Rad.Y + Rh - 1, Rad.B - 12, 1}, V ? T.Valg : Bland(T.Papir, T.Skygge, 0.35));
		if (Trykket(Rad)) { if (Valgt != I) { Valgt = I; Status.clear(); } Lyder.push_back(ELyd::Klikk); }
		Y += Rh;
	}

	// Overskrift og knapper for utsnitt
	const Instrument& In = M.Instr[Valgt];
	const int Hx = R.X + ListeB + 8, Hb = R.B - ListeB - 8;
	L.Tekst(ESkrift::Stor, Hx, R.Y + 47, In.Navn, T.Blekk);
	const int Nb = L.Bredde(ESkrift::Stor, In.Navn);
	L.Tekst(ESkrift::Stor, Hx + Nb + 14, R.Y + 47, Tall(In.Kurs, 2), M.Endring(Valgt) >= 0 ? T.Pluss : T.Minus);
	L.TekstKutt(ESkrift::Liten, Hx, R.Y + 73, Hb - 290, In.Bransje + ". " + In.Om, T.Svak);
	int Kx = R.X + R.B - 280;
	for (auto [Dg, Nv] : {std::pair{1, "Day"}, std::pair{5, "Week"}, std::pair{22, "Month"}})
	{
		if (Knapp({Kx, R.Y + 49, 58, 26}, Nv, Utsnitt == Dg)) SettUtsnitt(Dg);
		Kx += 60;
	}
	if (Knapp({Kx + 6, R.Y + 49, 92, 26}, Stolper ? "Show line" : "Show bars")) Stolper = !Stolper;

	TegnGraf({Hx, R.Y + 90, Hb, R.H - 90 - HandelH});
	TegnHandel({Hx, R.Y + R.H - HandelH, Hb, HandelH});
}

void Maskin::TegnGraf(const Rekt& Ytre)
{
	Senket(Ytre, T.Graf);
	const Rekt FoerKlipp = L.Klippet();
	const int AkseB = 74, AkseH = 22;
	const Rekt G{Ytre.X + 2, Ytre.Y + 2, Ytre.B - 4 - AkseB, Ytre.H - 4 - AkseH};
	const Instrument& In = M.Instr[Valgt];
	Posisjon& P = M.Pos[Valgt];
	const auto& H = In.Historikk;
	const int Siste = static_cast<int>(H.size()) - 1;

	// Zoom rundt musen, og dra for å gå i tid
	if (Hjul && Over(G))
	{
		const double Under = Hoyre - (G.X + G.B - Mx) * MinPerPx;
		MinPerPx = std::clamp(MinPerPx * std::pow(0.8, Hjul), 0.08, static_cast<double>(H.size()) / 300);
		if (!Folg) Hoyre = Under + (G.X + G.B - Mx) * MinPerPx;
		Utsnitt = 0;
	}
	if (DraLinje == 0 && Trykket(G)) { DraGraf = true; FlyttetGraf = false; DraX = Mx; }
	if (DraGraf && Ned && (FlyttetGraf || std::abs(Mx - Tx) > 3))
	{
		FlyttetGraf = true;
		Hoyre -= (Mx - DraX) * MinPerPx;
		DraX = Mx;
		Folg = false;
	}
	const double Luft = 26 * MinPerPx;
	if (Hoyre >= Siste + Luft) Folg = true;
	if (Folg) Hoyre = Siste + Luft;
	Hoyre = std::max(Hoyre, std::min<double>(Siste, G.B * MinPerPx * 0.5));

	auto Xav = [&](double Min) { return G.X + G.B - (Hoyre - Min) / MinPerPx; };
	int Bunt = 450;
	for (int B : {1, 5, 10, 15, 30, 90, 150, 450}) if (B / MinPerPx >= 7) { Bunt = B; break; }
	const int Fra = std::max(0, static_cast<int>(Hoyre - G.B * MinPerPx) / Bunt * Bunt);
	const int Til = std::min(Siste, static_cast<int>(std::ceil(Hoyre)));

	double Lo = 1e12, Ho = 0;
	for (int I = Fra; I <= Til; ++I) { Lo = std::min<double>(Lo, H[I]); Ho = std::max<double>(Ho, H[I]); }
	if (Ho <= 0) { Lo = In.Kurs * 0.98; Ho = In.Kurs * 1.02; }
	// Ta med linjene spilleren har satt, så lenge de er i nærheten
	for (double K : {P.Antall ? P.Stopp : 0, P.Antall ? P.Maal : 0, P.Varsel})
		if (K > In.Kurs * 0.8 && K < In.Kurs * 1.2) { Lo = std::min(Lo, K); Ho = std::max(Ho, K); }
	const double Pad = std::max((Ho - Lo) * 0.12, In.Kurs * 0.004);
	Lo -= Pad; Ho += Pad;
	if (YInstr != Valgt) { YMin = Lo; YMaks = Ho; YInstr = Valgt; }
	YMin += (Lo - YMin) * 0.25; YMaks += (Ho - YMaks) * 0.25;
	auto Yav = [&](double K) { return G.Y + G.H - (K - YMin) / (YMaks - YMin) * G.H; };
	auto Kav = [&](double Y) { return YMin + (G.Y + G.H - Y) / G.H * (YMaks - YMin); };

	// Rutenett med runde tall
	const double Raa = (YMaks - YMin) / std::max(2, G.H / 48);
	double Steg = std::pow(10, std::floor(std::log10(Raa)));
	Steg *= Raa / Steg > 5 ? 10 : Raa / Steg > 2 ? 5 : Raa / Steg > 1 ? 2 : 1;
	for (double K = std::ceil(YMin / Steg) * Steg; K < YMaks; K += Steg)
	{
		const int Y = static_cast<int>(Yav(K));
		L.Fyll({G.X, Y, G.B, 1}, T.Rute);
		if (Y > G.Y + 8 && Y < G.Y + G.H - 8) L.Tekst(ESkrift::Liten, G.X + G.B + 8, Y - 7, Tall(K, 2), T.GrafTekst);
	}
	// Dag- og timestreker
	const bool Timer = MinPerPx < 1.6;
	const int TSteg = Timer ? (MinPerPx < 0.35 ? 30 : 60) : MinPerDag * std::max(1, static_cast<int>(std::ceil(74 * MinPerPx / MinPerDag)));
	int SisteTekst = -1000;
	for (int I = Fra / MinPerDag * MinPerDag; I <= Til; I += TSteg)
	{
		const int X = static_cast<int>(Xav(I));
		if (X < G.X) continue;
		const bool Dagskift = I % MinPerDag == 0;
		if (Dagskift && Timer) L.Loddrett(X, G.Y, G.Y + G.H, Bland(T.Rute, T.GrafTekst, 0.35), 2);
		else L.Fyll({X, G.Y, 1, G.H}, T.Rute);
		const int64_t Kt = Marked::KalenderFraHandel(I);
		const std::string S = Dagskift ? Marked::Dato(Kt, MinPerPx < 4) : Marked::Klokkeslett(Kt);
		const int Sb = L.Bredde(ESkrift::Liten, S);
		if (X + 3 > SisteTekst + 8 && X + 3 + Sb < G.X + G.B) { L.Tekst(ESkrift::Liten, X + 3, G.Y + G.H + 4, S, Dagskift ? T.Gul : T.GrafTekst); SisteTekst = X + 3 + Sb; }
		if (Timer && I + TSteg > (I / MinPerDag + 1) * MinPerDag) I = (I / MinPerDag + 1) * MinPerDag - TSteg;
	}

	L.Klipp(G.Snitt(FoerKlipp));
	// Kursen
	struct { int I0 = -1; double O = 0, C = 0, Lo = 0, Ho = 0; } Peket;
	const bool Pa = Over(G);
	const int PekMin = std::clamp(static_cast<int>(std::floor(Hoyre - (G.X + G.B - Mx) * MinPerPx)), 0, Siste);
	double Fx = 0, Fy = 0;
	for (int I = Fra; I <= Til; I += Bunt)
	{
		const int E = std::min(I + Bunt - 1, Siste);
		const double O = I ? H[I - 1] : H[I], C = H[E];
		double A = std::min(O, C), B = std::max(O, C);
		for (int J = I; J <= E; ++J) { A = std::min<double>(A, H[J]); B = std::max<double>(B, H[J]); }
		if (Pa && PekMin >= I && PekMin <= E) { Peket.I0 = I; Peket.O = O; Peket.C = C; Peket.Lo = A; Peket.Ho = B; }
		if (Stolper)
		{
			const uint32_t F = C >= O ? T.GrafPluss : T.GrafMinus;
			const int X0 = static_cast<int>(Xav(I)), Bx = std::max(3, static_cast<int>(Bunt / MinPerPx) - 2);
			const int Y0 = static_cast<int>(Yav(std::max(O, C))), Y1 = static_cast<int>(Yav(std::min(O, C)));
			L.Fyll({X0 + Bx / 2, static_cast<int>(Yav(B)), 1, static_cast<int>(Yav(A)) - static_cast<int>(Yav(B)) + 1}, F);
			L.Fyll({X0, Y0, Bx, std::max(1, Y1 - Y0)}, F);
			if (Bx > 4 && Y1 - Y0 > 3) L.Fyll({X0 + 1, Y0 + 1, 1, Y1 - Y0 - 2}, Bland(F, Farge(0xFFFFFF), 0.45));
		}
	}
	if (!Stolper)
	{
		const int Hopp = std::max(1, static_cast<int>(MinPerPx * 1.5));
		for (int I = Fra; I <= Til; I = I == Til ? Til + 1 : std::min(I + Hopp, Til))
		{
			const double X = Xav(I), Y = Yav(H[I]);
			if (I > Fra)
			{
				for (int Xx = static_cast<int>(Fx); Xx < static_cast<int>(X); ++Xx)
				{
					const double Yy = Fy + (Y - Fy) * (Xx - Fx) / std::max(0.01, X - Fx);
					L.FyllAlfa({Xx, static_cast<int>(Yy), 1, G.Y + G.H - static_cast<int>(Yy)}, T.Blaa, 0.13);
				}
				L.Linje(Fx, Fy, X, Y, T.Blaa, 1.8);
			}
			Fx = X; Fy = Y;
		}
	}
	if (Folg && std::fmod(Klokke, 1.0) < 0.6 && M.Aapent()) { const int X = static_cast<int>(Xav(Siste)), Y = static_cast<int>(Yav(In.Kurs)); L.Fyll({X - 1, Y - 2, 5, 5}, T.Lys); }

	// Egne handler
	for (const Handel& Hd : M.Handler)
	{
		if (Hd.Instr != Valgt || Hd.Handelsminutt < Fra || Hd.Handelsminutt > Til) continue;
		const int X = static_cast<int>(Xav(Hd.Handelsminutt)), Y = static_cast<int>(Yav(Hd.Kurs));
		const bool K = Hd.Antall > 0;
		L.Trekant(X, K ? Y + 5 : Y - 5, 9, K, Farge(0));
		L.Trekant(X, K ? Y + 6 : Y - 6, 7, K, K ? T.Blaa : T.Gul);
	}
	// Nyheter ligger langs bunnen
	int PekNyhet = -1;
	for (size_t N = 0; N < M.Nyheter.size(); ++N)
	{
		const Nyhet& Ny = M.Nyheter[N];
		if ((Ny.Selskap != Valgt && Ny.Selskap >= 0) || Ny.Handelsminutt < Fra || Ny.Handelsminutt > Til) continue;
		const Rekt Mr{static_cast<int>(Xav(Ny.Handelsminutt)) - 7, G.Y + G.H - 19, 15, 15};
		const bool O = Over(Mr);
		if (O) { PekNyhet = static_cast<int>(N); L.Loddrett(Mr.X + 7, G.Y, Mr.Y, T.Gul, 3); }
		L.Fyll(Mr, O ? T.Gul : Ny.Lest ? Farge(0x35525B) : Farge(0xB98A2E));
		L.Ramme(Mr, Farge(0x050B0E));
		L.TekstM(ESkrift::LitenFet, Mr, "N", O ? T.Blekk : T.Lys);
	}
	if (P.Antall) L.Vannrett(G.X, G.X + G.B, static_cast<int>(Yav(P.Snitt)), T.Blaa, 4);
	L.Klipp(FoerKlipp);

	// Priskors under linjene, så de kan gripes
	const bool FriGraf = Pa && PekNyhet < 0;
	auto Merkelapp = [&](double K, uint32_t F, uint32_t Fg, const std::string& S) {
		const int Y = std::clamp(static_cast<int>(Yav(K)), G.Y + 8, G.Y + G.H - 8);
		L.Fyll({G.X + G.B + 1, Y - 8, AkseB - 2, 17}, F);
		L.TekstM(ESkrift::LitenFet, {G.X + G.B + 1, Y - 8, AkseB - 2, 17}, S, Fg);
	};
	Merkelapp(In.Kurs, M.Endring(Valgt) >= 0 ? T.Knapp1 : T.Knapp2, T.Lys, Tall(In.Kurs, 2));

	// Stopp, mål og varsel som kan dras opp og ned
	bool OverLinje = false;
	auto Drabar = [&](int Id, double& K, uint32_t F, const char* Nv) {
		if (K <= 0) return;
		const int Y = std::clamp(static_cast<int>(Yav(K)), G.Y + 6, G.Y + G.H - 6);
		const Rekt Grep{G.X, Y - 5, G.B + AkseB, 11};
		const std::string S = std::string(Nv) + " " + Tall(K, 2);
		const int Sb = L.Bredde(ESkrift::LitenFet, S) + 28;
		const Rekt Lapp{G.X + 8, Y - 9, Sb, 18}, Kryss{Lapp.X + Sb - 18, Lapp.Y, 18, 18};
		const bool O = Over(Grep) || Over(Lapp);
		OverLinje |= O;
		L.Vannrett(G.X, G.X + G.B, Y, F, DraLinje == Id || O ? 0 : 5);
		L.Fyll(Lapp, F); L.Ramme(Lapp, Farge(0x050B0E));
		L.Tekst(ESkrift::LitenFet, Lapp.X + 6, Lapp.Y + 2, S, T.Blekk);
		L.TekstM(ESkrift::LitenFet, Kryss, "x", T.Blekk);
		if (Klikket(Kryss)) { K = 0; DraLinje = 0; DraGraf = false; Lyder.push_back(ELyd::Klikk); return; }
		if (NyNed && O && !Kryss.Inni(Mx, My)) { DraLinje = Id; DraGraf = false; }
		if (NyNed && Kryss.Inni(Mx, My)) DraGraf = false;
		if (DraLinje == Id && Ned) K = std::max(0.01, Kav(std::clamp(My, G.Y + 2, G.Y + G.H - 2)));
	};
	if (P.Antall)
	{
		Drabar(1, P.Stopp, T.GrafMinus, "Stop");
		Drabar(2, P.Maal, T.GrafPluss, "Target");
	}
	Drabar(3, P.Varsel, T.Gul, "Alert");
	// En linje på feil side av kursen ville slått til med en gang.
	if (DraLinje != 1 && P.Stopp >= In.Kurs && P.Stopp > 0 && !M.Aapent()) P.Stopp = In.Kurs * 0.995;
	if (DraLinje && !Ned)
	{
		if (DraLinje == 1) P.Stopp = std::min(P.Stopp, In.Kurs * 0.998);
		if (DraLinje == 2) P.Maal = std::max(P.Maal, In.Kurs * 1.002);
		if (DraLinje == 3) P.VarselOver = P.Varsel > In.Kurs;
		DraLinje = 0;
	}

	if (FriGraf && !OverLinje && DraLinje == 0)
	{
		L.Loddrett(Mx, G.Y, G.Y + G.H, T.GrafTekst, 2);
		L.Vannrett(G.X, G.X + G.B, My, T.GrafTekst, 2);
		Merkelapp(Kav(My), T.GrafTekst, T.Blekk, Tall(Kav(My), 2));
		const int64_t Kt = Marked::KalenderFraHandel(PekMin);
		const std::string S = Marked::Dato(Kt) + " " + Marked::Klokkeslett(Kt);
		const int Sb = L.Bredde(ESkrift::LitenFet, S) + 12;
		const Rekt Tid{std::clamp(Mx - Sb / 2, G.X, G.X + G.B - Sb), G.Y + G.H + 2, Sb, 17};
		L.Fyll(Tid, T.GrafTekst);
		L.TekstM(ESkrift::LitenFet, Tid, S, T.Blekk);
		if (Peket.I0 >= 0)
		{
			const std::string Info = "Open " + Tall(Peket.O, 2) + "   Close " + Tall(Peket.C, 2) + "   High " + Tall(Peket.Ho, 2) + "   Low " + Tall(Peket.Lo, 2);
			const int Ib = L.Bredde(ESkrift::Liten, Info) + 12;
			L.FyllAlfa({G.X + 4, G.Y + 4, Ib, 18}, T.Graf, 0.8);
			L.Tekst(ESkrift::Liten, G.X + 10, G.Y + 6, Info, Peket.C >= Peket.O ? T.GrafPluss : T.GrafMinus);
		}
	}
	if (!Folg && Knapp({G.X + G.B - 86, G.Y + 6, 80, 22}, "To now")) { Folg = true; DraGraf = false; }

	if (PekNyhet >= 0)
	{
		const Nyhet& N = M.Nyheter[PekNyhet];
		const int Bt = std::min(330, std::max(L.Bredde(ESkrift::Fet, N.Tittel), 120) + 20);
		const Rekt B{std::clamp(Mx - Bt / 2, G.X + 4, G.X + G.B - Bt - 4), G.Y + G.H - 74, Bt, 46};
		Hevet(B, Farge(0xFFF3C4));
		L.TekstKutt(ESkrift::Fet, B.X + 10, B.Y + 6, Bt - 16, N.Tittel, T.Blekk);
		L.Tekst(ESkrift::Liten, B.X + 10, B.Y + 26, Marked::Dato(N.Tid) + " at " + Marked::Klokkeslett(N.Tid) + ". Click to read.", T.Svak);
	}

	// Klikk uten å dra åpner handelsmenyen
	const bool Venstre = NyOpp && DraGraf && !FlyttetGraf && Over(G);
	if (Venstre && PekNyhet >= 0) { NyValgt = PekNyhet; Lyder.push_back(ELyd::Klikk); DraGraf = false; Aapne(EProgram::Nyheter); return; }
	if ((Venstre || (HNyOpp && Over(G))) && !OverLinje)
	{
		Meny Mn;
		Mn.Aapen = true; Mn.X = Mx; Mn.Y = My; Mn.Kurs = Kav(My);
		const std::string Kt = Tall(Mn.Kurs, 2);
		const int64_t Mk = M.MaksKjop(Valgt);
		Mn.Valg.push_back({"Buy " + Tall(static_cast<double>(Antall)) + " now", 1, Antall > 0 && Antall <= Mk});
		Mn.Valg.push_back({"Sell " + Tall(static_cast<double>(std::min(Antall, P.Antall))) + " now", 2, P.Antall > 0 && Antall > 0});
		Mn.Valg.push_back({"Sell all", 3, P.Antall > 0});
		if (!In.Fond)
		{
			if (Mn.Kurs < In.Kurs) Mn.Valg.push_back({"Sell all if the price drops to " + Kt, 4, P.Antall > 0});
			else Mn.Valg.push_back({"Sell all when the price reaches " + Kt, 5, P.Antall > 0});
		}
		Mn.Valg.push_back({"Alert me at " + Kt, 6, M.Har(EOppgradering::Varsler)});
		for (const Menyvalg& V : Mn.Valg) Mn.B = std::max(Mn.B, L.Bredde(ESkrift::Normal, V.Tekst) + 32);
		Hoyreklikk = Mn;
		Lyder.push_back(ELyd::Klikk);
	}
	if (!Ned) DraGraf = false;
}

void Maskin::TegnMeny()
{
	Meny& Mn = Hoyreklikk;
	const int Rh = 25, H = static_cast<int>(Mn.Valg.size()) * Rh + 8;
	const Rekt R{std::min(Mn.X, SkjermB - Mn.B - 4), std::min(Mn.Y, SkjermH - LinjeHoyde - H - 4), Mn.B, H};
	L.FyllAlfa({R.X + 4, R.Y + 4, R.B, R.H}, Farge(0), 0.35);
	Hevet(R, T.Flate);
	int Id = 0;
	for (size_t I = 0; I < Mn.Valg.size(); ++I)
	{
		const Menyvalg& V = Mn.Valg[I];
		const Rekt Rad{R.X + 4, R.Y + 4 + static_cast<int>(I) * Rh, R.B - 8, Rh};
		const bool O = V.Paa && Over(Rad);
		if (O) L.Fyll(Rad, T.Valg);
		if (!V.Paa) L.Tekst(ESkrift::Normal, Rad.X + 13, Rad.Y + 5, V.Tekst, T.Lys);
		L.Tekst(ESkrift::Normal, Rad.X + 12, Rad.Y + 4, V.Tekst, O ? T.Lys : V.Paa ? T.Blekk : T.Skygge);
		if (V.Paa && NyOpp && Rad.Inni(Mx, My) && Rad.Inni(Tx, Ty) && TrykkLag == LagMeny) Id = V.Id;
	}
	if (Id) { Mn.Aapen = false; MenyValgt(Id); }
	else if ((NyOpp && TrykkLag == LagMeny && !R.Inni(Mx, My))) Mn.Aapen = false;
}

void Maskin::MenyValgt(int Id)
{
	Posisjon& P = M.Pos[Valgt];
	const double K = Hoyreklikk.Kurs;
	switch (Id)
	{
	case 1: Handle(true, Antall); break;
	case 2: Handle(false, std::min(Antall, P.Antall)); break;
	case 3: Handle(false, P.Antall); break;
	case 4: P.Stopp = std::min(K, M.Instr[Valgt].Kurs * 0.998); break;
	case 5: P.Maal = std::max(K, M.Instr[Valgt].Kurs * 1.002); break;
	case 6: P.Varsel = K; P.VarselOver = K > M.Instr[Valgt].Kurs; break;
	default: break;
	}
	Lyder.push_back(ELyd::Klikk);
}

void Maskin::Handle(bool Kjop, int64_t N)
{
	const Instrument& In = M.Instr[Valgt];
	const std::string F = Kjop ? M.Kjop(Valgt, N) : M.Selg(Valgt, N);
	StatusFeil = !F.empty();
	Status = StatusFeil ? F : In.Fond ? std::string("Your fund ") + (Kjop ? "purchase" : "sale") + " goes through at 16:30."
		: (Kjop ? "Bought " : "Sold ") + Tall(static_cast<double>(N)) + " at $" + Tall(In.Kurs, 2) + ".";
	StatusTid = 6;
	NyttTall = true;
	Lyder.push_back(StatusFeil ? ELyd::Feil : Kjop ? ELyd::Kjop : ELyd::Salg);
}

void Maskin::TegnHandel(const Rekt& R)
{
	const Instrument& In = M.Instr[Valgt];
	const Posisjon& P = M.Pos[Valgt];
	const int64_t Mk = M.MaksKjop(Valgt);
	int Y = R.Y + 10;
	L.Tekst(ESkrift::Normal, R.X, Y + 6, "Amount", T.Blekk);
	const Rekt Fe{R.X + 82, Y, 92, 28};
	if (Knapp({R.X + 52, Y, 28, 28}, "-", false, true, 0, 0, ESkrift::Fet)) { Antall = std::max<int64_t>(0, Antall - (Antall > 100 ? 10 : 1)); NyttTall = true; }
	Senket(Fe, T.Papir);
	L.TekstH(ESkrift::Fet, Fe.X + Fe.B - 9, Fe.Y + 6, Tall(static_cast<double>(Antall)), T.Blekk);
	if (std::fmod(Klokke, 1.0) < 0.5) L.Fyll({Fe.X + Fe.B - 7, Fe.Y + 6, 1, 16}, T.Blekk);
	if (Knapp({R.X + 176, Y, 28, 28}, "+", false, true, 0, 0, ESkrift::Fet)) { Antall += Antall >= 100 ? 10 : 1; NyttTall = true; }
	int X = R.X + 212;
	if (Knapp({X, Y, 44, 28}, "10")) { Antall = 10; NyttTall = true; }
	if (Knapp({X + 46, Y, 44, 28}, "50")) { Antall = 50; NyttTall = true; }
	if (Knapp({X + 92, Y, 86, 28}, "Half")) { Antall = std::max<int64_t>(1, Mk / 2); NyttTall = true; }
	if (Knapp({X + 180, Y, 52, 28}, "Max")) { Antall = Mk; NyttTall = true; }
	if (P.Antall && Knapp({X + 234, Y, 88, 28}, "All I own")) { Antall = P.Antall; NyttTall = true; }

	Y += 38;
	const double Sum = Antall * In.Kurs;
	if (Knapp({R.X, Y, 150, 36}, "Buy", false, Antall > 0 && Antall <= Mk, T.Knapp1, T.Lys, ESkrift::Stor)) Handle(true, Antall);
	if (Knapp({R.X + 156, Y, 150, 36}, "Sell", false, Antall > 0 && P.Antall >= Antall, T.Knapp2, T.Lys, ESkrift::Stor)) Handle(false, Antall);
	const int Tx0 = R.X + 320, Tb = R.X + R.B - Tx0;
	if (P.Antall)
	{
		const double Gv = (In.Kurs - P.Snitt) * P.Antall;
		L.TekstKutt(ESkrift::Normal, Tx0, Y, Tb, "You own " + Tall(static_cast<double>(P.Antall)) + ", worth " + Dollar(P.Antall * In.Kurs), T.Blekk);
		L.TekstKutt(ESkrift::Fet, Tx0, Y + 19, Tb, (Gv >= 0 ? "Profit " : "Loss ") + Dollar(std::fabs(Gv)) + " (" + Prosent(In.Kurs / P.Snitt - 1) + ")", Gv >= 0 ? T.Pluss : T.Minus);
	}
	else
	{
		double Venter = 0;
		for (const Fondsordre& O : M.Fondsordrer) if (O.Instr == Valgt && O.Kjop) Venter += O.Belop;
		L.TekstKutt(ESkrift::Normal, Tx0, Y, Tb, Venter > 0 ? "Waiting for 16:30: " + Dollar(Venter) : "You own no " + std::string(In.Fond ? "units" : "shares") + " here.", T.Blekk);
		L.TekstKutt(ESkrift::Liten, Tx0, Y + 21, Tb, "Click in the chart to trade there.", T.Svak);
	}
	Y += 42;
	if (StatusTid > 0) L.TekstKutt(ESkrift::Fet, R.X, Y, R.B, Status, StatusFeil ? T.Minus : T.Pluss);
	else L.TekstKutt(ESkrift::Liten, R.X, Y + 2, R.B, Antall > 0 ? Tall(static_cast<double>(Antall)) + " will cost " + Dollar(Sum) + (In.Fond ? ". No fee on the fund." : " plus a " + Dollar(Marked::Kurtasje(Sum)) + " fee.") : "Type an amount with the number keys.", T.Svak);
}

// ---------------------------------------------------------------- Børsavisen

void Maskin::TegnNyheter(const Rekt& R)
{
	const int ListeB = 252;
	const Rekt Li{R.X, R.Y, ListeB, R.H};
	Senket(Li, T.Papir);
	const Rekt Inni = Li.Krymp(2);
	const int Rh = 54, N = static_cast<int>(M.Nyheter.size());
	const Rekt K = L.Klippet();
	L.Klipp(Inni.Snitt(K));
	for (int I = 0; I < N; ++I)
	{
		const Rekt Rad{Inni.X, Inni.Y + I * Rh - NyRull, Inni.B - 16, Rh};
		if (Rad.Y > Inni.Y + Inni.H || Rad.Y + Rh < Inni.Y) continue;
		Nyhet& Ny = M.Nyheter[static_cast<size_t>(N - 1 - I)];
		const bool V = NyValgt == N - 1 - I;
		if (V) L.Fyll(Rad, T.Valg); else if (Over(Rad)) L.Fyll(Rad, Bland(T.Papir, T.Tittel2, 0.18));
		L.Tekst(ESkrift::Liten, Rad.X + 8, Rad.Y + 5, Marked::Dato(Ny.Tid) + " " + Marked::Klokkeslett(Ny.Tid) + (Ny.Selskap >= 0 ? "  " + M.Instr[Ny.Selskap].Navn : "  Whole market"), V ? T.Flate : T.Svak);
		L.TekstKutt(Ny.Lest ? ESkrift::Normal : ESkrift::Fet, Rad.X + 8, Rad.Y + 24, Rad.B - 14, Ny.Tittel, V ? T.Lys : T.Blekk);
		L.Fyll({Rad.X + 6, Rad.Y + Rh - 1, Rad.B - 12, 1}, Bland(T.Papir, T.Skygge, 0.4));
		if (Klikket(Rad)) { NyValgt = N - 1 - I; Lyder.push_back(ELyd::Klikk); }
	}
	Rullefelt(Inni, NyRull, N * Rh);
	L.Klipp(K);

	const Rekt Av{R.X + ListeB + 6, R.Y, R.B - ListeB - 6, R.H};
	Senket(Av, Farge(0xF3ECD9));
	L.TekstM(ESkrift::AvisSvaer, {Av.X, Av.Y + 10, Av.B, 46}, "The Market Post", T.Blekk);
	L.Fyll({Av.X + 20, Av.Y + 62, Av.B - 40, 3}, T.Blekk);
	L.TekstM(ESkrift::Liten, {Av.X, Av.Y + 66, Av.B, 18}, Marked::Dato(M.Naa) + "   Independent since 1911   Price $1", T.Svak);
	L.Fyll({Av.X + 20, Av.Y + 85, Av.B - 40, 1}, T.Blekk);
	if (NyValgt < 0 || NyValgt >= N) return;
	Nyhet& Ny = M.Nyheter[static_cast<size_t>(NyValgt)];
	Ny.Lest = true;
	int Y = Av.Y + 104;
	Y += L.TekstAvsnitt(ESkrift::AvisSvaer, {Av.X + 22, Y, Av.B - 44, 0}, Ny.Tittel, T.Blekk, -2) + 10;
	L.Tekst(ESkrift::Liten, Av.X + 22, Y, Ny.Kilde + ", " + Marked::Dato(Ny.Tid) + " at " + Marked::Klokkeslett(Ny.Tid), T.Svak);
	Y += 26;
	Y += L.TekstAvsnitt(ESkrift::AvisTekst, {Av.X + 22, Y, Av.B - 44, 0}, Ny.Tekst, T.Blekk, 4) + 16;
	if (Ny.Selskap >= 0)
	{
		const Instrument& In = M.Instr[Ny.Selskap];
		const Rekt B{Av.X + 22, Y, Av.B - 44, 62};
		L.Ramme(B, T.Skygge);
		L.Tekst(ESkrift::Fet, B.X + 12, B.Y + 11, In.Navn + "  " + Tall(In.Kurs, 2), T.Blekk);
		L.Tekst(ESkrift::Normal, B.X + 12, B.Y + 33, Prosent(M.Endring(Ny.Selskap)) + " today", M.Endring(Ny.Selskap) >= 0 ? T.Pluss : T.Minus);
		if (Knapp({B.X + B.B - 122, B.Y + 16, 110, 30}, "View chart")) VisGraf(Ny.Selskap);
	}
}

// ---------------------------------------------------------------- E-post

void Maskin::TegnEpost(const Rekt& R)
{
	const int ListeH = std::min(190, R.H / 2), Rh = 25, N = static_cast<int>(M.Post.size());
	const Rekt Hode{R.X, R.Y, R.B, 22};
	Hevet(Hode, T.Flate);
	L.Tekst(ESkrift::Normal, R.X + 10, R.Y + 3, "From", T.Blekk);
	L.Tekst(ESkrift::Normal, R.X + 170, R.Y + 3, "Subject", T.Blekk);
	L.Tekst(ESkrift::Normal, R.X + R.B - 146, R.Y + 3, "Received", T.Blekk);
	const Rekt Li{R.X, R.Y + 22, R.B, ListeH - 22};
	Senket(Li, T.Papir);
	const Rekt Inni = Li.Krymp(2), K = L.Klippet();
	L.Klipp(Inni.Snitt(K));
	for (int I = 0; I < N; ++I)
	{
		const Rekt Rad{Inni.X, Inni.Y + I * Rh - PostRull, Inni.B - 16, Rh};
		if (Rad.Y > Inni.Y + Inni.H || Rad.Y + Rh < Inni.Y) continue;
		const Epost& E = M.Post[static_cast<size_t>(N - 1 - I)];
		const bool V = PostValgt == N - 1 - I;
		if (V) L.Fyll(Rad, T.Valg); else if (Over(Rad)) L.Fyll(Rad, Bland(T.Papir, T.Tittel2, 0.18));
		const uint32_t F = V ? T.Lys : T.Blekk;
		const ESkrift S = E.Lest ? ESkrift::Normal : ESkrift::Fet;
		L.TekstKutt(S, Rad.X + 8, Rad.Y + 4, 152, E.Fra, F);
		L.TekstKutt(S, Rad.X + 168, Rad.Y + 4, Rad.B - 168 - 140, E.Emne, F);
		L.Tekst(S, Rad.X + Rad.B - 128, Rad.Y + 4, Marked::Dato(E.Tid) + " " + Marked::Klokkeslett(E.Tid), F);
		if (Klikket(Rad)) { PostValgt = N - 1 - I; Lyder.push_back(ELyd::Klikk); }
	}
	Rullefelt(Inni, PostRull, N * Rh);
	L.Klipp(K);

	const Rekt Br{R.X, R.Y + ListeH + 6, R.B, R.H - ListeH - 6};
	Senket(Br, T.Papir);
	if (PostValgt < 0 || PostValgt >= N) return;
	Epost& E = M.Post[static_cast<size_t>(PostValgt)];
	E.Lest = true;
	L.Overgang({Br.X + 2, Br.Y + 2, Br.B - 4, 50}, T.Flate, T.Papir);
	L.TekstKutt(ESkrift::Stor, Br.X + 16, Br.Y + 7, Br.B - 150, E.Emne, T.Blekk);
	L.Tekst(ESkrift::Liten, Br.X + 16, Br.Y + 32, "From " + E.Fra, T.Svak);
	if (E.Selskap >= 0 && Knapp({Br.X + Br.B - 122, Br.Y + 12, 110, 28}, "View chart")) { VisGraf(E.Selskap); return; }
	L.TekstAvsnitt(ESkrift::Normal, {Br.X + 16, Br.Y + 64, std::min(560, Br.B - 32), 0}, E.Tekst, T.Blekk, 4);
}

// ---------------------------------------------------------------- Butikken

void Maskin::TegnButikk(const Rekt& R)
{
	L.Overgang({R.X, R.Y, R.B, 58}, Farge(0x7A2A1E), Farge(0xD9822B));
	L.Bilde(EBilde::Butikk, R.X + 8, R.Y + 1);
	L.Tekst(ESkrift::Svaer, R.X + 74, R.Y + 9, "Computer Corner", T.Lys);
	L.TekstH(ESkrift::Normal, R.X + R.B - 14, R.Y + 21, "Cash: " + Dollar(M.Kontanter), T.Lys);
	const Rekt In{R.X, R.Y + 58, R.B, R.H - 58};
	Senket(In, T.Papir);
	const int N = static_cast<int>(EOppgradering::Antall), Mel = 12;
	const int B = (In.B - 4 - Mel * (N + 1)) / N;
	for (int I = 0; I < N; ++I)
	{
		const EOppgradering Op = static_cast<EOppgradering>(I);
		const Oppgradering& O = OppgraderingInfo(Op);
		const Rekt Ko{In.X + 2 + Mel + I * (B + Mel), In.Y + 14, B, In.H - 28};
		Hevet(Ko, Farge(0xFFFDF6));
		const Rekt Bi{Ko.X + 8, Ko.Y + 8, Ko.B - 16, 176};
		L.Overgang(Bi, Farge(0xBFD8D6), Farge(0x4E8F92), true);
		int Bb, Bh; L.BildeStr(static_cast<EBilde>(static_cast<int>(EBilde::Modem) + I), Bb, Bh);
		const Rekt K = L.Klippet();
		L.Klipp(Bi.Snitt(K));
		L.Bilde(static_cast<EBilde>(static_cast<int>(EBilde::Modem) + I), Bi.X + (Bi.B - Bb) / 2, Bi.Y + (Bi.H - Bh) / 2);
		L.Klipp(K);
		int Y = Bi.Y + Bi.H + 10;
		L.Tekst(ESkrift::Stor, Ko.X + 14, Y, O.Navn, T.Blekk); Y += 26;
		L.TekstKutt(ESkrift::Fet, Ko.X + 14, Y, Ko.B - 24, O.Kort, T.Valg); Y += 24;
		L.TekstAvsnitt(ESkrift::Normal, {Ko.X + 14, Y, Ko.B - 26, 0}, O.Tekst, T.Blekk, 2);
		const Rekt Kn{Ko.X + 14, Ko.Y + Ko.H - 46, Ko.B - 28, 34};
		if (M.Har(Op)) { L.Fyll(Kn, Bland(T.Papir, T.Knapp1, 0.2)); L.TekstM(ESkrift::Fet, Kn, "Installed", T.Pluss); }
		else if (Knapp(Kn, "Buy for " + Dollar(O.Pris), false, M.Kontanter >= O.Pris, T.Knapp1, T.Lys, ESkrift::Fet) && M.KjopOppgradering(Op))
		{
			Lyder.push_back(ELyd::Kjop);
			Si(O.Navn, "Installed and ready to use.");
		}
	}
}
}
