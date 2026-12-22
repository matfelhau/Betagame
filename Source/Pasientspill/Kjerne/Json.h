#pragma once
// Liten JSON-leser. Hver verdi husker linjen den sto på, så feilmeldinger kan peke rett i filen.
#include <string>
#include <vector>

namespace kjerne
{

/** Norske bokstaver i koden skrives U8(u8"..."), så de blir UTF-8 uansett innstillinger i kompilatoren. */
inline std::string U8(const char* S) { return S; }
#ifdef __cpp_char8_t
inline std::string U8(const char8_t* S) { return reinterpret_cast<const char*>(S); }
#endif

enum class EJson { Null, Bool, Tall, Tekst, Liste, Objekt };

struct Json
{
	EJson Type = EJson::Null;
	bool Sann = false;
	double Tall = 0;
	std::string Tekst;
	std::vector<Json> Liste;       // elementene i en liste, eller verdiene i et objekt
	std::vector<std::string> Navn; // feltnavnene i et objekt, i samme rekkefølge som Liste
	int Linje = 0;

	/** Gir nullptr hvis feltet ikke finnes. */
	const Json* Finn(const std::string& Feltnavn) const;
};

/** Gir false og en melding med linjenummer hvis teksten ikke er gyldig JSON. */
bool LesJson(const std::string& Kilde, Json& Ut, std::string& Feil);

}
