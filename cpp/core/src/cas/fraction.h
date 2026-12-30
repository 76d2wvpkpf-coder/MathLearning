// Frações exatas; quando os números deixam de caber em 64 bits, desiste com uma exceção.
#pragma once
#include <cstdlib>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace ml::cas {

struct TooBig : std::overflow_error {
    TooBig() : std::overflow_error("overflow") {}
};

struct Fraction {
    long long n = 0, d = 1;

    static long long times(long long a, long long b) {
        if (a != 0 && std::llabs(b) > std::numeric_limits<long long>::max() / std::llabs(a)) throw TooBig();
        return a * b;
    }
    static long long plus(long long a, long long b) {
        constexpr long long top = std::numeric_limits<long long>::max();
        if ((b > 0 && a > top - b) || (b < 0 && a < -top - b)) throw TooBig();
        return a + b;
    }

    Fraction() = default;
    Fraction(long long top, long long bottom = 1) : n(top), d(bottom) {
        if (d < 0) n = -n, d = -d;
        const long long k = std::gcd(n, d);
        if (k > 1) n /= k, d /= k;
    }

    Fraction operator-() const { return {-n, d}; }
    Fraction operator+(const Fraction& o) const {
        const long long k = std::gcd(d, o.d);
        return {plus(times(n, o.d / k), times(o.n, d / k)), times(d, o.d / k)};
    }
    Fraction operator-(const Fraction& o) const { return *this + -o; }
    Fraction operator*(const Fraction& o) const {
        const Fraction x(n, o.d), y(o.n, d);  // simplifica antes, para os números não crescerem
        return {times(x.n, y.n), times(x.d, y.d)};
    }
    Fraction operator/(const Fraction& o) const { return *this * Fraction(o.d, o.n); }
    bool operator==(const Fraction& o) const { return n == o.n && d == o.d; }
    bool zero() const { return n == 0; }
    Fraction abs() const { return {std::llabs(n), d}; }
    double value() const { return static_cast<double>(n) / static_cast<double>(d); }
};

}  // namespace ml::cas
