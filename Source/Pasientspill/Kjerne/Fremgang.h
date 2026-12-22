#pragma once
// Det som lagres mellom hver gang spillet startes.
#include <map>
#include <string>
#include <vector>

namespace kjerne
{

struct Fremgang
{
	std::map<std::string, int> Beste; // beste prosent for hver pasient som er fullført
	int Tekststorrelse = 0; // 0 vanlig, 1 stor, 2 størst
	bool Hint = true;

	void Fullfort(const std::string& Pasient, int Prosent);
	std::string Lagre() const;
	/** Hopper over linjer den ikke forstår, så en skadet fil aldri stopper spillet. */
	static Fremgang Last(const std::string& Fil);

private:
	void LesLinje(const std::vector<std::string>& Ord);
};

}
