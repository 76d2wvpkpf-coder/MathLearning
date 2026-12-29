#pragma once
#include <cstdint>

namespace ml {

/// Todas lançam std::out_of_range se o argumento for inválido ou o resultado não couber em 64 bits.
std::uint64_t factorial(int n);
std::uint64_t arrangements(int n, int k);
std::uint64_t combinations(int n, int k);

}  // namespace ml
