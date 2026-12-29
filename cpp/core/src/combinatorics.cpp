#include "ml/combinatorics.h"

#include <limits>
#include <numeric>
#include <stdexcept>

namespace ml {
namespace {

std::uint64_t times(std::uint64_t a, std::uint64_t b) {
    if (b != 0 && a > std::numeric_limits<std::uint64_t>::max() / b) throw std::out_of_range("resultado demasiado grande");
    return a * b;
}

void check(int n, int k) {
    if (n < 0 || k < 0 || k > n) throw std::out_of_range("é preciso 0 <= k <= n");
}

}  // namespace

std::uint64_t arrangements(int n, int k) {
    check(n, k);
    std::uint64_t result = 1;
    for (int i = n - k + 1; i <= n; ++i) result = times(result, static_cast<std::uint64_t>(i));
    return result;
}

std::uint64_t factorial(int n) { return arrangements(n, n); }

std::uint64_t combinations(int n, int k) {
    check(n, k);
    if (k > n - k) k = n - k;
    std::uint64_t result = 1;
    for (int i = 1; i <= k; ++i) {
        // result * (n-k+i) / i é sempre inteiro; simplifica-se antes para adiar o transbordo
        std::uint64_t factor = static_cast<std::uint64_t>(n - k + i), divisor = static_cast<std::uint64_t>(i);
        const std::uint64_t common = std::gcd(result, divisor);
        result /= common;
        divisor /= common;
        factor /= divisor;
        result = times(result, factor);
    }
    return result;
}

}  // namespace ml
