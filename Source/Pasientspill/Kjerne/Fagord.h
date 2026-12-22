#pragma once
#include <string>
#include <vector>

#include "Pasientfil.h"

namespace kjerne
{

/** En bit av en tekst. Ord er nummeret i ordlisten, eller -1 for vanlig tekst. */
struct Bit { std::string Tekst; int Ord = -1; };

/** Deler teksten der fagordene står. Bare hele ord treffer, og hvert fagord merkes bare første gang. */
std::vector<Bit> MerkFagord(const std::string& Tekst, const std::vector<Ord>& Ordliste);

}
