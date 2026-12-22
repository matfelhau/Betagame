#pragma once
#include "../Source/Betagame/Kjerne/Lerret.h"
#include <cstdio>
#include <iterator>
#include <fstream>
inline std::vector<uint8_t> LesFil(const char* Sti) { std::ifstream F(Sti, std::ios::binary); return {std::istreambuf_iterator<char>(F), {}}; }
inline void SkrivPpm(const kjerne::Lerret& L, const std::string& Sti)
{
	std::ofstream F(Sti, std::ios::binary);
	F << "P6\n1024 768\n255\n";
	for (uint32_t C : L.Punkter()) { const char B[3] = {static_cast<char>(C >> 16), static_cast<char>(C >> 8), static_cast<char>(C)}; F.write(B, 3); }
}
