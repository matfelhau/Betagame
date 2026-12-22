#include "Maskin.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace kjerne
{
namespace
{
constexpr int LinjeHoyde = 52;                 // oppgavelinjen
constexpr int LagLinje = 100, LagLaerer = 150, LagMeny = 200, LagDialog = 300;
constexpr int TittelH = 42;
constexpr double OppstartLengde = 3.6;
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
	Vinduer[0] = {"Broker", EBilde::MeglerS, {128, 20, 1440, 810}, {}, 1080, 640, false, false, false};
	Vinduer[1] = {"The Market Post", EBilde::NyheterS, {210, 60, 1080, 720}, {}, 780, 460, false, false, false};
	Vinduer[2] = {"Mail", EBilde::EpostS, {260, 90, 1040, 660}, {}, 740, 420, false, false, false};
	Vinduer[3] = {"Store", EBilde::ButikkS, {240, 75, 1060, 660}, {}, 820, 580, false, false, false};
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

void Maskin::StartMedValg(uint64_t Fro, bool Hopp)
{
	Start(Fro, Hopp);
	Dialoger.push_back({"", "", 2, -1});
}
void Maskin::Start(uint64_t Fro, bool Hopp, EVansk V)
{
	M.NyttSpill(Fro, V);
	Nullstill();
	SettPost = 0; // velkomsten skal sprette opp
	OppstartTid = Hopp ? 0 : OppstartLengde;
	if (!Hopp) Lyder.push_back(ELyd::Oppstart);
}
bool Maskin::Fortsett(const std::vector<uint8_t>& D)
{
	if (!M.Last(D)) return false;
	Nullstill();
	OppstartTid = OppstartLengde;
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
		const int Maks = NivaaInfo(M.Vansk).Programmer;
		if (N >= Maks && !M.Har(EOppgradering::Minne))
		{
			Dialoger.push_back({"Not enough memory", std::string("Your computer can only run ") + (Maks == 2 ? "two" : "three") + " programs at a time. Close one of them first. You can buy more memory in the Store.", 0, -1});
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
	if (M.Leksjon >= 0 && Opplaeringskort().Inni(X, Y)) return LagLaerer;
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

void Maskin::Kort(const Rekt& R, uint32_t F) { L.Rund(R, 10, F); }
void Maskin::Flytende(const Rekt& R)
{
	L.Skygge({R.X, R.Y + 6, R.B, R.H}, 12, 26, 0.5);
	L.RundBilde(R, 12, EBilde::BakgrunnUskarp, T.Panel, 0.86);
	L.RundKant(R, 12, T.Lys, 0.13);
}

bool Maskin::Knapp(const Rekt& R, const std::string& Tk, bool Vlg, bool Paa, uint32_t F, uint32_t Tf, ESkrift S)
{
	uint32_t Fl = Vlg ? T.ValgFlate : F ? F : T.Felt;
	if (!Paa) Fl = Bland(Fl, T.Flate, 0.7);
	else if (Holdt(R)) Fl = Bland(Fl, T.Mork, 0.3);
	else if (Over(R)) Fl = Bland(Fl, T.Lys, 0.12);
	L.Rund(R, 7, Fl);
	L.TekstM(S, R, Tk, !Paa ? T.Avslaatt : Vlg ? T.Valg : Tf ? Tf : T.Blekk);
	const bool K = Paa && Klikket(R);
	if (K) Lyder.push_back(ELyd::Klikk);
	return K;
}

void Maskin::Rullefelt(const Rekt& R, int& Rull, int Tot)
{
	const int Maks = std::max(0, Tot - R.H);
	const Rekt Spor{R.X + R.B - 12, R.Y, 12, R.H};
	if (Hjul && Over(R)) Rull -= Hjul * 60;
	Rull = std::clamp(Rull, 0, Maks);
	if (Maks <= 0) return;
	const int H = std::max(36, R.H * R.H / Tot);
	const bool Drar = Ned && TrykkLag == Lag && Spor.Inni(Tx, Ty);
	if (Drar) Rull = std::clamp(static_cast<int>(static_cast<double>(My - R.Y - H / 2) / std::max(1, R.H - H) * Maks), 0, Maks);
	L.Rund({Spor.X + 3, R.Y + static_cast<int>(static_cast<double>(R.H - H) * Rull / Maks), 6, H}, 3, Drar || Over(Spor) ? T.Svak : T.Avslaatt);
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
	// Det gjør den også mens opplæringen venter på at spilleren skal lese eller kjøpe.
	const bool Venter = M.Leksjon == 0 || M.Leksjon == 3 || M.Leksjon == 5;
	if (Dialoger.empty() && !Venter)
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
		if (M.Vansk != EVansk::Hard && Fart > 1 && M.Nyheter.back().Retning && M.Aapent()) Fart = FartFoer = 1; // tid til å lese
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
	Lag = LagLaerer;
	if (M.Leksjon >= 0) TegnOpplaering();
	Lag = LagMeny;
	if (StartAapen) Startmeny();
	if (Hoyreklikk.Aapen) TegnMeny();
	Lag = LagDialog;
	if (!Dialoger.empty()) TegnDialog();
	Peker();
}

void Maskin::Oppstart()
{
	L.Fyll({0, 0, SkjermB, SkjermH}, Farge(0x05060A));
	const double G = OppstartLengde - OppstartTid;
	const double A = std::clamp(G / 0.7, 0.0, 1.0);
	const double Cx = SkjermB / 2.0, Cy = 380;
	// Merket er tre bølger inne i en ring
	L.Prikk(Cx, Cy, 58, T.Valg, A); L.Prikk(Cx, Cy, 53, Farge(0x05060A));
	for (int B = 0; B < 3; ++B)
		for (int X = -34; X <= 34; ++X)
			L.Prikk(Cx + X, Cy - 16 + B * 16 + 5 * std::sin(X / 11.0 + B * 0.9), 2.6, Bland(T.Valg, T.Pluss, B * 0.4), A * 0.5);
	L.TekstM(ESkrift::Svaer, {0, 462, SkjermB, 50}, "FjordOS", Bland(Farge(0x05060A), T.Blekk, A));
	for (int I = 0; I < 8; ++I)
	{
		const double V = I * 0.7854, Fase = std::fmod(I - G * 9 + 800, 8.0) / 8;
		L.Prikk(Cx + 16 * std::cos(V), 600 + 16 * std::sin(V), 2.6, T.Blekk, (0.15 + 0.85 * Fase) * std::clamp(G - 0.5, 0.0, 1.0));
	}
	const std::string Info = std::string(M.Har(EOppgradering::Minne) ? "32 GB" : "8 GB") + " memory   |   " + (M.Har(EOppgradering::Fiber) ? "Fiber connected" : "Slow connection");
	if (G > 1.2) L.TekstM(ESkrift::Liten, {0, 650, SkjermB, 20}, Info, T.Avslaatt);
}

// ---------------------------------------------------------------- skrivebord

void Maskin::Skrivebord()
{
	L.Bilde(EBilde::Bakgrunn, 0, 0);
	for (EProgram P : Alle)
	{
		const int I = static_cast<int>(P);
		const Rekt R{14, 20 + I * 104, 100, 94};
		if (Over(R)) L.Rund(R, 12, T.Lys, 0.13);
		L.Bilde(IkonL(I), R.X + 28, R.Y + 12);
		const Rekt Tk{R.X, R.Y + 64, R.B, 20};
		L.TekstM(ESkrift::Liten, {Tk.X + 1, Tk.Y + 1, Tk.B, Tk.H}, Navn[I], Farge(0));
		L.TekstM(ESkrift::Liten, Tk, Navn[I], T.Lys);
		const int U = P == EProgram::Nyheter ? M.UlesteNyheter() : P == EProgram::Epost ? M.UlestEpost() : 0;
		if (U)
		{
			const Rekt Me{R.X + 60, R.Y + 4, U > 9 ? 28 : 20, 20};
			L.Rund(Me, 10, T.Knapp2);
			L.TekstM(ESkrift::LitenFet, Me, U > 99 ? "99" : Tall(U), T.Lys);
		}
		if (Klikket(R)) { Lyder.push_back(ELyd::Klikk); Aapne(P); }
	}
}

void Maskin::Oppgavelinje()
{
	const Rekt R{0, SkjermH - LinjeHoyde, SkjermB, LinjeHoyde};
	L.RundBilde(R, 0, EBilde::BakgrunnUskarp, T.Mork, 0.72);
	L.FyllAlfa({0, R.Y, SkjermB, 1}, T.Lys, 0.10);
	const Rekt St{10, R.Y + 7, 104, 38};
	if (Knapp(St, "       Start", StartAapen, true, 0, 0, ESkrift::Fet)) StartAapen = true;
	L.Bilde(EBilde::MaskinS, St.X + 12, St.Y + 8);

	int X = 126;
	for (EProgram P : Alle)
	{
		const int I = static_cast<int>(P);
		Vindu& V = Vinduer[I];
		if (!V.Aapen) continue;
		const bool Fremst = !V.Nede && !Rekke.empty() && Rekke.back() == I;
		const Rekt B{X, R.Y + 7, 170, 38};
		if (Over(B) || Fremst) L.Rund(B, 8, T.Lys, Fremst ? 0.14 : 0.08);
		if (Klikket(B))
		{
			Lyder.push_back(ELyd::Klikk);
			if (Fremst)
			{
				V.Nede = true;
				Rekke.erase(std::remove(Rekke.begin(), Rekke.end(), I), Rekke.end());
				Rekke.insert(Rekke.begin(), I);
			}
			else Aapne(P);
		}
		L.Bilde(IkonS(I), B.X + 10, B.Y + 8);
		L.TekstKutt(ESkrift::Normal, B.X + 40, B.Y + 9, B.B - 48, V.Tittel, Fremst ? T.Lys : T.Blekk);
		L.Rund({B.X + 14, B.Y + B.H - 3, Fremst ? B.B - 28 : 14, 3}, 1, Fremst ? T.Valg : T.Avslaatt);
		X += 176;
	}

	// Klokke, dato og fart
	L.TekstH(ESkrift::Fet, SkjermB - 18, R.Y + 7, Marked::Klokkeslett(M.Naa), T.Lys);
	L.TekstH(ESkrift::Liten, SkjermB - 18, R.Y + 27, Marked::Dato(M.Naa), T.Svak);
	const Rekt F{SkjermB - 440, R.Y + 8, 176, 36};
	L.Rund(F, 9, T.Lys, 0.07);
	for (int I = 0; I < 4; ++I)
	{
		const Rekt B{F.X + 2 + I * 43, F.Y + 2, 43, 32};
		const bool Paa = !Spoler && Fart == I;
		if (Paa) L.Rund(B, 7, T.ValgFlate); else if (Over(B)) L.Rund(B, 7, T.Lys, 0.1);
		if (Klikket(B)) { Fart = I; if (I) FartFoer = I; Spoler = false; Lyder.push_back(ELyd::Klikk); }
		const uint32_t C = Paa ? T.Valg : T.Blekk;
		const double Mx0 = B.X + B.B / 2.0, Cy = B.Y + B.H / 2.0;
		if (I == 0) { L.Rund({B.X + 15, B.Y + 9, 4, 14}, 1, C); L.Rund({B.X + 24, B.Y + 9, 4, 14}, 1, C); }
		else
			for (int K = 0; K < I; ++K)
				for (int D = 0; D < 8; ++D)
				{
					const double H = 6.5 * (1 - D / 8.0), Px = Mx0 - I * 4.5 + K * 9 + D;
					L.Linje(Px, Cy - H, Px, Cy + H, C);
				}
	}
	const bool Aap = M.Aapent();
	if (Knapp({SkjermB - 256, R.Y + 8, 126, 36}, Aap ? "Market open" : "Skip to open", Spoler, !Aap)) Spoler = true;
}

void Maskin::Startmeny()
{
	const Rekt R{10, SkjermH - LinjeHoyde - 10 - 334, 270, 334};
	Flytende(R);
	int Y = R.Y + 10;
	auto Valg = [&](EBilde I, const char* S) {
		const Rekt V{R.X + 10, Y, R.B - 20, 42};
		if (Over(V)) L.Rund(V, 8, T.Lys, 0.10);
		L.Bilde(I, V.X + 12, V.Y + 10);
		L.Tekst(ESkrift::Normal, V.X + 48, V.Y + 11, S, T.Blekk);
		Y += 43;
		return Klikket(V);
	};
	bool Lukk = NyOpp && !R.Inni(Mx, My);
	for (EProgram P : Alle) if (Valg(IkonS(static_cast<int>(P)), Navn[static_cast<int>(P)])) { StartAapen = false; Aapne(P); return; }
	L.FyllAlfa({R.X + 20, Y + 5, R.B - 40, 1}, T.Lys, 0.12); Y += 12;
	if (Valg(EBilde::DiskS, "Save game")) { OnskerLagring = true; Ballong = {"Saved", "Your game is saved.", EProgram::Antall, 3, 0}; Lukk = true; }
	if (Valg(EBilde::MaskinS, "New game")) { Dialoger.push_back({"", "", 1, -1}); Lukk = true; }
	if (Valg(EBilde::MaskinS, "Save and shut down")) { OnskerLagring = OnskerAvslutning = true; Lukk = true; }
	if (Lukk) StartAapen = false;
}

void Maskin::TegnSprett()
{
	if (Ballong.Tid <= 0) return;
	const Rekt R{SkjermB - 394, SkjermH - LinjeHoyde - 92, 380, 80};
	Flytende(R);
	L.Bilde(Ballong.Program != EProgram::Antall ? IkonL(static_cast<int>(Ballong.Program)) : EBilde::Disk, R.X + 18, R.Y + 18);
	L.TekstKutt(ESkrift::Fet, R.X + 78, R.Y + 18, R.B - 94, Ballong.Tittel, T.Lys);
	L.TekstKutt(ESkrift::Normal, R.X + 78, R.Y + 41, R.B - 94, Ballong.Tekst, T.Svak);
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
	L.FyllAlfa({0, 0, SkjermB, SkjermH}, Farge(0x04060C), 0.5);
	if (D.Type) { TegnNivaavalg(); return; }
	const int Th = L.TekstAvsnitt(ESkrift::Normal, {0, 0, 370, 0}, D.Tekst, 0, 5, true);
	const int H = Th + 146;
	const Rekt R{(SkjermB - 500) / 2, (SkjermH - H) / 2 - 30, 500, H};
	Flytende(R);
	L.Bilde(D.Instr >= 0 ? static_cast<EBilde>(static_cast<int>(EBilde::Logo) + D.Instr) : EBilde::Maskin, R.X + 26, R.Y + 28);
	L.Tekst(ESkrift::Stor, R.X + 92, R.Y + 24, D.Tittel, T.Lys);
	L.TekstAvsnitt(ESkrift::Normal, {R.X + 92, R.Y + 58, 370, 0}, D.Tekst, T.Svak, 5);
	const Rekt Hoy{R.X + R.B - 24 - 120, R.Y + R.H - 58, 120, 36}, Ven{Hoy.X - 130, Hoy.Y, 120, 36};
	const uint32_t Bl = Farge(0x5A6FDC);
	if (D.Instr >= 0 && Knapp(Ven, "View chart")) { Dialoger.pop_front(); VisGraf(D.Instr); return; }
	if (Knapp(Hoy, "OK", false, true, Bl, T.Lys, ESkrift::Fet)) Dialoger.pop_front();
}

void Maskin::TegnNivaavalg()
{
	const bool Forste = Dialoger.front().Type == 2;
	const Rekt R{(SkjermB - 560) / 2, 190, 560, Forste ? 430 : 478};
	Flytende(R);
	L.Tekst(ESkrift::Stor, R.X + 30, R.Y + 26, "How hard should it be?", T.Lys);
	L.Tekst(ESkrift::Normal, R.X + 30, R.Y + 58, Forste ? "New to trading? Easy is a good place to start." : "This starts a new game. Anything you haven't saved is lost.", T.Svak);
	for (int I = 0; I < static_cast<int>(EVansk::Antall); ++I)
	{
		const EVansk V = static_cast<EVansk>(I);
		const Nivaa& N = NivaaInfo(V);
		const Rekt K{R.X + 24, R.Y + 98 + I * 104, R.B - 48, 94};
		static const uint32_t Merke[] = {0x3FD68F, 0xF5BE52, 0xFF7272};
		L.Rund(K, 10, Over(K) ? T.ValgFlate : T.Felt);
		L.Rund({K.X + 14, K.Y + 18, 4, K.H - 36}, 2, Farge(Merke[I]));
		L.Tekst(ESkrift::Stor, K.X + 34, K.Y + 11, N.Navn, T.Lys);
		L.Tekst(ESkrift::Normal, K.X + 34, K.Y + 39, N.Tekst, T.Blekk);
		L.Tekst(ESkrift::Liten, K.X + 34, K.Y + 64, "Start with " + Dollar(N.Kontanter) + "   Rent " + Dollar(N.Husleie) + " a week" + (N.RoligeDager ? "   Tutorial" : ""), T.Svak);
		if (Klikket(K))
		{
			Lyder.push_back(ELyd::Klikk);
			Start(static_cast<uint64_t>(Klokke * 1000) + M.Rng.S, true, V);
			return;
		}
	}
	if (!Forste && Knapp({R.X + R.B - 144, R.Y + R.H - 60, 120, 38}, "Cancel")) Dialoger.pop_front();
}

// ---------------------------------------------------------------- opplæringen

Rekt Maskin::Opplaeringskort() const { return {452, SkjermH - LinjeHoyde - 208, 560, 194}; }

void Maskin::TegnOpplaering()
{
	const std::string Navn = M.Laerselskap >= 0 ? M.Instr[M.Laerselskap].Navn : "";
	int64_t Eier = 0;
	for (const Posisjon& P : M.Pos) Eier += P.Antall;
	auto Neste = [&] { ++M.Leksjon; Lyder.push_back(ELyd::Beskjed); };
	// Går videre av seg selv når spilleren har gjort det steget ber om
	if (M.Leksjon < 4 && Eier) { M.Leksjon = 4; Laergevinst = 0; }
	else if (M.Leksjon == 1 && M.Aapent()) Neste();
	else if (M.Leksjon == 2 && ErAapen(EProgram::Nyheter))
	{
		for (const Nyhet& N : M.Nyheter) if (N.Selskap == M.Laerselskap && N.Retning > 0 && N.Lest && N.Tid > M.Naa - 480 && N.Tid % 1440 >= AapnerMin) { Neste(); break; }
	}
	else if (M.Leksjon == 4 && !Eier) { for (const Handel& H : M.Handler) if (H.Antall < 0) Laergevinst = H.Gevinst; Neste(); }

	bool Ute = false; // er nyheten kommet?
	for (const Nyhet& N : M.Nyheter) Ute |= N.Selskap == M.Laerselskap && N.Tid % 1440 >= AapnerMin && N.Tid > M.Naa - 480 && N.Retning > 0;
	std::string Tittel, Tk;
	Rekt Pek;
	const Vindu& Vm = Vinduer[0];
	const bool MeglerFremst = Vm.Aapen && !Vm.Nede && Rekke.back() == 0;
	switch (M.Leksjon)
	{
	case 0:
		Tittel = "Buy low, sell high";
		Tk = "This is the price of " + M.Instr[Valgt].Navn + ". Each bar is ten minutes: green went up, red went down. You make money when you sell shares for more than you paid.";
		if (MeglerFremst) Pek = {Vm.R.X + 310, Vm.R.Y + 176, Vm.R.B - 624, Vm.R.H - 196};
		break;
	case 1:
		Tittel = "Wait for the market to open";
		Tk = "You can only trade while the market is open, from 09:00 to 16:30. Press \"Skip to open\" to jump there.";
		Pek = {SkjermB - 256, SkjermH - LinjeHoyde + 8, 126, 36};
		break;
	case 2:
		Tittel = Ute ? "A story about " + Navn : "News moves prices";
		Tk = Ute ? "Open Market Post and read the story about " + Navn + "." : "Good news lifts a price over the next hour or so, and bad news pulls it down. The first story is on its way.";
		if (Ute) Pek = {14, 124, 100, 94};
		break;
	case 3:
		Tittel = "Buy " + Navn;
		Tk = Valgt == M.Laerselskap && MeglerFremst ? "Choose how many shares you want. \"Half\" uses half your money. Then press Buy. The clock waits for you."
			: "The story is good for " + Navn + ", so the price will probably rise. Press \"View chart\" below the story to go there. The clock waits for you.";
		if (Valgt == M.Laerselskap && MeglerFremst) Pek = {Vm.R.X + Vm.R.B - 302, Vm.R.Y + 230, 290, 166};
		break;
	case 4:
		Tittel = "Now watch your profit";
		Tk = "You own shares. Your profit is on the right. Speed up the clock below if you like, and press \"Select all I own\" and Sell when you are happy.";
		if (MeglerFremst) Pek = {Vm.R.X + Vm.R.B - 302, Vm.R.Y + 446, 290, 176};
		break;
	default:
		Tittel = Laergevinst >= 0 ? "You made " + Dollar(Laergevinst) : "You lost " + Dollar(-Laergevinst) + " this time";
		Tk = "That is the whole game: read, buy, wait, sell. When bad news comes, sell or stay away. Your broker mails you after every day and explains why prices moved.";
		break;
	}
	if (Pek.B)
	{
		const double Puls = 0.55 + 0.45 * std::sin(Klokke * 4);
		for (int I = 0; I < 3; ++I) L.RundKant({Pek.X - 3 - I, Pek.Y - 3 - I, Pek.B + 6 + 2 * I, Pek.H + 6 + 2 * I}, 11 + I, T.Gul, Puls);
	}
	const Rekt R = Opplaeringskort();
	Flytende(R);
	L.Rund({R.X + 20, R.Y + 24, 4, 24}, 2, T.Gul);
	L.Tekst(ESkrift::Stor, R.X + 36, R.Y + 22, Tittel, T.Lys);
	L.TekstAvsnitt(ESkrift::Normal, {R.X + 36, R.Y + 56, R.B - 68, 0}, Tk, T.Blekk, 5);
	for (int I = 0; I < 6; ++I) L.Prikk(R.X + 41 + I * 16, R.Y + R.H - 31, 4, I <= M.Leksjon ? T.Gul : T.Avslaatt);
	const Rekt Hoy{R.X + R.B - 134, R.Y + R.H - 50, 114, 36};
	const int Steg = M.Leksjon;
	if ((Steg == 0 || Steg == 5) && Knapp(Hoy, Steg ? "Got it" : "Next", false, true, Farge(0x5A6FDC), T.Lys, ESkrift::Fet)) M.Leksjon = Steg ? -1 : 1;
	if (Steg < 5 && Knapp({Hoy.X - 124, Hoy.Y, 114, 36}, "Skip tutorial")) M.Leksjon = -1;
}

void Maskin::Peker()
{
	// Pilen fylles rad for rad med myke kanter: først kanten i hvitt, så kroppen i svart.
	auto Pil = [&](double Ut, uint32_t F, double A, double Dx, double Dy) {
		static const double Px[] = {0, 0, 4.6, 7.4, 10.2, 7.4, 13.2}, Py[] = {0, 18.6, 14.6, 21.2, 20.0, 13.6, 13.4};
		for (int Y = -3; Y < 27; ++Y)
			for (int X = -3; X < 20; ++X)
			{
				const double Qx = X + 0.5, Qy = Y + 0.5;
				bool Inni = false;
				double Av = 1e9;
				for (int I = 0, J = 6; I < 7; J = I++)
				{
					if ((Py[I] > Qy) != (Py[J] > Qy) && Qx < (Px[J] - Px[I]) * (Qy - Py[I]) / (Py[J] - Py[I]) + Px[I]) Inni = !Inni;
					const double Ex = Px[J] - Px[I], Ey = Py[J] - Py[I];
					const double U = std::clamp(((Qx - Px[I]) * Ex + (Qy - Py[I]) * Ey) / (Ex * Ex + Ey * Ey), 0.0, 1.0);
					Av = std::min(Av, std::hypot(Qx - Px[I] - U * Ex, Qy - Py[I] - U * Ey));
				}
				const double D = std::clamp((Inni ? Av : -Av) + Ut + 0.5, 0.0, 1.0);
				if (D > 0) L.FyllAlfa({Mx + X + static_cast<int>(Dx), My + Y + static_cast<int>(Dy), 1, 1}, F, D * A);
			}
	};
	Pil(1.5, Farge(0), 0.3, 1, 3);
	Pil(1.3, Farge(0xFFFFFF), 1, 0, 0);
	Pil(0, Farge(0x14161D), 1, 0, 0);
}

void Maskin::TegnVindu(int I)
{
	Vindu& V = Vinduer[I];
	const bool Fremst = Rekke.back() == I;
	const int Rad = V.Full ? 0 : 12;
	L.IngenKlipp();
	if (!V.Full) L.Skygge({V.R.X, V.R.Y + 8, V.R.B, V.R.H}, Rad, Fremst ? 34 : 20, Fremst ? 0.55 : 0.35);
	L.Rund(V.R, Rad, T.Flate);
	if (!V.Full) L.RundKant(V.R, Rad, T.Lys, Fremst ? 0.17 : 0.09);
	const Rekt Ti{V.R.X, V.R.Y, V.R.B, TittelH};
	L.Bilde(V.Ikon, Ti.X + 14, Ti.Y + 10);
	L.Tekst(ESkrift::Fet, Ti.X + 46, Ti.Y + 11, V.Tittel, Fremst ? T.Blekk : T.Svak);

	const Rekt KLukk{Ti.X + Ti.B - 46, Ti.Y + 6, 38, 30}, KFull{KLukk.X - 40, KLukk.Y, 38, 30}, KNed{KFull.X - 40, KLukk.Y, 38, 30};
	auto Full = [&] {
		if (V.Full) V.R = V.Foer; else { V.Foer = V.R; V.R = {0, 0, SkjermB, SkjermH - LinjeHoyde}; }
		V.Full = !V.Full;
	};
	auto Tittelknapp = [&](const Rekt& K, uint32_t F) {
		if (Over(K)) L.Rund(K, 7, F);
		const bool Kl = Klikket(K);
		if (Kl) Lyder.push_back(ELyd::Klikk);
		return Kl;
	};
	const bool Lukk = Tittelknapp(KLukk, T.Knapp2), Stor = Tittelknapp(KFull, T.Felt), Mini = Tittelknapp(KNed, T.Felt);
	const double Kx = KLukk.X + 18.5, Ky = KLukk.Y + 14.5;
	L.Linje(Kx - 4.5, Ky - 4.5, Kx + 4.5, Ky + 4.5, T.Blekk, 1.3); L.Linje(Kx - 4.5, Ky + 4.5, Kx + 4.5, Ky - 4.5, T.Blekk, 1.3);
	L.RundKant({KFull.X + 14, KFull.Y + 10, 11, 11}, 2, T.Blekk);
	L.Fyll({KNed.X + 14, KNed.Y + 15, 11, 1}, T.Blekk);
	if (Lukk) { V.Aapen = false; Rekke.erase(std::remove(Rekke.begin(), Rekke.end(), I), Rekke.end()); return; }
	if (Mini) { V.Nede = true; Rekke.erase(std::remove(Rekke.begin(), Rekke.end(), I), Rekke.end()); Rekke.insert(Rekke.begin(), I); return; }
	if (Stor) { Full(); return; }
	const Rekt Tak{Ti.X, Ti.Y, Ti.B - 130, Ti.H};
	if (Trykket(Tak))
	{
		if (Dobbel) { Full(); return; }
		if (!V.Full) { DraVindu = I; DraX = Mx - V.R.X; DraY = My - V.R.Y; }
	}
	const Rekt Hjorne{V.R.X + V.R.B - 16, V.R.Y + V.R.H - 16, 16, 16};
	if (!V.Full && Trykket(Hjorne)) { StrekkVindu = I; DraX = V.R.X + V.R.B - Mx; DraY = V.R.Y + V.R.H - My; }

	const Rekt Inni{V.R.X + 12, V.R.Y + TittelH, V.R.B - 24, V.R.H - TittelH - 12};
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
		for (int K = 1; K < 3; ++K) L.Linje(V.R.X + V.R.B - 4 - K * 4, V.R.Y + V.R.H - 4, V.R.X + V.R.B - 4, V.R.Y + V.R.H - 4 - K * 4, T.Avslaatt);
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
	const int ListeB = 286, HandelB = 290, Mel = 12;
	// Kontolinje øverst
	const double Formue = M.Formue();
	int Fx = R.X + 4;
	auto Felt = [&](const char* Nv, const std::string& V, uint32_t F) {
		L.Tekst(ESkrift::Liten, Fx, R.Y + 2, Nv, T.Svak);
		L.Tekst(ESkrift::Svaer, Fx, R.Y + 17, V, F);
		Fx += std::max(L.Bredde(ESkrift::Svaer, V), 150) + 44;
	};
	Felt("Net worth", Dollar(Formue), T.Lys);
	Felt("Cash", Dollar(M.Kontanter), M.Kontanter < 0 ? T.Minus : T.Blekk);
	Felt("Since start", Prosent(Formue / M.StartBelop - 1), Formue >= M.StartBelop ? T.Pluss : T.Minus);
	const bool Aap = M.Aapent();
	const char* Tilstand = Aap ? "Open until 16:30" : "Market closed";
	const int Tb = L.Bredde(ESkrift::Normal, Tilstand);
	const Rekt Pi{R.X + R.B - Tb - 44, R.Y + 16, Tb + 44, 34};
	L.Rund(Pi, 17, T.Panel);
	L.Prikk(Pi.X + 19, Pi.Y + 17, 4.5, Aap ? T.Pluss : T.Minus);
	L.Tekst(ESkrift::Normal, Pi.X + 32, Pi.Y + 7, Tilstand, T.Blekk);

	// Liste over selskaper og fond
	const int Y0 = R.Y + 68;
	const Rekt Li{R.X, Y0, ListeB, R.H - 68};
	Kort(Li, T.Panel);
	const int Rh = std::min(98, (Li.H - 12) / static_cast<int>(M.Instr.size()));
	int Y = Li.Y + 6;
	for (size_t K = 0; K < M.Instr.size(); ++K)
	{
		const int I = static_cast<int>(K);
		const Instrument& In = M.Instr[K];
		const Rekt Rad{Li.X + 6, Y, Li.B - 12, Rh - 3};
		if (I == Valgt) L.Rund(Rad, 8, T.ValgFlate); else if (Over(Rad)) L.Rund(Rad, 8, T.Lys, 0.05);
		const double E = M.Endring(I);
		const uint32_t Fe = E >= 0 ? T.Pluss : T.Minus;
		const int My0 = Rad.Y + Rad.H / 2;
		L.Bilde(static_cast<EBilde>(static_cast<int>(EBilde::Logo) + I), Rad.X + 10, My0 - 20);
		L.TekstKutt(ESkrift::Fet, Rad.X + 60, My0 - 29, Rad.B - 68, In.Navn, I == Valgt ? T.Lys : T.Blekk);
		L.Tekst(ESkrift::Normal, Rad.X + 60, My0 - 8, Tall(In.Kurs, 2), T.Blekk);
		L.Tekst(ESkrift::Liten, Rad.X + 60, My0 + 13, Prosent(E), Fe);
		if (M.Pos[K].Antall) L.Tekst(ESkrift::Liten, Rad.X + 116, My0 + 13, Tall(static_cast<double>(M.Pos[K].Antall)) + " owned", T.Gul);
		// Liten kurve for de siste fem dagene
		const auto& H = In.Historikk;
		const int N = std::min<int>(5 * MinPerDag, static_cast<int>(H.size())), Gb = 82, Gh = 20;
		float Lo = 1e9f, Ho = 0;
		for (size_t J = H.size() - N; J < H.size(); J += 30) { Lo = std::min(Lo, H[J]); Ho = std::max(Ho, H[J]); }
		double Px = 0, Py = 0;
		for (int J = 0; J <= 41; ++J)
		{
			const double Vd = J == 41 ? H.back() : H[H.size() - N + static_cast<size_t>(J) * (N - 1) / 41];
			const double Qx = Rad.X + Rad.B - 12 - Gb + J * 2.0, Qy = My0 + 11 - std::clamp((Vd - Lo) / std::max(0.001f, Ho - Lo), 0.0, 1.0) * Gh;
			if (J) L.Linje(Px, Py, Qx, Qy, Fe, 1.5);
			Px = Qx; Py = Qy;
		}
		if (Trykket(Rad)) { if (Valgt != I) { Valgt = I; Status.clear(); } Lyder.push_back(ELyd::Klikk); }
		Y += Rh;
	}

	// Midten: overskrift, utsnitt og graf
	const Instrument& In = M.Instr[Valgt];
	const Rekt Mi{R.X + ListeB + Mel, Y0, R.B - ListeB - HandelB - 2 * Mel, R.H - 68};
	Kort(Mi, T.Graf);
	L.Tekst(ESkrift::Stor, Mi.X + 18, Mi.Y + 12, In.Navn, T.Lys);
	const int Nb = L.Bredde(ESkrift::Stor, In.Navn);
	const double E = M.Endring(Valgt);
	L.Tekst(ESkrift::Stor, Mi.X + 18 + Nb + 16, Mi.Y + 12, Tall(In.Kurs, 2), E >= 0 ? T.Pluss : T.Minus);
	if (const Nyhet* Hv = M.Vansk == EVansk::Hard ? nullptr : M.Aarsak(Valgt))
		L.TekstKutt(ESkrift::Liten, Mi.X + 18, Mi.Y + 40, Mi.B - 36, (E >= 0 ? "Up " : "Down ") + Tall(std::fabs(E) * 100, 1) + "% today after: " + Hv->Tittel, E >= 0 ? T.Pluss : T.Minus);
	else L.TekstKutt(ESkrift::Liten, Mi.X + 18, Mi.Y + 40, Mi.B - 36, In.Bransje + ". " + In.Om, T.Svak);
	const bool Smal = Mi.B < 640;
	int Kx = Mi.X + Mi.B - (Smal ? 218 : 306);
	const Rekt Sg{Kx, Mi.Y + 9, 204, 30};
	L.Rund(Sg, 8, T.Panel);
	for (auto [Dg, Nv] : {std::pair{1, "Day"}, std::pair{5, "Week"}, std::pair{22, "Month"}})
	{
		if (Knapp({Kx + 2, Sg.Y + 2, 64, 26}, Nv, Utsnitt == Dg, true, T.Panel)) SettUtsnitt(Dg);
		Kx += 67;
	}
	if (!Smal && Knapp({Kx + 9, Sg.Y, 80, 30}, Stolper ? "Line" : "Candles")) Stolper = !Stolper;
	TegnGraf({Mi.X + 2, Mi.Y + 66, Mi.B - 6, Mi.H - 72});
	TegnHandel({Mi.X + Mi.B + Mel, Y0, HandelB, Mi.H});
}

void Maskin::TegnGraf(const Rekt& Ytre)
{
	const Rekt FoerKlipp = L.Klippet();
	const int AkseB = 78, AkseH = 24;
	const Rekt G{Ytre.X, Ytre.Y, Ytre.B - AkseB, Ytre.H - AkseH};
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
		if (Y > G.Y + 8 && Y < G.Y + G.H - 8) L.Tekst(ESkrift::Liten, G.X + G.B + 10, Y - 9, Tall(K, 2), T.Svak);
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
		if (Dagskift && Timer) L.Loddrett(X, G.Y, G.Y + G.H, Bland(T.Rute, T.Svak, 0.3), 3);
		else L.Fyll({X, G.Y, 1, G.H}, T.Rute);
		const int64_t Kt = Marked::KalenderFraHandel(I);
		const std::string S = Dagskift ? Marked::Dato(Kt, MinPerPx < 4) : Marked::Klokkeslett(Kt);
		const int Sb = L.Bredde(ESkrift::Liten, S);
		if (X + 3 > SisteTekst + 8 && X + 3 + Sb < G.X + G.B) { L.Tekst(ESkrift::Liten, X + 3, G.Y + G.H + 4, S, Dagskift ? T.Gul : T.Svak); SisteTekst = X + 3 + Sb; }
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
			const uint32_t F = C >= O ? T.Pluss : T.Minus;
			const int X0 = static_cast<int>(Xav(I)), Bx = std::max(3, static_cast<int>(Bunt / MinPerPx) - 2);
			const int Y0 = static_cast<int>(Yav(std::max(O, C))), Y1 = static_cast<int>(Yav(std::min(O, C)));
			L.Fyll({X0 + Bx / 2, static_cast<int>(Yav(B)), 1, static_cast<int>(Yav(A)) - static_cast<int>(Yav(B)) + 1}, F);
			L.Rund({X0, Y0, Bx, std::max(1, Y1 - Y0)}, Bx > 5 && Y1 - Y0 > 5 ? 2 : 0, F);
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
					L.FyllAlfa({Xx, static_cast<int>(Yy), 1, G.Y + G.H - static_cast<int>(Yy)}, T.Valg, 0.16 * (1 - 0.85 * (Yy - G.Y) / G.H));
				}
				L.Linje(Fx, Fy, X, Y, T.Valg, 2.2);
			}
			Fx = X; Fy = Y;
		}
	}
	if (Folg && M.Aapent())
	{
		const double X = Xav(Siste) + 1, Y = Yav(In.Kurs), Puls = std::fmod(Klokke, 1.4) / 1.4;
		L.Prikk(X, Y, 4 + 9 * Puls, T.Valg, 0.4 * (1 - Puls));
		L.Prikk(X, Y, 3.5, T.Lys);
	}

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
		const Rekt Mr{static_cast<int>(Xav(Ny.Handelsminutt)) - 9, G.Y + G.H - 24, 18, 18};
		const bool O = Over(Mr);
		if (O) { PekNyhet = static_cast<int>(N); L.Loddrett(Mr.X + 9, G.Y, Mr.Y, T.Gul, 3); }
		const uint32_t Nf = M.Vansk == EVansk::Hard || !Ny.Retning ? T.Gul : Ny.Retning > 0 ? T.Pluss : T.Minus;
		L.Rund(Mr, 9, O || !Ny.Lest ? Nf : Bland(T.Strek, Nf, 0.25));
		L.TekstM(ESkrift::LitenFet, Mr, "N", O || !Ny.Lest ? T.Mork : T.Svak);
	}
	if (P.Antall) L.Vannrett(G.X, G.X + G.B, static_cast<int>(Yav(P.Snitt)), T.Blaa, 4);
	L.Klipp(FoerKlipp);

	// Priskors under linjene, så de kan gripes
	const bool FriGraf = Pa && PekNyhet < 0;
	auto Merkelapp = [&](double K, uint32_t F, uint32_t Fg, const std::string& S) {
		const int Y = std::clamp(static_cast<int>(Yav(K)), G.Y + 11, G.Y + G.H - 11);
		L.Rund({G.X + G.B + 2, Y - 11, AkseB - 4, 22}, 5, F);
		L.TekstM(ESkrift::LitenFet, {G.X + G.B + 2, Y - 11, AkseB - 4, 22}, S, Fg);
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
		const Rekt Lapp{G.X + 12, Y - 11, Sb, 22}, Kryss{Lapp.X + Sb - 20, Lapp.Y, 20, 22};
		const bool O = Over(Grep) || Over(Lapp);
		OverLinje |= O;
		L.Vannrett(G.X, G.X + G.B, Y, F, DraLinje == Id || O ? 0 : 5);
		L.Rund(Lapp, 6, F);
		L.Tekst(ESkrift::LitenFet, Lapp.X + 8, Lapp.Y + 3, S, T.Mork);
		L.TekstM(ESkrift::LitenFet, Kryss, "x", T.Mork);
		if (Klikket(Kryss)) { K = 0; DraLinje = 0; DraGraf = false; Lyder.push_back(ELyd::Klikk); return; }
		if (NyNed && O && !Kryss.Inni(Mx, My)) { DraLinje = Id; DraGraf = false; }
		if (NyNed && Kryss.Inni(Mx, My)) DraGraf = false;
		if (DraLinje == Id && Ned) K = std::max(0.01, Kav(std::clamp(My, G.Y + 2, G.Y + G.H - 2)));
	};
	if (P.Antall)
	{
		Drabar(1, P.Stopp, T.Minus, "Stop");
		Drabar(2, P.Maal, T.Pluss, "Target");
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
		L.Loddrett(Mx, G.Y, G.Y + G.H, T.Svak, 2);
		L.Vannrett(G.X, G.X + G.B, My, T.Svak, 2);
		Merkelapp(Kav(My), T.Felt, T.Lys, Tall(Kav(My), 2));
		const int64_t Kt = Marked::KalenderFraHandel(PekMin);
		const std::string S = Marked::Dato(Kt) + " " + Marked::Klokkeslett(Kt);
		const int Sb = L.Bredde(ESkrift::LitenFet, S) + 18;
		const Rekt Tid{std::clamp(Mx - Sb / 2, G.X, G.X + G.B - Sb), G.Y + G.H + 1, Sb, 22};
		L.Rund(Tid, 5, T.Felt);
		L.TekstM(ESkrift::LitenFet, Tid, S, T.Lys);
		if (Peket.I0 >= 0)
		{
			const std::string Info = "Open " + Tall(Peket.O, 2) + "   Close " + Tall(Peket.C, 2) + "   High " + Tall(Peket.Ho, 2) + "   Low " + Tall(Peket.Lo, 2);
			const int Ib = L.Bredde(ESkrift::Liten, Info) + 20;
			L.Rund({G.X + 12, G.Y + 4, Ib, 24}, 6, T.Panel, 0.9);
			L.Tekst(ESkrift::Liten, G.X + 22, G.Y + 7, Info, Peket.C >= Peket.O ? T.Pluss : T.Minus);
		}
	}
	if (!Folg && Knapp({G.X + G.B - 92, G.Y + 6, 84, 28}, "To now")) { Folg = true; DraGraf = false; }

	if (PekNyhet >= 0)
	{
		const Nyhet& N = M.Nyheter[PekNyhet];
		const int Bt = std::min(420, std::max(L.Bredde(ESkrift::Fet, N.Tittel), 200) + 32);
		const Rekt B{std::clamp(Mx - Bt / 2, G.X + 4, G.X + G.B - Bt - 4), G.Y + G.H - 98, Bt, 64};
		Flytende(B);
		L.TekstKutt(ESkrift::Fet, B.X + 16, B.Y + 11, Bt - 28, N.Tittel, T.Blekk);
		L.Tekst(ESkrift::Liten, B.X + 16, B.Y + 35, Marked::Dato(N.Tid) + " at " + Marked::Klokkeslett(N.Tid) + ". Click to read.", T.Svak);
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
		for (const Menyvalg& V : Mn.Valg) Mn.B = std::max(Mn.B, L.Bredde(ESkrift::Normal, V.Tekst) + 44);
		Hoyreklikk = Mn;
		Lyder.push_back(ELyd::Klikk);
	}
	if (!Ned) DraGraf = false;
}

void Maskin::TegnMeny()
{
	Meny& Mn = Hoyreklikk;
	const int Rh = 36, H = static_cast<int>(Mn.Valg.size()) * Rh + 12;
	const Rekt R{std::min(Mn.X, SkjermB - Mn.B - 4), std::min(Mn.Y, SkjermH - LinjeHoyde - H - 4), Mn.B, H};
	Flytende(R);
	int Id = 0;
	for (size_t I = 0; I < Mn.Valg.size(); ++I)
	{
		const Menyvalg& V = Mn.Valg[I];
		const Rekt Rad{R.X + 6, R.Y + 6 + static_cast<int>(I) * Rh, R.B - 12, Rh};
		const bool O = V.Paa && Over(Rad);
		if (O) L.Rund(Rad, 8, T.Lys, 0.12);
		L.Tekst(ESkrift::Normal, Rad.X + 14, Rad.Y + 8, V.Tekst, O ? T.Lys : V.Paa ? T.Blekk : T.Avslaatt);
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
	const double Gv = (In.Kurs - M.Pos[Valgt].Snitt) * N;
	const std::string F = Kjop ? M.Kjop(Valgt, N) : M.Selg(Valgt, N);
	StatusFeil = !F.empty();
	Status = StatusFeil ? F : In.Fond ? std::string("Your fund ") + (Kjop ? "purchase" : "sale") + " goes through at 16:30."
		: (Kjop ? "Bought " : "Sold ") + Tall(static_cast<double>(N)) + " at $" + Tall(In.Kurs, 2) + "." + (Kjop ? "" : (Gv >= 0 ? " Profit " : " Loss ") + Dollar(std::fabs(Gv)) + ".");
	StatusTid = 6;
	NyttTall = true;
	Lyder.push_back(StatusFeil ? ELyd::Feil : Kjop ? ELyd::Kjop : ELyd::Salg);
}

void Maskin::TegnHandel(const Rekt& R)
{
	const Instrument& In = M.Instr[Valgt];
	const Posisjon& P = M.Pos[Valgt];
	const int64_t Mk = M.MaksKjop(Valgt);
	Kort(R, T.Panel);
	const int X = R.X + 16, B = R.B - 32;
	int Y = R.Y + 14;
	L.Tekst(ESkrift::Stor, X, Y, "Trade", T.Lys);
	Y += 38;
	L.Tekst(ESkrift::Liten, X, Y, In.Fond ? "Number of units" : "Number of shares", T.Svak);
	Y += 22;
	auto Sett = [&](int64_t N) { Antall = std::max<int64_t>(0, N); NyttTall = true; };
	if (Knapp({X, Y, 44, 44}, "-", false, true, 0, 0, ESkrift::Stor)) Sett(Antall - (Antall > 100 ? 10 : 1));
	const Rekt Fe{X + 50, Y, B - 100, 44};
	L.Rund(Fe, 8, T.Graf); L.RundKant(Fe, 8, T.Valg, 0.55);
	const std::string An = Tall(static_cast<double>(Antall));
	L.TekstM(ESkrift::Stor, Fe, An, T.Lys);
	if (std::fmod(Klokke, 1.0) < 0.5) L.Fyll({Fe.X + (Fe.B + L.Bredde(ESkrift::Stor, An)) / 2 + 3, Fe.Y + 11, 2, 22}, T.Valg);
	if (Knapp({X + B - 44, Y, 44, 44}, "+", false, true, 0, 0, ESkrift::Stor)) Sett(Antall + (Antall >= 100 ? 10 : 1));
	Y += 52;
	const int Kb = (B - 18) / 4;
	if (Knapp({X, Y, Kb, 32}, "10")) Sett(10);
	if (Knapp({X + Kb + 6, Y, Kb, 32}, "50")) Sett(50);
	if (Knapp({X + 2 * (Kb + 6), Y, Kb, 32}, "Half")) Sett(std::max<int64_t>(1, Mk / 2));
	if (Knapp({X + 3 * (Kb + 6), Y, Kb, 32}, "Max")) Sett(Mk);
	Y += 46;
	const double Sum = Antall * In.Kurs;
	auto Rad = [&](const char* Nv, const std::string& V, uint32_t F, ESkrift S = ESkrift::Normal) {
		L.Tekst(ESkrift::Normal, X, Y, Nv, T.Svak);
		L.TekstH(S, X + B, Y, V, F);
		Y += 26;
	};
	Rad("Cost", Dollar(Sum), T.Blekk, ESkrift::Fet);
	Rad("Fee", In.Fond ? "None" : Dollar(M.Kurtasje(Sum)), T.Blekk);
	Y += 6;
	if (Knapp({X, Y, (B - 8) / 2, 48}, "Buy", false, Antall > 0 && Antall <= Mk, T.Knapp1, T.Lys, ESkrift::Stor)) Handle(true, Antall);
	if (Knapp({X + (B - 8) / 2 + 8, Y, (B - 8) / 2, 48}, "Sell", false, Antall > 0 && P.Antall >= Antall, T.Knapp2, T.Lys, ESkrift::Stor)) Handle(false, Antall);
	Y += 58;
	if (StatusTid > 0) L.TekstAvsnitt(ESkrift::Liten, {X, Y, B, 0}, Status, StatusFeil ? T.Minus : T.Pluss, 3);
	else if (In.Fond) L.TekstAvsnitt(ESkrift::Liten, {X, Y, B, 0}, "Fund orders go through at 16:30.", T.Svak, 3);
	Y += 46;

	L.Fyll({X, Y, B, 1}, T.Strek);
	Y += 16;
	L.Tekst(ESkrift::Stor, X, Y, "You own", T.Lys);
	L.TekstH(ESkrift::Stor, X + B, Y, Tall(static_cast<double>(P.Antall)), P.Antall ? T.Lys : T.Avslaatt);
	Y += 36;
	double Venter = 0;
	for (const Fondsordre& O : M.Fondsordrer) if (O.Instr == Valgt && O.Kjop) Venter += O.Belop;
	if (Venter > 0) Rad("Waiting for 16:30", Dollar(Venter), T.Gul);
	if (P.Antall)
	{
		const double Gv = (In.Kurs - P.Snitt) * P.Antall;
		Rad("Worth", Dollar(P.Antall * In.Kurs), T.Blekk, ESkrift::Fet);
		Rad("Bought at", Tall(P.Snitt, 2), T.Blekk);
		Rad(Gv >= 0 ? "Profit" : "Loss", Dollar(std::fabs(Gv)) + " (" + Prosent(In.Kurs / P.Snitt - 1) + ")", Gv >= 0 ? T.Pluss : T.Minus, ESkrift::Fet);
		Y += 6;
		if (Y + 36 < R.Y + R.H && Knapp({X, Y, B, 34}, "Select all I own")) Sett(P.Antall);
	}
	else if (Venter <= 0) L.TekstAvsnitt(ESkrift::Normal, {X, Y, B, 0}, "Type an amount with the number keys, or click in the chart to trade there.", T.Svak, 4);
}

// ---------------------------------------------------------------- Børsavisen

void Maskin::TegnNyheter(const Rekt& R)
{
	const int ListeB = 350;
	const Rekt Li{R.X, R.Y, ListeB, R.H};
	Kort(Li, T.Panel);
	const Rekt Inni = Li.Krymp(6);
	const int Rh = 66, N = static_cast<int>(M.Nyheter.size());
	const Rekt K = L.Klippet();
	L.Klipp(Inni.Snitt(K));
	for (int I = 0; I < N; ++I)
	{
		const Rekt Rad{Inni.X, Inni.Y + I * Rh - NyRull, Inni.B - 14, Rh - 2};
		if (Rad.Y > Inni.Y + Inni.H || Rad.Y + Rh < Inni.Y) continue;
		Nyhet& Ny = M.Nyheter[static_cast<size_t>(N - 1 - I)];
		if (NyValgt == N - 1 - I) L.Rund(Rad, 8, T.ValgFlate); else if (Over(Rad)) L.Rund(Rad, 8, T.Lys, 0.05);
		const bool Hint = M.Vansk != EVansk::Hard && Ny.Retning;
		if (Hint) L.Trekant(Rad.X + 12, Ny.Retning > 0 ? Rad.Y + 39 : Rad.Y + 45, 7, Ny.Retning > 0, Ny.Retning > 0 ? T.Pluss : T.Minus);
		else if (!Ny.Lest) L.Prikk(Rad.X + 12, Rad.Y + 43, 3.5, T.Valg);
		L.TekstKutt(ESkrift::Liten, Rad.X + 24, Rad.Y + 11, Rad.B - 34, Marked::Dato(Ny.Tid) + " " + Marked::Klokkeslett(Ny.Tid) + (Ny.Selskap >= 0 ? "   " + M.Instr[Ny.Selskap].Navn : "   Whole market"), T.Svak);
		L.TekstKutt(Ny.Lest ? ESkrift::Normal : ESkrift::Fet, Rad.X + 24, Rad.Y + 32, Rad.B - 34, Ny.Tittel, Ny.Lest ? T.Blekk : T.Lys);
		if (Klikket(Rad)) { NyValgt = N - 1 - I; Lyder.push_back(ELyd::Klikk); }
	}
	Rullefelt(Inni, NyRull, N * Rh);
	L.Klipp(K);

	const Rekt Av{R.X + ListeB + 12, R.Y, R.B - ListeB - 12, R.H};
	Kort(Av, T.Panel);
	const int Bb = std::min(640, Av.B - 64), Ax = Av.X + (Av.B - Bb) / 2;
	L.Tekst(ESkrift::AvisTittel, Ax, Av.Y + 18, "The Market Post", T.Lys);
	L.TekstH(ESkrift::Liten, Ax + Bb, Av.Y + 28, Marked::Dato(M.Naa), T.Svak);
	L.Fyll({Ax, Av.Y + 60, Bb, 1}, T.Strek); L.Fyll({Ax, Av.Y + 59, 60, 3}, T.Valg);
	if (NyValgt < 0 || NyValgt >= N)
	{
		L.TekstM(ESkrift::Normal, Av, "No news yet. The first stories arrive while the market is open.", T.Svak);
		return;
	}
	Nyhet& Ny = M.Nyheter[static_cast<size_t>(NyValgt)];
	Ny.Lest = true;
	int Y = Av.Y + 88;
	Y += L.TekstAvsnitt(ESkrift::AvisSvaer, {Ax, Y, Bb, 0}, Ny.Tittel, T.Lys, -4) + 12;
	L.Tekst(ESkrift::Liten, Ax, Y, Ny.Kilde + ", " + Marked::Dato(Ny.Tid) + " at " + Marked::Klokkeslett(Ny.Tid), T.Svak);
	Y += 34;
	Y += L.TekstAvsnitt(ESkrift::AvisTekst, {Ax, Y, Bb, 0}, Ny.Tekst, T.Blekk, 6) + 24;
	if (M.Vansk != EVansk::Hard)
	{
		const std::string Hvem = Ny.Selskap >= 0 ? M.Instr[Ny.Selskap].Navn : "the whole market";
		const uint32_t F = Ny.Retning > 0 ? T.Pluss : Ny.Retning < 0 ? T.Minus : T.Svak;
		L.Rund({Ax, Y, 4, 46}, 2, F);
		L.Tekst(ESkrift::Fet, Ax + 18, Y, Ny.Retning > 0 ? "Good for " + Hvem : Ny.Retning < 0 ? "Bad for " + Hvem : "Won't affect the price", F);
		L.TekstKutt(ESkrift::Normal, Ax + 18, Y + 24, Bb - 18, Ny.Retning > 0 ? "The price usually rises over the next hour or so." : Ny.Retning < 0 ? "The price usually falls over the next hour or so." : "Nice to know, but nothing to trade on.", T.Svak);
		Y += 66;
	}
	if (Ny.Selskap >= 0)
	{
		const Instrument& In = M.Instr[Ny.Selskap];
		const Rekt B{Ax, Y, Bb, 76};
		Kort(B, T.Felt);
		L.Bilde(static_cast<EBilde>(static_cast<int>(EBilde::Logo) + Ny.Selskap), B.X + 18, B.Y + 18);
		L.Tekst(ESkrift::Fet, B.X + 72, B.Y + 16, In.Navn + "   " + Tall(In.Kurs, 2), T.Lys);
		L.Tekst(ESkrift::Normal, B.X + 72, B.Y + 39, Prosent(M.Endring(Ny.Selskap)) + " today", M.Endring(Ny.Selskap) >= 0 ? T.Pluss : T.Minus);
		if (Knapp({B.X + B.B - 138, B.Y + 20, 120, 36}, "View chart", false, true, Bland(T.Felt, T.Lys, 0.1))) VisGraf(Ny.Selskap);
	}
}

// ---------------------------------------------------------------- E-post

void Maskin::TegnEpost(const Rekt& R)
{
	const int ListeB = 350, Rh = 66, N = static_cast<int>(M.Post.size());
	const Rekt Li{R.X, R.Y, ListeB, R.H};
	Kort(Li, T.Panel);
	const Rekt Inni = Li.Krymp(6), K = L.Klippet();
	auto Merke = [&](const std::string& Fra, double X, double Y, double S) { // rund avsenderbrikke med forbokstav
		uint32_t H = 7;
		for (char C : Fra) H = H * 31 + static_cast<uint8_t>(C);
		static const uint32_t Farger[] = {0x5A6FDC, 0x178A54, 0xB4552D, 0x8A4FBF, 0x1E7F96, 0xB03A63};
		L.Prikk(X, Y, S, Farge(Farger[H % 6]));
		L.TekstM(ESkrift::Fet, {static_cast<int>(X - S), static_cast<int>(Y - S), static_cast<int>(2 * S), static_cast<int>(2 * S)}, Fra.substr(0, 1), T.Lys);
	};
	L.Klipp(Inni.Snitt(K));
	for (int I = 0; I < N; ++I)
	{
		const Rekt Rad{Inni.X, Inni.Y + I * Rh - PostRull, Inni.B - 14, Rh - 2};
		if (Rad.Y > Inni.Y + Inni.H || Rad.Y + Rh < Inni.Y) continue;
		const Epost& E = M.Post[static_cast<size_t>(N - 1 - I)];
		if (PostValgt == N - 1 - I) L.Rund(Rad, 8, T.ValgFlate); else if (Over(Rad)) L.Rund(Rad, 8, T.Lys, 0.05);
		const ESkrift S = E.Lest ? ESkrift::Normal : ESkrift::Fet;
		Merke(E.Fra, Rad.X + 28, Rad.Y + Rad.H / 2.0, 17);
		const std::string Tid = Marked::Dato(E.Tid) + " " + Marked::Klokkeslett(E.Tid);
		L.TekstH(ESkrift::Liten, Rad.X + Rad.B - 8, Rad.Y + 12, Tid, T.Svak);
		L.TekstKutt(S, Rad.X + 56, Rad.Y + 10, Rad.B - 74 - L.Bredde(ESkrift::Liten, Tid), E.Fra, T.Blekk);
		L.TekstKutt(ESkrift::Normal, Rad.X + 56, Rad.Y + 33, Rad.B - 80, E.Emne, E.Lest ? T.Svak : T.Blekk);
		if (!E.Lest) L.Prikk(Rad.X + Rad.B - 13, Rad.Y + 43, 4, T.Valg);
		if (Klikket(Rad)) { PostValgt = N - 1 - I; Lyder.push_back(ELyd::Klikk); }
	}
	Rullefelt(Inni, PostRull, N * Rh);
	L.Klipp(K);

	const Rekt Br{R.X + ListeB + 12, R.Y, R.B - ListeB - 12, R.H};
	Kort(Br, T.Panel);
	if (PostValgt < 0 || PostValgt >= N) return;
	Epost& E = M.Post[static_cast<size_t>(PostValgt)];
	E.Lest = true;
	const bool Graf = E.Selskap >= 0;
	L.TekstKutt(ESkrift::Stor, Br.X + 28, Br.Y + 22, Br.B - (Graf ? 190 : 56), E.Emne, T.Lys);
	if (Graf && Knapp({Br.X + Br.B - 146, Br.Y + 18, 120, 36}, "View chart")) { VisGraf(E.Selskap); return; }
	Merke(E.Fra, Br.X + 46, Br.Y + 84, 18);
	L.Tekst(ESkrift::Fet, Br.X + 76, Br.Y + 65, E.Fra, T.Blekk);
	L.Tekst(ESkrift::Liten, Br.X + 76, Br.Y + 86, Marked::Dato(E.Tid) + " at " + Marked::Klokkeslett(E.Tid), T.Svak);
	L.Fyll({Br.X + 28, Br.Y + 118, Br.B - 56, 1}, T.Strek);
	L.TekstAvsnitt(ESkrift::Normal, {Br.X + 28, Br.Y + 140, std::min(600, Br.B - 56), 0}, E.Tekst, T.Blekk, 7);
}

// ---------------------------------------------------------------- Butikken

void Maskin::TegnButikk(const Rekt& R)
{
	L.Tekst(ESkrift::Svaer, R.X + 6, R.Y + 4, "Upgrade your setup", T.Lys);
	L.TekstH(ESkrift::Liten, R.X + R.B - 6, R.Y + 4, "Cash", T.Svak);
	L.TekstH(ESkrift::Stor, R.X + R.B - 6, R.Y + 21, Dollar(M.Kontanter), T.Blekk);
	const Rekt In{R.X, R.Y + 64, R.B, R.H - 64};
	const int N = static_cast<int>(EOppgradering::Antall), Mel = 14;
	const int B = (In.B - Mel * (N - 1)) / N;
	for (int I = 0; I < N; ++I)
	{
		const EOppgradering Op = static_cast<EOppgradering>(I);
		const Oppgradering& O = OppgraderingInfo(Op);
		const EBilde Bilde = static_cast<EBilde>(static_cast<int>(EBilde::Fiber) + I);
		const Rekt Ko{In.X + I * (B + Mel), In.Y, B, In.H};
		Kort(Ko, T.Panel);
		const Rekt Bi{Ko.X + 10, Ko.Y + 10, Ko.B - 20, 230};
		static const uint32_t Topp[] = {0x24406E, 0x4A2C6B, 0x5A3A22};
		L.RundOvergang(Bi, 8, Farge(Topp[I]), Farge(0x161B2A));
		int Bb, Bh; L.BildeStr(Bilde, Bb, Bh);
		const Rekt K = L.Klippet();
		L.Klipp(Bi.Snitt(K));
		L.Bilde(Bilde, Bi.X + (Bi.B - Bb) / 2, Bi.Y + (Bi.H - Bh) / 2);
		L.Klipp(K);
		int Y = Bi.Y + Bi.H + 16;
		L.Tekst(ESkrift::Stor, Ko.X + 20, Y, O.Navn, T.Lys); Y += 30;
		L.TekstKutt(ESkrift::Fet, Ko.X + 20, Y, Ko.B - 36, O.Kort, T.Valg); Y += 30;
		L.TekstAvsnitt(ESkrift::Normal, {Ko.X + 20, Y, Ko.B - 40, 0}, O.Tekst, T.Svak, 4);
		const Rekt Kn{Ko.X + 16, Ko.Y + Ko.H - 60, Ko.B - 32, 44};
		if (M.Har(Op)) { L.Rund(Kn, 8, T.Knapp1, 0.22); L.TekstM(ESkrift::Fet, Kn, "Installed", T.Pluss); }
		else if (Knapp(Kn, "Buy for " + Dollar(O.Pris), false, M.Kontanter >= O.Pris, T.Knapp1, T.Lys, ESkrift::Fet) && M.KjopOppgradering(Op))
		{
			Lyder.push_back(ELyd::Kjop);
			Si(O.Navn, "Installed and ready to use.");
		}
	}
}
}
