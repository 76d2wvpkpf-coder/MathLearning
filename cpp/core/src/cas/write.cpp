// Escrever em LaTeX: números «bonitos», expressões, polinómios e intervalos.
#include <algorithm>
#include <cmath>
#include <numeric>

#include "engine.h"

namespace ml::cas {
namespace {

constexpr double pi = 3.14159265358979323846;

/// √n = c·√m
std::pair<long long, long long> surd(long long n) {
    long long c = 1;
    for (long long d = 2; d * d <= n; ++d)
        while (n % (d * d) == 0) n /= d * d, c *= d;
    return {c, n};
}

int precedence(const Expr& n) {
    switch (n->kind) {
        case Kind::Complex: {
            const double re = n->z.real(), im = n->z.imag();
            return re != 0 && im != 0 ? 1 : im != 0 ? (im == 1 ? 9 : 2) : re < 0 ? 2 : 9;
        }
        case Kind::Num: return n->v < 0 ? 2 : 9;
        case Kind::Add:
        case Kind::Sub: return 1;
        case Kind::Neg:
        case Kind::Mul: return 2;
        case Kind::Pow: return 3;
        case Kind::Div: return 4;
        default: return 9;
    }
}

std::string wrap(const std::string& s) { return "\\left(" + s + "\\right)"; }

}  // namespace

std::string Engine::nice(double v) const {
    if (std::isnan(v) || std::isinf(v)) return T(v);
    if (std::fabs(v) < 1e-10) return "0";
    if (const auto r = ratio(v, 200))
        return r->second == 1 ? T(r->first) : lang.frac(static_cast<int>(r->first), static_cast<int>(r->second));
    if (const auto p = ratio(v / pi, 24); p && std::fabs(p->first) <= 400) {  // múltiplo de π
        const double a = p->first, q = p->second;
        const std::string top = (std::fabs(a) == 1 ? "" : T(std::fabs(a))) + "\\pi";
        return std::string(a < 0 ? "-" : "") + (q == 1 ? top : "\\frac{" + top + "}{" + T(q) + "}");
    }
    if (const auto s = ratio(v * v, 50); s && s->first <= 10000) {  // raiz
        const auto [c, m] = surd(static_cast<long long>(s->first * s->second));
        const long long whole = static_cast<long long>(s->second), g = std::max(std::gcd(c, whole), 1LL), q = whole / g;
        const std::string top = (c / g == 1 ? "" : std::to_string(c / g)) + "\\sqrt{" + std::to_string(m) + "}";
        return std::string(v < 0 ? "-" : "") + (q == 1 ? top : "\\frac{" + top + "}{" + std::to_string(q) + "}");
    }
    return T(v, 4);
}

bool Engine::isExact(double v) const {
    if (std::fabs(v) < 1e-10 || ratio(v, 200) || ratio(v / pi, 24)) return true;
    const auto s = ratio(v * v, 50);
    return s && s->first <= 10000;
}

std::string Engine::equals(double v, const std::string& name) const { return name + (isExact(v) ? "=" : "\\approx ") + nice(v); }

std::string Engine::tex(const Expr& n) const {
    const auto par = [&](const Expr& k, int lowest) { return precedence(k) < lowest ? wrap(tex(k)) : tex(k); };
    switch (n->kind) {
        case Kind::Num: {
            const bool whole = n->v == std::floor(n->v);
            if (!whole) {
                if (const auto r = ratio(n->v, 100); r && std::fabs(n->v * 10000 - std::round(n->v * 10000)) > 1e-7)
                    return lang.frac(static_cast<int>(r->first), static_cast<int>(r->second));
                if (ratio(n->v / pi, 12)) return nice(n->v);
            }
            return T(n->v, 6);
        }
        case Kind::X: return varName;
        case Kind::Const: return n->name == "pi" ? "\\pi" : n->name;
        case Kind::Complex: {
            const double re = n->z.real(), im = n->z.imag();
            if (im == 0) return nice(re);
            const bool one = std::fabs(std::fabs(im) - 1) < 1e-9;
            const std::string i = (one ? "" : nice(std::fabs(im)) + "\\,") + "i";
            return re == 0 ? (im < 0 ? "-" : "") + i : nice(re) + (im < 0 ? " - " : " + ") + i;
        }
        case Kind::Neg: return "-" + par(n->a, 2);
        case Kind::Add:
            if (n->b->kind == Kind::Neg || (n->b->kind == Kind::Num && n->b->v < 0))
                return tex(n->a) + " - " + par(n->b->kind == Kind::Neg ? n->b->a : num(-n->b->v), 2);
            return tex(n->a) + " + " + tex(n->b);
        case Kind::Sub: return tex(n->a) + " - " + (n->b->kind == Kind::Neg ? wrap(tex(n->b)) : par(n->b, 2));
        case Kind::Mul: {
            const std::string a = par(n->a, 2), b = par(n->b, n->b->kind == Kind::Neg ? 3 : 2);
            const bool dot = (!b.empty() && (std::isdigit(static_cast<unsigned char>(b[0])) || b[0] == '-')) ||
                             (n->b->kind == Kind::Div && n->a->kind == Kind::Num);
            if (dot) return a + "\\cdot " + b;
            return a + (n->a->kind == Kind::Num || b.rfind("\\left", 0) == 0 ? "" : "\\,") + b;
        }
        case Kind::Div: return "\\dfrac{" + tex(n->a) + "}{" + tex(n->b) + "}";
        case Kind::Comb: return "\\dbinom{" + tex(n->a) + "}{" + tex(n->b) + "}";
        case Kind::Pow: {
            const bool group = (n->a->kind == Kind::Fn && n->a->name != "abs" && n->a->name != "sqrt") || precedence(n->a) < 9;
            return (group ? wrap(tex(n->a)) : tex(n->a)) + "^{" + tex(n->b) + "}";
        }
        case Kind::Fn: break;
    }
    const std::string a = tex(n->a), &f = n->name;
    if (f == "sqrt") return "\\sqrt{" + a + "}";
    if (f == "cbrt") return "\\sqrt[3]{" + a + "}";
    if (f == "abs") return "\\left|" + a + "\\right|";
    if (f == "fact") return (precedence(n->a) < 9 ? wrap(a) : a) + "!";
    if (f == "logb") return "\\log_{" + T(n->v) + "}" + wrap(a);
    const std::string name = f == "asin" ? "arcsin" : f == "acos" ? "arccos" : f == "atan" ? "arctan" : f;
    return "\\" + name + wrap(a);
}

std::string Engine::polyTex(const Poly& p) const {
    const int n = static_cast<int>(p.size()) - 1;
    std::string out;
    for (int i = 0; i <= n; ++i) {
        const double c = p[i];
        if (std::fabs(c) < 1e-10) continue;
        const int g = n - i;
        const double a = std::fabs(c);
        out += !out.empty() ? (c < 0 ? " - " : " + ") : (c < 0 ? "-" : "");
        if (!(std::fabs(a - 1) < 1e-10 && g > 0)) out += nice(a);
        if (g == 1) out += varName;
        else if (g > 1) out += varName + "^{" + std::to_string(g) + "}";
    }
    return out.empty() ? "0" : out;
}

std::string Engine::intervalTex(const std::vector<Interval>& list) const {
    if (list.empty()) return "\\varnothing";
    if (list.size() == 1 && std::isinf(list[0].a) && std::isinf(list[0].b)) return "\\mathbb{R}";
    const auto n = [&](double v) { return std::isinf(v) ? std::string(v < 0 ? "-\\infty" : "+\\infty") : nice(v); };
    // a reta sem alguns pontos
    bool holes = std::isinf(list.front().a) && std::isinf(list.back().b);
    for (std::size_t i = 1; holes && i < list.size(); ++i) holes = list[i].a == list[i - 1].b && !list[i].closedA;
    std::string out;
    if (holes) {
        for (std::size_t i = 1; i < list.size(); ++i) out += (i > 1 ? ";\\," : "") + n(list[i].a);
        return "\\mathbb{R}\\setminus\\left\\{" + out + "\\right\\}";
    }
    for (const Interval& s : list) {
        if (!out.empty()) out += "\\cup ";
        if (s.a == s.b) out += "\\{" + n(s.a) + "\\}";
        else out += (s.closedA ? "[" : "\\,]") + n(s.a) + ";\\," + n(s.b) + (s.closedB ? "]" : "[\\,");
    }
    return out;
}

std::string Engine::preview(const Input& in) {
    using Type = Input::Type;
    const auto limit = [&](double v) { return std::isinf(v) ? std::string(v < 0 ? "-\\infty" : "\\infty") : nice(v); };
    switch (in.type) {
        case Type::Expression: return tex(in.lhs);
        case Type::Function: return "f(x)=" + tex(in.lhs);
        case Type::Equation: return tex(in.lhs) + "=" + tex(in.rhs);
        case Type::Inequation:
            return tex(in.lhs) + (in.relation == "<" ? "<" : in.relation == ">" ? ">" : in.relation == "≤" ? "\\le " : "\\ge ") + tex(in.rhs);
        case Type::Derivative: return "\\dfrac{d}{dx}\\left(" + tex(in.lhs) + "\\right)";
        case Type::Integral: return "\\int " + tex(in.lhs) + "\\,dx";
        case Type::DefiniteIntegral: return "\\int_{" + limit(in.a) + "}^{" + limit(in.b) + "}" + tex(in.lhs) + "\\,dx";
        case Type::Limit:
            return "\\lim_{x\\to " + limit(in.a) + (in.side ? (in.side > 0 ? "^{+}" : "^{-}") : "") + "}" + tex(in.lhs);
        case Type::Sum: break;
    }
    varName = in.var;
    const std::string term = tex(in.lhs);
    varName = "x";
    return "\\sum_{" + in.var + "=" + limit(in.a) + "}^{" + limit(in.b) + "}" + term;
}

}  // namespace ml::cas
