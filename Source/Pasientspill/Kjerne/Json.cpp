#include "Json.h"

#include <charconv>
#include <cstdint>
#include <cstring>
#include <system_error>
#include <utility>

namespace kjerne
{
namespace
{
constexpr int MaksDybde = 64;

class Tolk
{
public:
	explicit Tolk(const std::string& Kilde) : K(Kilde) {}

	bool Alt(Json& Ut)
	{
		if (K.compare(0, 3, "\xEF\xBB\xBF") == 0) P = 3;
		if (!Verdi(Ut, 0)) return false;
		Mellomrom();
		return P == K.size() || Stopp(U8(u8"det står noe etter slutten"));
	}

	std::string Feil;

private:
	const std::string& K;
	size_t P = 0;
	int Linje = 1;

	char Naa() const { return P < K.size() ? K[P] : '\0'; }

	bool Stopp(const std::string& Hva)
	{
		if (Feil.empty()) Feil = "linje " + std::to_string(Linje) + ": " + Hva;
		return false;
	}

	void Mellomrom()
	{
		while (P < K.size() && (K[P] == ' ' || K[P] == '\t' || K[P] == '\r' || K[P] == '\n'))
		{
			if (K[P] == '\n') ++Linje;
			++P;
		}
	}

	bool Ord(const char* Navn)
	{
		const size_t N = std::strlen(Navn);
		if (K.compare(P, N, Navn) != 0) return Stopp("ukjent verdi");
		P += N;
		return true;
	}

	bool Verdi(Json& Ut, int Dybde)
	{
		Mellomrom();
		Ut.Linje = Linje;
		if (Dybde > MaksDybde) return Stopp(U8(u8"for mange nivåer"));
		switch (Naa())
		{
		case '{': return Objekt(Ut, Dybde);
		case '[': return Liste(Ut, Dybde);
		case '"': Ut.Type = EJson::Tekst; return Streng(Ut.Tekst);
		case 't': Ut.Type = EJson::Bool; Ut.Sann = true; return Ord("true");
		case 'f': Ut.Type = EJson::Bool; return Ord("false");
		case 'n': return Ord("null");
		default: return Tallet(Ut);
		}
	}

	bool Objekt(Json& Ut, int Dybde)
	{
		Ut.Type = EJson::Objekt;
		++P;
		Mellomrom();
		if (Naa() == '}') { ++P; return true; }
		while (true)
		{
			Mellomrom();
			if (Naa() != '"') return Stopp(U8(u8"ventet et feltnavn i anførselstegn"));
			std::string Navn;
			if (!Streng(Navn)) return false;
			if (Ut.Finn(Navn)) return Stopp("feltet \"" + Navn + "\" finnes to ganger");
			Mellomrom();
			if (Naa() != ':') return Stopp("mangler kolon etter \"" + Navn + "\"");
			++P;
			Json V;
			if (!Verdi(V, Dybde + 1)) return false;
			Ut.Navn.push_back(std::move(Navn));
			Ut.Liste.push_back(std::move(V));
			Mellomrom();
			if (Naa() == '}') { ++P; return true; }
			if (Naa() != ',') return Stopp("mangler komma eller }");
			++P;
		}
	}

	bool Liste(Json& Ut, int Dybde)
	{
		Ut.Type = EJson::Liste;
		++P;
		Mellomrom();
		if (Naa() == ']') { ++P; return true; }
		while (true)
		{
			Json V;
			if (!Verdi(V, Dybde + 1)) return false;
			Ut.Liste.push_back(std::move(V));
			Mellomrom();
			if (Naa() == ']') { ++P; return true; }
			if (Naa() != ',') return Stopp("mangler komma eller ]");
			++P;
		}
	}

	bool Tallet(Json& Ut)
	{
		Ut.Type = EJson::Tall;
		size_t S = P;
		auto Siffer = [this, &S] { const size_t F = S; while (S < K.size() && K[S] >= '0' && K[S] <= '9') ++S; return S - F; };
		if (Naa() == '-') ++S;
		const size_t Forste = S;
		const size_t Antall = Siffer();
		bool Ok = Antall > 0 && (Antall == 1 || K[Forste] != '0');
		if (Ok && S < K.size() && K[S] == '.') { ++S; Ok = Siffer() > 0; }
		if (Ok && S < K.size() && (K[S] == 'e' || K[S] == 'E'))
		{
			++S;
			if (S < K.size() && (K[S] == '+' || K[S] == '-')) ++S;
			Ok = Siffer() > 0;
		}
		if (!Ok) return Stopp(P < K.size() ? "ventet en verdi" : "filen slutter midt i");
		if (std::from_chars(K.data() + P, K.data() + S, Ut.Tall).ec != std::errc()) return Stopp("tallet er for stort");
		P = S;
		return true;
	}

	bool Heks(uint32_t& Ut)
	{
		if (P + 4 > K.size()) return Stopp("ugyldig \\u");
		const char* Slutt = K.data() + P + 4;
		const std::from_chars_result R = std::from_chars(K.data() + P, Slutt, Ut, 16);
		if (R.ec != std::errc() || R.ptr != Slutt) return Stopp("ugyldig \\u");
		P += 4;
		return true;
	}

	bool Tegnkode(std::string& Ut)
	{
		uint32_t C = 0;
		if (!Heks(C)) return false;
		if (C >= 0xD800 && C < 0xDC00)
		{
			uint32_t Lav = 0;
			if (K.compare(P, 2, "\\u") != 0) return Stopp("ugyldig \\u");
			P += 2;
			if (!Heks(Lav)) return false;
			if (Lav < 0xDC00 || Lav > 0xDFFF) return Stopp("ugyldig \\u");
			C = 0x10000 + ((C - 0xD800) << 10) + (Lav - 0xDC00);
		}
		else if (C >= 0xDC00 && C < 0xE000) return Stopp("ugyldig \\u");

		auto Byte = [&Ut](uint32_t B) { Ut += static_cast<char>(static_cast<unsigned char>(B)); };
		if (C < 0x80) Byte(C);
		else if (C < 0x800) { Byte(0xC0 | (C >> 6)); Byte(0x80 | (C & 63)); }
		else if (C < 0x10000) { Byte(0xE0 | (C >> 12)); Byte(0x80 | ((C >> 6) & 63)); Byte(0x80 | (C & 63)); }
		else { Byte(0xF0 | (C >> 18)); Byte(0x80 | ((C >> 12) & 63)); Byte(0x80 | ((C >> 6) & 63)); Byte(0x80 | (C & 63)); }
		return true;
	}

	bool Streng(std::string& Ut)
	{
		++P;
		while (P < K.size())
		{
			const char C = K[P++];
			if (C == '"') return true;
			if (static_cast<unsigned char>(C) < 0x20) return Stopp(U8(u8"linjeskift eller styretegn i en tekst. Mangler det et anførselstegn?"));
			if (C != '\\') { Ut += C; continue; }
			switch (const char E = Naa(); ++P, E)
			{
			case '"': case '\\': case '/': Ut += E; break;
			case 'n': Ut += '\n'; break;
			case 't': Ut += '\t'; break;
			case 'r': Ut += '\r'; break;
			case 'b': Ut += '\b'; break;
			case 'f': Ut += '\f'; break;
			case 'u': if (!Tegnkode(Ut)) return false; break;
			default: return Stopp("ukjent tegn etter \\");
			}
		}
		return Stopp("teksten blir aldri avsluttet");
	}
};
}

const Json* Json::Finn(const std::string& Feltnavn) const
{
	for (size_t I = 0; I < Navn.size(); ++I) if (Navn[I] == Feltnavn) return &Liste[I];
	return nullptr;
}

bool LesJson(const std::string& Kilde, Json& Ut, std::string& Feil)
{
	Ut = Json();
	Tolk T(Kilde);
	const bool Ok = T.Alt(Ut);
	Feil = T.Feil;
	return Ok;
}

}
