#include "Lerret.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace kjerne
{
Rekt Rekt::Snitt(const Rekt& R) const
{
	const int X0 = std::max(X, R.X), Y0 = std::max(Y, R.Y);
	const int X1 = std::min(X + B, R.X + R.B), Y1 = std::min(Y + H, R.Y + R.H);
	return {X0, Y0, std::max(0, X1 - X0), std::max(0, Y1 - Y0)};
}

uint32_t Bland(uint32_t A, uint32_t B, double T)
{
	const int V = static_cast<int>(std::clamp(T, 0.0, 1.0) * 256);
	const uint32_t Rb = (((A & 0xFF00FF) * (256 - V) + (B & 0xFF00FF) * V) >> 8) & 0xFF00FF;
	const uint32_t G = (((A & 0x00FF00) * (256 - V) + (B & 0x00FF00) * V) >> 8) & 0x00FF00;
	return 0xFF000000u | Rb | G;
}

namespace
{
// UTF-8 til Latin-1. Tegn skriftene ikke har, blir til spørsmålstegn.
uint8_t Neste(const std::string& T, size_t& I)
{
	const uint8_t C = static_cast<uint8_t>(T[I++]);
	if (C < 0x80) return C;
	if ((C & 0xE0) == 0xC0 && I < T.size())
	{
		const int U = (C & 0x1F) << 6 | (static_cast<uint8_t>(T[I++]) & 0x3F);
		return U < 256 ? static_cast<uint8_t>(U) : '?';
	}
	while (I < T.size() && (static_cast<uint8_t>(T[I]) & 0xC0) == 0x80) ++I;
	return '?';
}
}

bool Lerret::LastData(const std::vector<uint8_t>& D)
{
	size_t O = 0;
	auto Les = [&](void* Ut, size_t N) {
		if (N > D.size() - O) return false;
		std::memcpy(Ut, D.data() + O, N);
		O += N;
		return true;
	};
	char Merke[4];
	uint32_t N = 0;
	if (!Les(Merke, 4) || std::memcmp(Merke, "MDAT", 4) != 0 || !Les(&N, 4) || N != static_cast<uint32_t>(ESkrift::Antall)) return false;
	std::vector<Skrift> NyeS(N);
	for (Skrift& S : NyeS)
	{
		int32_t H[2];
		if (!Les(H, 8)) return false;
		S.Opp = H[0]; S.Ned = H[1];
		for (Tegn& T : S.T)
		{
			if (!Les(&T.Frem, 2)) return false;
			for (Glyf& G : T.G)
			{
				int16_t V[4];
				if (!Les(V, 8) || V[0] < 0 || V[1] < 0) return false;
				G.B = V[0]; G.H = V[1]; G.Venstre = V[2]; G.Opp = V[3];
				G.A.resize(static_cast<size_t>(G.B) * G.H);
				if (!G.A.empty() && !Les(G.A.data(), G.A.size())) return false;
			}
		}
	}
	if (!Les(&N, 4) || N != static_cast<uint32_t>(EBilde::Antall)) return false;
	std::vector<Bildedata> NyeB(N);
	for (Bildedata& B : NyeB)
	{
		int32_t H[2];
		if (!Les(H, 8) || H[0] <= 0 || H[1] <= 0 || H[0] > 4096 || H[1] > 4096) return false;
		B.B = H[0]; B.H = H[1];
		B.P.resize(static_cast<size_t>(B.B) * B.H);
		if (!Les(B.P.data(), B.P.size() * 4)) return false;
	}
	Skrifter = std::move(NyeS);
	Bilder = std::move(NyeB);
	return true;
}

void Lerret::Punkt(int X, int Y, uint32_t F, double A)
{
	if (!K.Inni(X, Y)) return;
	uint32_t& D = P[static_cast<size_t>(Y) * SkjermB + X];
	D = A >= 1 ? F : Bland(D, F, A);
}

void Lerret::Fyll(const Rekt& R, uint32_t F)
{
	const Rekt S = R.Snitt(K);
	for (int Y = S.Y; Y < S.Y + S.H; ++Y) std::fill_n(&P[static_cast<size_t>(Y) * SkjermB + S.X], S.B, F);
}
void Lerret::FyllAlfa(const Rekt& R, uint32_t F, double A)
{
	const Rekt S = R.Snitt(K);
	for (int Y = S.Y; Y < S.Y + S.H; ++Y)
		for (int X = S.X; X < S.X + S.B; ++X) { uint32_t& D = P[static_cast<size_t>(Y) * SkjermB + X]; D = Bland(D, F, A); }
}
double Lerret::Dekning(const Rekt& R, int Rad, int X, int Y)
{
	const double Dx = std::max({R.X + Rad - (X + 0.5), X + 0.5 - (R.X + R.B - Rad), 0.0});
	const double Dy = std::max({R.Y + Rad - (Y + 0.5), Y + 0.5 - (R.Y + R.H - Rad), 0.0});
	if (Dx <= 0 || Dy <= 0) return 1;
	return std::clamp(Rad + 0.5 - std::sqrt(Dx * Dx + Dy * Dy), 0.0, 1.0);
}
void Lerret::Rund(const Rekt& R, int Rad, uint32_t F, double A)
{
	Rad = std::min({Rad, R.B / 2, R.H / 2});
	auto Midt = [&](const Rekt& M) { if (A >= 1) Fyll(M, F); else FyllAlfa(M, F, A); };
	Midt({R.X, R.Y + Rad, R.B, R.H - 2 * Rad});
	Midt({R.X + Rad, R.Y, R.B - 2 * Rad, Rad});
	Midt({R.X + Rad, R.Y + R.H - Rad, R.B - 2 * Rad, Rad});
	for (int Y = 0; Y < Rad; ++Y)
		for (int X = 0; X < Rad; ++X)
		{
			const double D = Dekning(R, Rad, R.X + X, R.Y + Y) * A;
			if (D <= 0) continue;
			const int X1 = R.X + R.B - 1 - X, Y1 = R.Y + R.H - 1 - Y;
			Punkt(R.X + X, R.Y + Y, F, D); Punkt(X1, R.Y + Y, F, D); Punkt(R.X + X, Y1, F, D); Punkt(X1, Y1, F, D);
		}
}
void Lerret::RundKant(const Rekt& R, int Rad, uint32_t F, double A)
{
	Rad = std::min({Rad, R.B / 2, R.H / 2});
	FyllAlfa({R.X + Rad, R.Y, R.B - 2 * Rad, 1}, F, A); FyllAlfa({R.X + Rad, R.Y + R.H - 1, R.B - 2 * Rad, 1}, F, A);
	FyllAlfa({R.X, R.Y + Rad, 1, R.H - 2 * Rad}, F, A); FyllAlfa({R.X + R.B - 1, R.Y + Rad, 1, R.H - 2 * Rad}, F, A);
	for (int Y = 0; Y < Rad; ++Y)
		for (int X = 0; X < Rad; ++X)
		{
			const double D = (Dekning(R, Rad, R.X + X, R.Y + Y) - Dekning(R.Krymp(1), Rad - 1, R.X + X, R.Y + Y) * (X && Y ? 1 : 0)) * A;
			if (D <= 0) continue;
			const int X1 = R.X + R.B - 1 - X, Y1 = R.Y + R.H - 1 - Y;
			Punkt(R.X + X, R.Y + Y, F, D); Punkt(X1, R.Y + Y, F, D); Punkt(R.X + X, Y1, F, D); Punkt(X1, Y1, F, D);
		}
}
void Lerret::RundOvergang(const Rekt& R, int Rad, uint32_t Topp, uint32_t Bunn)
{
	Rad = std::min({Rad, R.B / 2, R.H / 2});
	const Rekt S = R.Snitt(K);
	for (int Y = S.Y; Y < S.Y + S.H; ++Y)
	{
		const uint32_t F = Bland(Topp, Bunn, static_cast<double>(Y - R.Y) / std::max(1, R.H - 1));
		const bool Hj = Y < R.Y + Rad || Y >= R.Y + R.H - Rad;
		for (int X = S.X; X < S.X + S.B; ++X)
		{
			const double D = Hj ? Dekning(R, Rad, X, Y) : 1;
			if (D > 0) Punkt(X, Y, F, D);
		}
	}
}
void Lerret::RundBilde(const Rekt& R, int Rad, EBilde N, uint32_t Tone, double A)
{
	if (static_cast<size_t>(N) >= Bilder.size()) return;
	const Bildedata& B = Bilder[static_cast<size_t>(N)];
	const Rekt S = R.Snitt(K).Snitt({0, 0, B.B, B.H});
	for (int Y = S.Y; Y < S.Y + S.H; ++Y)
	{
		const bool Hj = Y < R.Y + Rad || Y >= R.Y + R.H - Rad;
		for (int X = S.X; X < S.X + S.B; ++X)
		{
			const double D = Hj ? Dekning(R, Rad, X, Y) : 1;
			if (D > 0) Punkt(X, Y, Bland(B.P[static_cast<size_t>(Y) * B.B + X], Tone, A), D);
		}
	}
}
void Lerret::Skygge(const Rekt& R, int Rad, int Myk, double A)
{
	const Rekt Y0 = Rekt{R.X - Myk, R.Y - Myk, R.B + 2 * Myk, R.H + 2 * Myk}.Snitt(K);
	const Rekt In = R.Krymp(Rad);
	for (int Y = Y0.Y; Y < Y0.Y + Y0.H; ++Y)
		for (int X = Y0.X; X < Y0.X + Y0.B; ++X)
		{
			if (X >= In.X && X < In.X + In.B && Y >= R.Y && Y < R.Y + R.H - Rad) { X = In.X + In.B - 1; continue; }
			const double Dx = std::max({In.X - X, X - (In.X + In.B - 1), 0}), Dy = std::max({In.Y - Y, Y - (In.Y + In.H - 1), 0});
			const double D = std::max(0.0, std::sqrt(Dx * Dx + Dy * Dy) - Rad) / Myk;
			if (D < 1) Punkt(X, Y, 0xFF000000u, A * (1 - D) * (1 - D));
		}
}
void Lerret::Prikk(double Cx, double Cy, double Rad, uint32_t F, double A)
{
	for (int Y = static_cast<int>(Cy - Rad - 1); Y <= Cy + Rad + 1; ++Y)
		for (int X = static_cast<int>(Cx - Rad - 1); X <= Cx + Rad + 1; ++X)
		{
			const double D = std::clamp(Rad + 0.5 - std::hypot(X + 0.5 - Cx, Y + 0.5 - Cy), 0.0, 1.0);
			if (D > 0) Punkt(X, Y, F, D * A);
		}
}
void Lerret::Ramme(const Rekt& R, uint32_t F)
{
	Fyll({R.X, R.Y, R.B, 1}, F); Fyll({R.X, R.Y + R.H - 1, R.B, 1}, F);
	Fyll({R.X, R.Y, 1, R.H}, F); Fyll({R.X + R.B - 1, R.Y, 1, R.H}, F);
}
void Lerret::Vannrett(int X0, int X1, int Y, uint32_t F, int Prikk)
{
	if (!Prikk) { Fyll({X0, Y, X1 - X0, 1}, F); return; }
	for (int X = X0; X < X1; ++X) if ((X - X0) / Prikk % 2 == 0) Punkt(X, Y, F, 1);
}
void Lerret::Loddrett(int X, int Y0, int Y1, uint32_t F, int Prikk)
{
	if (!Prikk) { Fyll({X, Y0, 1, Y1 - Y0}, F); return; }
	for (int Y = Y0; Y < Y1; ++Y) if ((Y - Y0) / Prikk % 2 == 0) Punkt(X, Y, F, 1);
}
void Lerret::Linje(double X0, double Y0, double X1, double Y1, uint32_t F, double Br)
{
	const bool Bratt = std::fabs(Y1 - Y0) > std::fabs(X1 - X0);
	if (Bratt) { std::swap(X0, Y0); std::swap(X1, Y1); }
	if (X0 > X1) { std::swap(X0, X1); std::swap(Y0, Y1); }
	const double St = X1 - X0 < 1e-9 ? 0 : (Y1 - Y0) / (X1 - X0);
	const double Halv = Br * 0.5 * std::sqrt(1 + St * St);
	for (int X = static_cast<int>(std::floor(X0 + 0.5)); X <= static_cast<int>(std::floor(X1 + 0.5)); ++X)
	{
		const double Y = Y0 + St * (std::clamp<double>(X, X0, X1) - X0);
		for (int V = static_cast<int>(std::floor(Y - Halv)); V <= static_cast<int>(std::ceil(Y + Halv)); ++V)
		{
			const double A = std::min(1.0, Halv + 0.5 - std::fabs(V - Y));
			if (A > 0.02) { if (Bratt) Punkt(V, X, F, A); else Punkt(X, V, F, A); }
		}
	}
}
void Lerret::Trekant(int X, int Y, int Str, bool Opp, uint32_t F)
{
	for (int I = 0; I < Str; ++I) Fyll({X - I, Opp ? Y + I : Y - I, 2 * I + 1, 1}, F);
}

void Lerret::BildeStr(EBilde B, int& Br, int& H) const
{
	Br = H = 0;
	if (static_cast<size_t>(B) < Bilder.size()) { Br = Bilder[static_cast<size_t>(B)].B; H = Bilder[static_cast<size_t>(B)].H; }
}
void Lerret::Bilde(EBilde N, int X0, int Y0, double A)
{
	if (static_cast<size_t>(N) >= Bilder.size()) return;
	const Bildedata& B = Bilder[static_cast<size_t>(N)];
	const Rekt S = Rekt{X0, Y0, B.B, B.H}.Snitt(K);
	if (N == EBilde::Bakgrunn)
	{
		for (int Y = S.Y; Y < S.Y + S.H; ++Y)
			std::copy_n(&B.P[static_cast<size_t>(Y - Y0) * B.B + (S.X - X0)], S.B, &P[static_cast<size_t>(Y) * SkjermB + S.X]);
		return;
	}
	for (int Y = S.Y; Y < S.Y + S.H; ++Y)
		for (int X = S.X; X < S.X + S.B; ++X)
		{
			const uint32_t C = B.P[static_cast<size_t>(Y - Y0) * B.B + (X - X0)];
			if (C >> 24) Punkt(X, Y, C | 0xFF000000u, (C >> 24) / 255.0 * A);
		}
}

int Lerret::LinjeH(ESkrift S) const { return Skrifter.empty() ? 14 : Skrifter[static_cast<size_t>(S)].Opp + Skrifter[static_cast<size_t>(S)].Ned; }
int Lerret::Bredde(ESkrift S, const std::string& T) const
{
	if (Skrifter.empty()) return 0;
	int B = 0;
	for (size_t I = 0; I < T.size();) B += Skrifter[static_cast<size_t>(S)].T[Neste(T, I)].Frem;
	return (B + 63) / 64;
}
void Lerret::Tekst(ESkrift S, int X, int Y, const std::string& T, uint32_t F)
{
	if (Skrifter.empty()) return;
	const Skrift& Sk = Skrifter[static_cast<size_t>(S)];
	int X64 = X * 64;
	for (size_t I = 0; I < T.size();)
	{
		const Tegn& Te = Sk.T[Neste(T, I)];
		const Glyf& G = Te.G[(X64 & 63) / 16];
		const int Gx0 = (X64 >> 6) + G.Venstre, Gy0 = Y + Sk.Opp - G.Opp;
		if (Gx0 >= K.X + K.B) break;
		for (int Gy = 0; Gy < G.H; ++Gy)
			for (int Gx = 0; Gx < G.B; ++Gx)
				if (const uint8_t A = G.A[static_cast<size_t>(Gy) * G.B + Gx]) Punkt(Gx0 + Gx, Gy0 + Gy, F, A / 255.0);
		X64 += Te.Frem;
	}
}
void Lerret::TekstH(ESkrift S, int Xh, int Y, const std::string& T, uint32_t F) { Tekst(S, Xh - Bredde(S, T), Y, T, F); }
void Lerret::TekstM(ESkrift S, const Rekt& R, const std::string& T, uint32_t F)
{
	Tekst(S, R.X + (R.B - Bredde(S, T)) / 2, R.Y + (R.H - LinjeH(S)) / 2, T, F);
}
void Lerret::TekstKutt(ESkrift S, int X, int Y, int MaksB, const std::string& T, uint32_t F)
{
	if (Bredde(S, T) <= MaksB) { Tekst(S, X, Y, T, F); return; }
	std::string U = T;
	while (!U.empty() && Bredde(S, U + "...") > MaksB)
	{
		while (!U.empty() && (static_cast<uint8_t>(U.back()) & 0xC0) == 0x80) U.pop_back();
		if (!U.empty()) U.pop_back();
	}
	Tekst(S, X, Y, U + "...", F);
}
int Lerret::TekstAvsnitt(ESkrift S, const Rekt& R, const std::string& T, uint32_t F, int Ekstra, bool Mal)
{
	int Y = R.Y;
	const int Lh = LinjeH(S) + Ekstra;
	std::string Linje;
	auto Ut = [&] { if (!Mal) Tekst(S, R.X, Y, Linje, F); Y += Lh; Linje.clear(); };
	size_t I = 0;
	while (I < T.size())
	{
		if (T[I] == '\n') { Ut(); ++I; continue; }
		size_t E = I;
		while (E < T.size() && T[E] != ' ' && T[E] != '\n') ++E;
		const std::string Ord = T.substr(I, E - I);
		const std::string Prov = Linje.empty() ? Ord : Linje + " " + Ord;
		if (!Linje.empty() && Bredde(S, Prov) > R.B) { Ut(); Linje = Ord; }
		else Linje = Prov;
		I = E < T.size() && T[E] == ' ' ? E + 1 : E;
	}
	if (!Linje.empty()) Ut();
	return Y - R.Y;
}
}
