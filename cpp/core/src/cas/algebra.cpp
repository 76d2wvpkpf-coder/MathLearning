// Árvores de expressões: avaliar, simplificar, polinómios e zeros numéricos.
#include <algorithm>
#include <cmath>
#include <limits>

#include "engine.h"

namespace ml::cas {
namespace {

constexpr double nan_ = std::numeric_limits<double>::quiet_NaN();
constexpr double pi = 3.14159265358979323846;

Expr make(Node node) { return std::make_shared<const Node>(std::move(node)); }

double factorial(double n) {
    if (n != std::floor(n) || n < 0 || n > 170) return nan_;
    double r = 1;
    for (int k = 2; k <= n; ++k) r *= k;
    return r;
}

double combinations(double n, double k) {
    if (n != std::floor(n) || k != std::floor(k) || k < 0 || n < 0 || k > n || n > 1000) return nan_;
    double r = 1;
    for (int i = 1; i <= std::min(k, n - k); ++i) r = r * (n - i + 1) / i;
    return std::round(r);
}

bool isNumber(const Expr& n, double v) { return n->kind == Kind::Num && std::fabs(n->v - v) < 1e-12; }

/// «3·u» → (3, u); um número → (número, nada).
std::pair<double, Expr> coefficient(const Expr& n) {
    if (n->kind == Kind::Num) return {n->v, nullptr};
    if (n->kind == Kind::Neg) {
        auto [c, u] = coefficient(n->a);
        return {-c, u};
    }
    if (n->kind == Kind::Mul && (n->a->kind == Kind::Num || n->b->kind == Kind::Num)) {
        const bool left = n->a->kind == Kind::Num;
        auto [c, u] = coefficient(left ? n->b : n->a);
        return {(left ? n->a : n->b)->v * c, u};
    }
    return {1, n};
}

Expr times(double c, const Expr& u) {
    if (!u) return num(c);
    if (c == 0) return num(0);
    if (c == 1) return u;
    if (c == -1) return neg(u);
    return bin(Kind::Mul, num(c), u);
}

Poly trimmed(const Poly& p) {
    std::size_t i = 0;
    while (i + 1 < p.size() && std::fabs(p[i]) < 1e-10) ++i;
    Poly out(p.begin() + static_cast<std::ptrdiff_t>(i), p.end());
    for (double& v : out) v = clean(v);
    return out;
}

Poly addPoly(const Poly& a, const Poly& b, double sign) {
    const std::size_t n = std::max(a.size(), b.size());
    Poly r(n, 0);
    for (std::size_t i = 0; i < a.size(); ++i) r[i + n - a.size()] += a[i];
    for (std::size_t i = 0; i < b.size(); ++i) r[i + n - b.size()] += sign * b[i];
    return trimmed(r);
}

Poly mulPoly(const Poly& a, const Poly& b) {
    Poly r(a.size() + b.size() - 1, 0);
    for (std::size_t i = 0; i < a.size(); ++i)
        for (std::size_t j = 0; j < b.size(); ++j) r[i + j] += a[i] * b[j];
    return trimmed(r);
}

}  // namespace

Expr num(double v) { return make({Kind::Num, v}); }
Expr variable() { return make({Kind::X}); }
Expr constant(const std::string& name) { return make({Kind::Const, 0, name}); }
Expr bin(Kind kind, Expr a, Expr b) { return make({kind, 0, "", {}, std::move(a), std::move(b)}); }
Expr neg(Expr a) { return make({Kind::Neg, 0, "", {}, std::move(a)}); }
Expr fn(const std::string& name, Expr a, double base) { return make({Kind::Fn, base, name, {}, std::move(a)}); }
Expr value(std::complex<double> z) { return make({Kind::Complex, 0, "", z}); }

bool some(const Expr& n, const std::function<bool(const Node&)>& test) {
    return test(*n) || (n->a && some(n->a, test)) || (n->b && some(n->b, test));
}
bool hasX(const Expr& n) {
    return some(n, [](const Node& k) { return k.kind == Kind::X; });
}
int countX(const Expr& n) { return (n->kind == Kind::X) + (n->a ? countX(n->a) : 0) + (n->b ? countX(n->b) : 0); }

bool same(const Expr& a, const Expr& b) {
    if (!a || !b) return !a && !b;
    return a->kind == b->kind && a->v == b->v && a->name == b->name && a->z == b->z && same(a->a, b->a) && same(a->b, b->b);
}

double clean(double v) {
    if (!std::isfinite(v) || std::fabs(v) > 1e15) return v;
    const double r = std::round(v * 1e12) / 1e12;
    return r == 0 ? 0 : r;
}

std::optional<std::pair<double, double>> ratio(double v, int maxQ) {
    if (!std::isfinite(v) || std::fabs(v) > 1e9) return std::nullopt;
    for (int q = 1; q <= maxQ; ++q) {
        const double p = std::round(v * q);
        if (std::fabs(v - p / q) < 1e-11 * std::max(1.0, std::fabs(v))) return std::pair{p, static_cast<double>(q)};
    }
    return std::nullopt;
}

double eval(const Expr& n, double x) {
    switch (n->kind) {
        case Kind::Num: return n->v;
        case Kind::X: return x;
        case Kind::Const: return n->name == "e" ? std::exp(1.0) : n->name == "pi" ? pi : nan_;
        case Kind::Neg: return -eval(n->a, x);
        case Kind::Add: return eval(n->a, x) + eval(n->b, x);
        case Kind::Sub: return eval(n->a, x) - eval(n->b, x);
        case Kind::Mul: return eval(n->a, x) * eval(n->b, x);
        case Kind::Div: {
            const double b = eval(n->b, x);
            return std::fabs(b) < 1e-13 ? nan_ : eval(n->a, x) / b;
        }
        case Kind::Comb: return combinations(eval(n->a, x), eval(n->b, x));
        case Kind::Pow: {
            const double a = eval(n->a, x), b = eval(n->b, x);
            if (a < 0 && b != std::floor(b)) {  // raízes de índice ímpar de negativos
                const auto q = ratio(b, 99);
                if (!q || std::fmod(q->second, 2) == 0) return nan_;
                return (std::fmod(q->first, 2) != 0 ? -1 : 1) * std::pow(-a, b);
            }
            if (a == 0 && b <= 0) return nan_;
            return std::pow(a, b);
        }
        case Kind::Fn: break;
        case Kind::Complex: return n->z.imag() == 0 ? n->z.real() : nan_;
    }
    const double a = eval(n->a, x);
    const std::string& f = n->name;
    if (f == "sqrt") return std::sqrt(a);
    if (f == "cbrt") return std::cbrt(a);
    if (f == "abs") return std::fabs(a);
    if (f == "ln") return a > 0 ? std::log(a) : nan_;
    if (f == "log") return a > 0 ? std::log10(a) : nan_;
    if (f == "logb") return a > 0 ? std::log(a) / std::log(n->v) : nan_;
    if (f == "sin") return std::sin(a);
    if (f == "cos") return std::cos(a);
    if (f == "tan") return std::fabs(std::cos(a)) < 1e-12 ? nan_ : std::tan(a);
    if (f == "asin") return std::asin(a);
    if (f == "acos") return std::acos(a);
    if (f == "atan") return std::atan(a);
    if (f == "cot") return std::fabs(std::sin(a)) < 1e-12 ? nan_ : std::cos(a) / std::sin(a);
    if (f == "sec") return std::fabs(std::cos(a)) < 1e-12 ? nan_ : 1 / std::cos(a);
    if (f == "csc") return std::fabs(std::sin(a)) < 1e-12 ? nan_ : 1 / std::sin(a);
    if (f == "sinh") return std::sinh(a);
    if (f == "cosh") return std::cosh(a);
    if (f == "tanh") return std::tanh(a);
    if (f == "fact") return factorial(a);
    return nan_;
}

Expr simplify(const Expr& n) {
    if (!n->a) return n;
    const Expr a = simplify(n->a), b = n->b ? simplify(n->b) : nullptr;
    const Expr r = std::make_shared<const Node>(Node{n->kind, n->v, n->name, n->z, a, b});
    if (!some(r, [](const Node& k) { return k.kind == Kind::X || k.kind == Kind::Const; })) {
        const double v = eval(r, 0);
        if (std::isfinite(v) && std::fabs(v) < 1e12 && std::fabs(v * 1000 - std::round(v * 1000)) < 1e-8) return num(clean(v));
    }
    switch (r->kind) {
        case Kind::Neg:
            if (a->kind == Kind::Neg) return a->a;
            if (a->kind == Kind::Num) return num(-a->v);
            if (a->kind == Kind::Mul && a->a->kind == Kind::Num) return times(-a->a->v, a->b);
            return r;
        case Kind::Add:
        case Kind::Sub: {
            const double s = r->kind == Kind::Add ? 1 : -1;
            if (isNumber(b, 0)) return a;
            if (isNumber(a, 0)) return s == 1 ? b : simplify(neg(b));
            const auto [c1, u1] = coefficient(a);
            const auto [c2, u2] = coefficient(b);
            if (same(u1, u2)) return times(clean(c1 + s * c2), u1);
            if (c2 < 0) return bin(s == 1 ? Kind::Sub : Kind::Add, a, times(-c2, u2));
            return r;
        }
        case Kind::Mul: {
            if (isNumber(a, 0) || isNumber(b, 0)) return num(0);
            const auto [c1, u1] = coefficient(a);
            const auto [c2, u2] = coefficient(b);
            const double c = clean(c1 * c2);
            if (!u1) return times(c, u2);
            if (!u2) return times(c, u1);
            const auto power = [](const Expr& w) {
                return w->kind == Kind::Pow && w->b->kind == Kind::Num ? std::pair{w->a, w->b->v} : std::pair{w, 1.0};
            };
            const auto [p, m] = power(u1);
            const auto [q, k] = power(u2);
            const Expr u = !same(p, q) ? bin(Kind::Mul, u1, u2)
                           : m + k == 0 ? num(1)
                           : m + k == 1 ? p
                                        : bin(Kind::Pow, p, num(m + k));
            return u->kind == Kind::Num ? num(clean(c * u->v)) : times(c, u);
        }
        case Kind::Div: {
            if (isNumber(a, 0) && !isNumber(b, 0)) return num(0);
            if (isNumber(b, 1)) return a;
            if (isNumber(b, -1)) return simplify(neg(a));
            const auto [c1, u1] = coefficient(a);
            if (b->kind == Kind::Num && b->v != 0 && u1 && clean(c1 / b->v) == std::floor(clean(c1 / b->v))) return times(clean(c1 / b->v), u1);
            return r;
        }
        case Kind::Pow:
            if (isNumber(b, 1)) return a;
            if (isNumber(b, 0) || isNumber(a, 1)) return num(1);
            return r;
        default: return r;
    }
}

/// Arruma o resultado de uma derivada: u·(1/v) = u/v e u/u = 1.
Expr tidy(const Expr& n) {
    if (!n->a) return n;
    const Expr a = tidy(n->a), b = n->b ? tidy(n->b) : nullptr;
    if (n->kind == Kind::Mul && b->kind == Kind::Div && isNumber(b->a, 1)) return same(a, b->b) ? num(1) : bin(Kind::Div, a, b->b);
    return std::make_shared<const Node>(Node{n->kind, n->v, n->name, n->z, a, b});
}

std::optional<Poly> toPoly(const Expr& n) {
    if (!hasX(n)) {
        const double v = eval(n, 0);
        if (!std::isfinite(v)) return std::nullopt;
        return Poly{v};
    }
    if (n->kind == Kind::X) return Poly{1, 0};
    if (n->kind == Kind::Neg) {
        auto a = toPoly(n->a);
        if (a)
            for (double& v : *a) v = -v;
        return a;
    }
    if (n->kind == Kind::Add || n->kind == Kind::Sub || n->kind == Kind::Mul) {
        const auto a = toPoly(n->a), b = toPoly(n->b);
        if (!a || !b || a->size() + b->size() > 22) return std::nullopt;
        return n->kind == Kind::Mul ? mulPoly(*a, *b) : addPoly(*a, *b, n->kind == Kind::Add ? 1 : -1);
    }
    if (n->kind == Kind::Div && !hasX(n->b)) {
        auto a = toPoly(n->a);
        const double k = eval(n->b, 0);
        if (!a || !(std::fabs(k) > 0)) return std::nullopt;
        for (double& v : *a) v /= k;
        return trimmed(*a);
    }
    if (n->kind == Kind::Pow && !hasX(n->b)) {
        const auto a = toPoly(n->a);
        const double k = eval(n->b, 0);
        if (!a || k != std::floor(k) || k < 0 || k > 10 || (static_cast<double>(a->size()) - 1) * k > 12) return std::nullopt;
        Poly r{1};
        for (int i = 0; i < k; ++i) r = mulPoly(r, *a);
        return r;
    }
    return std::nullopt;
}

std::optional<Rational> toRat(const Expr& n) {
    if (auto p = toPoly(n)) return Rational{*p, {1}};
    if (n->kind == Kind::Neg) {
        auto a = toRat(n->a);
        if (a)
            for (double& v : a->p) v = -v;
        return a;
    }
    if (!n->a || !n->b) return std::nullopt;
    const auto a = toRat(n->a);
    if (!a) return std::nullopt;
    if (n->kind == Kind::Pow) {
        if (hasX(n->b)) return std::nullopt;
        const double k = eval(n->b, 0);
        if (k != std::floor(k) || std::fabs(k) > 6) return std::nullopt;
        Rational r{{1}, {1}};
        for (int i = 0; i < std::fabs(k); ++i) r = {mulPoly(r.p, a->p), mulPoly(r.q, a->q)};
        if (k < 0) std::swap(r.p, r.q);
        return r;
    }
    const auto b = toRat(n->b);
    if (!b || a->p.size() + a->q.size() + b->p.size() + b->q.size() > 24) return std::nullopt;
    if (n->kind == Kind::Mul) return Rational{mulPoly(a->p, b->p), mulPoly(a->q, b->q)};
    if (n->kind == Kind::Div) {
        if (std::all_of(b->p.begin(), b->p.end(), [](double v) { return v == 0; })) return std::nullopt;
        return Rational{mulPoly(a->p, b->q), mulPoly(a->q, b->p)};
    }
    if (n->kind != Kind::Add && n->kind != Kind::Sub) return std::nullopt;
    const double sign = n->kind == Kind::Add ? 1 : -1;
    if (a->q == b->q) return Rational{addPoly(a->p, b->p, sign), a->q};
    return Rational{addPoly(mulPoly(a->p, b->q), mulPoly(b->p, a->q), sign), mulPoly(a->q, b->q)};
}

double polyValue(const Poly& p, double x) {
    double s = 0;
    for (double c : p) s = s * x + c;
    return s;
}

std::vector<double> uniq(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    std::vector<double> out;
    for (double v : values)
        if (out.empty() || std::fabs(v - out.back()) > 1e-7) out.push_back(v);
    return out;
}

std::vector<double> scan(const std::function<double(double)>& f, double lo, double hi, int n) {
    std::vector<double> out;
    const double h = (hi - lo) / n;
    const auto push = [&](double z) {
        if (std::fabs(z - std::round(z * 1000) / 1000) < 1e-7) z = std::round(z * 1000) / 1000;
        if (std::none_of(out.begin(), out.end(), [&](double o) { return std::fabs(o - z) < 1e-5; })) out.push_back(clean(z));
    };
    double x0 = lo, a = f(lo), previous = nan_;
    for (int i = 1; i <= n && out.size() < 60; ++i) {
        const double x1 = lo + i * h, b = f(x1);
        if (a == 0) {
            if (b != 0 && previous != 0) push(x0);
        } else if (a * b < 0) {
            double l = x0, r = x1, fl = a;
            for (int k = 0; k < 60; ++k) {
                const double m = (l + r) / 2, fm = f(m);
                if (!std::isfinite(fm)) break;
                if (fl * fm <= 0) r = m;
                else l = m, fl = fm;
            }
            const double z = (l + r) / 2, fz = std::fabs(f(z));
            if (fz < 1e-6 * std::max({1.0, std::fabs(a), std::fabs(b)}) && fz <= std::min(std::fabs(a), std::fabs(b))) push(z);
        } else if (std::isfinite(previous) && std::fabs(a) < std::fabs(previous) && std::fabs(a) < std::fabs(b) && a * previous > 0 && a * b > 0) {
            // toca no eixo sem atravessar
            double l = x0 - h, r = x1;
            for (int k = 0; k < 70; ++k) {
                const double m1 = l + (r - l) / 3, m2 = r - (r - l) / 3;
                if (std::fabs(f(m1)) < std::fabs(f(m2))) r = m2;
                else l = m1;
            }
            if (std::fabs(f((l + r) / 2)) < 1e-9) push((l + r) / 2);
        }
        previous = a;
        x0 = x1;
        a = b;
    }
    std::sort(out.begin(), out.end());
    return out;
}

}  // namespace ml::cas
