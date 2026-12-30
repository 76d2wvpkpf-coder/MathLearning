// Primitivas, limites e somatórios.
#include <algorithm>
#include <cmath>
#include <limits>

#include "engine.h"

namespace ml::cas {
namespace {

constexpr double inf = std::numeric_limits<double>::infinity();
constexpr double nan_ = std::numeric_limits<double>::quiet_NaN();

Expr add(Expr a, Expr b) { return bin(Kind::Add, a, b); }
Expr sub(Expr a, Expr b) { return bin(Kind::Sub, a, b); }
Expr mul(Expr a, Expr b) { return bin(Kind::Mul, a, b); }
Expr div(Expr a, Expr b) { return bin(Kind::Div, a, b); }
Expr pow(Expr a, Expr b) { return bin(Kind::Pow, a, b); }
Expr scale(double k, const Expr& n) { return k == 1 ? n : simplify(mul(num(k), n)); }
Expr over(const Expr& n, double k) { return k == 1 ? n : k == -1 ? neg(n) : div(n, num(k)); }
Expr lnAbs(const Expr& u) { return fn("ln", fn("abs", u)); }
bool isE(const Expr& n) { return n->kind == Kind::Const && n->name == "e"; }

/// u = a·x + b
std::optional<std::pair<double, double>> linear(const Expr& u) {
    const auto p = toPoly(u);
    if (!p || p->size() != 2) return std::nullopt;
    return std::pair{(*p)[0], (*p)[1]};
}

Expr primitive(const Engine& engine, const Expr& n, std::vector<std::string>& rules) {
    const auto use = [&](const char* r) {
        if (std::find(rules.begin(), rules.end(), r) == rules.end()) rules.emplace_back(r);
    };
    const auto prim = [&](const Expr& k) { return primitive(engine, k, rules); };
    const Expr X = variable();
    const char* const power = "\\int x^{n}dx = \\tfrac{x^{n+1}}{n+1}";
    const char* const inverse = "\\int \\tfrac{1}{x}dx = \\ln|x|";
    if (!hasX(n)) {
        use("\\int k\\,dx = kx");
        return mul(n, X);
    }
    if (n->kind == Kind::X) {
        use(power);
        return div(pow(X, num(2)), num(2));
    }
    if (n->kind == Kind::Neg) {
        const Expr a = prim(n->a);
        return a ? neg(a) : nullptr;
    }
    if (n->kind == Kind::Add || n->kind == Kind::Sub) {
        const Expr a = prim(n->a), b = a ? prim(n->b) : nullptr;
        use("\\int (u \\pm v) = \\int u \\pm \\int v");
        return b ? bin(n->kind, a, b) : nullptr;
    }
    if (n->kind == Kind::Mul && (!hasX(n->a) || !hasX(n->b))) {
        const bool first = !hasX(n->a);
        const Expr k = first ? n->a : n->b, F = prim(first ? n->b : n->a);
        use("\\int k\\,u = k\\int u");
        return F ? mul(k, F) : nullptr;
    }
    if (n->kind == Kind::Div && !hasX(n->b)) {
        const Expr F = prim(n->a);
        return F ? div(F, n->b) : nullptr;
    }
    if (n->kind == Kind::Div && !hasX(n->a)) {
        const Expr den = n->b;
        if (const auto l = linear(den)) {
            use(inverse);
            return mul(n->a, over(lnAbs(den), l->first));
        }
        if (den->kind == Kind::Pow && !hasX(den->b)) return prim(mul(n->a, pow(den->a, num(-eval(den->b, 0)))));
        if (den->kind == Kind::Fn && den->name == "sqrt" && linear(den->a)) return prim(mul(n->a, pow(den->a, num(-.5))));
        if (const auto p = toPoly(den); p && p->size() == 3 && (*p)[1] == 0 && (*p)[0] > 0 && (*p)[2] > 0) {
            use("\\int \\tfrac{dx}{a x^2 + b} = \\tfrac{1}{\\sqrt{ab}}\\arctan\\left(x\\sqrt{a/b}\\right)");
            const double r = std::sqrt((*p)[0] / (*p)[2]);
            return mul(n->a, div(fn("atan", scale(r, X)), num(std::sqrt((*p)[0] * (*p)[2]))));
        }
    }
    if (n->kind == Kind::Pow) {
        if (!hasX(n->b)) {
            const auto l = linear(n->a);
            const double k = eval(n->b, 0);
            if (l && k == -1) {
                use(inverse);
                return over(lnAbs(n->a), l->first);
            }
            if (l) {
                use(power);
                return over(div(pow(n->a, num(k + 1)), num(k + 1)), l->first);
            }
            if (n->a->kind == Kind::Fn) {
                if (const auto inner = linear(n->a->a)) {
                    const double a = inner->first;
                    const Expr twice = fn("sin", scale(2, n->a->a));
                    if (k == 2 && n->a->name == "sin") {
                        use("\\sin^2 u = \\tfrac{1-\\cos 2u}{2}");
                        return sub(div(X, num(2)), div(twice, num(4 * a)));
                    }
                    if (k == 2 && n->a->name == "cos") {
                        use("\\cos^2 u = \\tfrac{1+\\cos 2u}{2}");
                        return add(div(X, num(2)), div(twice, num(4 * a)));
                    }
                    if (k == -2 && n->a->name == "cos") {
                        use("\\int \\tfrac{dx}{\\cos^2 x} = \\tan x");
                        return over(fn("tan", n->a->a), a);
                    }
                }
            }
        } else if (!hasX(n->a)) {
            const auto l = linear(n->b);
            const double base = eval(n->a, 0);
            if (l && base > 0 && base != 1) {
                use(isE(n->a) ? "\\int e^{x}dx = e^{x}" : "\\int a^{x}dx = \\tfrac{a^{x}}{\\ln a}");
                return isE(n->a) ? over(n, l->first) : div(n, scale(l->first, fn("ln", n->a)));
            }
        }
    }
    if (n->kind == Kind::Div && n->a->kind == Kind::Num && n->b->kind == Kind::Pow && n->b->a->kind == Kind::Fn &&
        n->b->a->name == "cos" && eval(n->b->b, 0) == 2) {
        if (const auto l = linear(n->b->a->a)) {
            use("\\int \\tfrac{dx}{\\cos^2 x} = \\tan x");
            return mul(n->a, over(fn("tan", n->b->a->a), l->first));
        }
    }
    if (n->kind == Kind::Fn) {
        const auto l = linear(n->a);
        const Expr u = n->a;
        if (!l) return nullptr;
        const std::string& f = n->name;
        const char* rule = nullptr;
        Expr F;
        if (f == "sin") rule = "\\int \\sin x = -\\cos x", F = neg(fn("cos", u));
        else if (f == "cos") rule = "\\int \\cos x = \\sin x", F = fn("sin", u);
        else if (f == "tan") rule = "\\int \\tan x = -\\ln|\\cos x|", F = neg(lnAbs(fn("cos", u)));
        else if (f == "cot") rule = "\\int \\cot x = \\ln|\\sin x|", F = lnAbs(fn("sin", u));
        else if (f == "sinh") rule = "\\int \\sinh x = \\cosh x", F = fn("cosh", u);
        else if (f == "cosh") rule = "\\int \\cosh x = \\sinh x", F = fn("sinh", u);
        else if (f == "tanh") rule = "\\int \\tanh x = \\ln\\cosh x", F = fn("ln", fn("cosh", u));
        else if (f == "sqrt") rule = "\\int \\sqrt{x}\\,dx = \\tfrac{2}{3}x^{3/2}", F = div(mul(num(2), pow(u, div(num(3), num(2)))), num(3));
        else if (f == "cbrt") rule = "\\int \\sqrt[3]{x}\\,dx = \\tfrac{3}{4}x^{4/3}", F = div(mul(num(3), pow(u, div(num(4), num(3)))), num(4));
        else if (f == "ln") rule = "\\int \\ln x = x\\ln x - x", F = sub(mul(u, fn("ln", u)), u);
        else return nullptr;
        use(rule);
        return over(F, l->first);
    }
    // por partes: polinómio × (eˣ, sin x, cos x)
    if (n->kind == Kind::Mul) {
        for (const auto& [p, g] : {std::pair{n->a, n->b}, std::pair{n->b, n->a}}) {
            const auto poly = toPoly(p);
            if (!poly || poly->size() > 4) continue;
            const bool exp = g->kind == Kind::Pow && isE(g->a) && linear(g->b);
            const bool trig = g->kind == Kind::Fn && (g->name == "sin" || g->name == "cos") && linear(g->a);
            if (!exp && !trig) continue;
            const Expr G = prim(g), dp = simplify(engine.derive(p));
            const Expr rest = G ? prim(simplify(mul(dp, G))) : nullptr;
            if (!rest) continue;
            use("\\int u\\,v' = uv - \\int u'v \\quad\\text{(por partes)}");
            return sub(mul(p, G), rest);
        }
    }
    // produto ou potência de polinómios: desenvolve primeiro
    if (const auto whole = toPoly(n)) {
        use(power);
        Expr total = num(0);
        for (std::size_t i = 0; i < whole->size(); ++i) {
            const double c = (*whole)[i], g = static_cast<double>(whole->size() - i);
            if (c != 0) total = add(total, div(mul(num(c), g == 1 ? X : pow(X, num(g))), num(g)));
        }
        return total;
    }
    return nullptr;
}

/// Aproxima-se por um lado: o valor, ±∞, «indefinido» (nan) ou nada se não estabiliza.
struct Approach {
    bool stable = false;
    bool undefined = false;
    double v = 0;
};

Approach approach(const std::function<double(double)>& f, double a, int side) {
    std::vector<double> v;
    if (std::isfinite(a))
        for (double h : {1e-2, 1e-3, 1e-4, 1e-5, 1e-6}) v.push_back(f(a + side * h * std::max(1.0, std::fabs(a))));
    else
        for (double x : {1e2, 1e3, 1e4, 1e5, 1e6}) v.push_back(f((a > 0 ? 1 : -1) * x));
    const double p = v[2], q = v[3], r = v[4];
    const auto found = [](double value) { return Approach{true, false, value}; };
    if (std::isnan(p) || std::isnan(q) || std::isnan(r))
        return {false, std::isnan(v[0]) && std::isnan(v[1]) && std::isnan(v[2])};
    if (std::isinf(r)) return found(r);
    if (std::fabs(r) > 8 && std::fabs(r) > std::fabs(q) * 1.15 && std::fabs(q) > std::fabs(p) * 1.15 && (r > 0) == (q > 0)) return found(r > 0 ? inf : -inf);
    const double d1 = std::fabs(q - p), d2 = std::fabs(r - q);
    if (d2 < 1e-4 * std::max(1.0, std::fabs(r)) || (d2 < d1 * .5 && d2 < 1e-2)) {
        if (d2 < 1e-9) return found(r);
        return found(r + (r - q) * (d2 / std::max(d1 - d2, 1e-300) < 1 ? d2 / (d1 - d2) : 0));
    }
    // cresce devagar mas sempre (ex.: ln x)
    bool grows = std::fabs(r) > 8;
    for (std::size_t i = 1; grows && i < v.size(); ++i) grows = std::fabs(v[i]) > std::fabs(v[i - 1]) && std::fabs(v[i] - v[i - 1]) > .5;
    if (grows) return found(r > 0 ? inf : -inf);
    return {};
}

bool close(double u, double v) { return u == v || (std::isfinite(u) && std::isfinite(v) && std::fabs(u - v) < 2e-3 * std::max(1.0, std::fabs(u))); }
double tidyValue(double v) { return std::isfinite(v) && std::fabs(v - std::round(v * 1e4) / 1e4) < 2e-5 ? std::round(v * 1e4) / 1e4 : v; }

}  // namespace

std::optional<Engine::Primitive> Engine::antiderivative(const Expr& f) const {
    Primitive out;
    const Expr raw = primitive(*this, simplify(f), out.rules);
    if (!raw) return std::nullopt;
    out.F = simplify(raw);
    // só se aceita a primitiva se a sua derivada der a função
    int checked = 0;
    for (double x : {.23, .71, 1.37, 2.9, -1.6, -.4, 4.4}) {
        const double v = eval(f, x), h = 1e-5, d = (eval(out.F, x + h) - eval(out.F, x - h)) / (2 * h);
        if (!std::isfinite(v) || !std::isfinite(d)) continue;
        if (std::fabs(v - d) > 1e-4 * std::max(1.0, std::fabs(v))) return std::nullopt;
        ++checked;
    }
    if (!checked) return std::nullopt;
    return out;
}

Engine::Value Engine::limit(const Expr& f, double a, int side) const {
    const auto F = [&](double x) { return eval(f, x); };
    const auto show = [&](double v) { return std::isinf(v) ? std::string(v > 0 ? "+\\infty" : "-\\infty") : nice(v); };
    const Expr S = simplify(f);
    const bool finite = std::isfinite(a);
    Value out;
    std::vector<std::string>& steps = out.steps;
    const std::string target = finite ? nice(a) + (side ? std::string("^{") + (side > 0 ? "+" : "-") + "}" : "") : show(a);
    const std::string head = "\\displaystyle\\lim_{x\\to " + target + "}";
    steps.push_back(tr("Queremos $⟨0⟩⟨1⟩$.", {head, tex(f)}));
    const Approach right = approach(F, a, 1), left = finite ? approach(F, a, -1) : right;
    // o valor de que os números se aproximam (se os dois lados concordarem)
    std::optional<double> approached;
    bool undefined = false;
    const Approach* chosen = side > 0 ? &right : side < 0 ? &left : !finite ? &right : right.undefined ? &left : left.undefined ? &right : nullptr;
    if (chosen) {
        undefined = chosen->undefined;
        if (chosen->stable) approached = chosen->v;
    } else if (left.stable && right.stable && close(left.v, right.v)) approached = right.v;
    const double value = finite ? F(a) : nan_;
    std::optional<double> exact;
    if (std::isfinite(value) && approached && close(value, *approached)) {
        exact = value;
        steps.push_back(tr("Basta <strong>substituir</strong>: $f(⟨0⟩)=⟨1⟩$, e a função é contínua aí.", {nice(a), nice(value)}));
    } else if (S->kind == Kind::Div) {
        Expr top = S->a, bottom = S->b;
        const auto at = [&](const Expr& n) {
            if (finite) return eval(n, a);
            const Approach r = approach([&](double x) { return eval(n, x); }, a, 1);
            return r.stable ? r.v : nan_;
        };
        const auto p = toPoly(top), q = toPoly(bottom);
        if (!finite && p && q) {
            const std::size_t dp = p->size() - 1, dq = q->size() - 1;
            Poly lp(dp + 1, 0), lq(dq + 1, 0);
            lp[0] = (*p)[0];
            lq[0] = (*q)[0];
            steps.push_back(tr("É um quociente de polinómios no infinito: mandam os termos de maior grau, $\\dfrac{⟨0⟩}{⟨1⟩}$.", {polyTex(lp), polyTex(lq)}));
            const double ratioLead = (*p)[0] / (*q)[0];
            exact = dp < dq ? 0 : dp == dq ? ratioLead : (ratioLead > 0 ? 1 : -1) * (a < 0 && (dp - dq) % 2 ? -1 : 1) * inf;
        } else
            for (int k = 0; k < 4; ++k) {
                const double u = at(top), v = at(bottom);
                const bool zero = std::fabs(u) < 1e-9 && std::fabs(v) < 1e-9, infinite = std::isinf(u) && std::isinf(v);
                if (!zero && !infinite) {
                    if (k && std::isfinite(u) && std::isfinite(v) && std::fabs(v) > 1e-9) {
                        exact = u / v;
                        steps.push_back(tr("Agora já se pode substituir: $\\dfrac{⟨0⟩}{⟨1⟩}=⟨2⟩$.", {show(u), show(v), nice(*exact)}));
                    } else if (!k && std::fabs(v) < 1e-9 && std::fabs(u) > 1e-9)
                        steps.push_back(tr("O numerador tende para $⟨0⟩$ e o denominador para $0$: a função cresce sem limite, e o sinal decide se é $+\\infty$ ou $-\\infty$.", {nice(u)}));
                    break;
                }
                const Expr du = simplify(tidy(derive(top))), dv = simplify(tidy(derive(bottom)));
                const std::string kind = zero ? "0" : "\\infty";
                steps.push_back(tr("Dá uma indeterminação $\\tfrac{⟨0⟩}{⟨1⟩}$. Pela <strong>regra de L'Hôpital</strong>, derivamos em cima e em baixo: $⟨2⟩\\dfrac{⟨3⟩}{⟨4⟩}$.",
                                   {kind, kind, head, tex(du), tex(dv)}));
                top = du;
                bottom = dv;
            }
    }
    double result = 0;
    if (undefined) {
        steps.push_back(tr("A função não está definida perto desse ponto."));
        out.answer = tr("não existe");
        return out;
    }
    if (exact && approached && close(*exact, *approached)) result = *exact;
    else if (approached) {
        result = tidyValue(*approached);
        std::string list;
        std::vector<double> xs;
        if (finite)
            for (double h : {.1, .001, .00001}) xs.push_back(a + (side ? side : 1) * h);
        else
            for (double x : {10.0, 1000.0, 100000.0}) xs.push_back((a > 0 ? 1 : -1) * x);
        for (double x : xs)
            list += (list.empty() ? "" : ", ") + std::string("$f(") + T(x, 5) + ")\\approx " + (std::isfinite(F(x)) ? T(F(x), 5) : show(F(x))) + "$";
        steps.push_back(tr("Calculamos valores cada vez mais perto: ⟨0⟩.", {list}));
    } else {
        if (finite && !side && left.stable && right.stable)
            steps.push_back(tr("Os limites laterais são diferentes: pela esquerda $⟨0⟩$, pela direita $⟨1⟩$.", {show(tidyValue(left.v)), show(tidyValue(right.v))}));
        else steps.push_back(tr("Os valores não se aproximam de nenhum número (por exemplo, a função oscila)."));
        steps.push_back(tr("<strong>Solução:</strong> o limite não existe."));
        out.answer = tr("o limite não existe");
        return out;
    }
    const bool euler = std::fabs(result - std::exp(1.0)) < 1e-4;
    const std::string written = euler ? "=e\\approx 2{,}71828" : !std::isfinite(result) || isExact(result) ? "=" + show(result) : "\\approx " + show(result);
    out.answer = "$" + head + tex(f) + written + "$";
    steps.push_back(tr("<strong>Solução:</strong> ⟨0⟩.", {out.answer}));
    out.value = result;
    return out;
}

Engine::Value Engine::sum(const Expr& f, double a, double b) {
    const auto F = [&](double x) { return eval(f, x); };
    const std::string v = varName;
    const std::string term = tex(f);
    const std::string head = "\\displaystyle\\sum_{" + v + "=" + lang.T(a) + "}^{" + (std::isinf(b) ? std::string("\\infty") : lang.T(b)) + "}";
    Value out;
    std::vector<std::string>& steps = out.steps;
    steps.push_back(tr("Queremos $⟨0⟩⟨1⟩$.", {head, term}));
    const auto solved = [&](const std::string& result) {
        steps.push_back(tr("<strong>Solução:</strong> ⟨0⟩.", {result}));
        out.answer = result;
        return out;
    };
    const auto diverges = [&] {
        steps.push_back(tr("<strong>Solução:</strong> a série diverge."));
        out.answer = tr("a série diverge");
        return out;
    };
    if (std::isfinite(b)) {
        if (b < a) {
            steps.push_back(tr("O último índice é menor que o primeiro: a soma é vazia e vale 0."));
            out.answer = "$" + head + term + "=0$";
            return out;
        }
        if (b - a > 100000) fail(tr("O somatório tem demasiados termos (o máximo é 100 000)."));
        std::vector<double> values;
        double total = 0;
        for (double n = a; n <= b; ++n) {
            const double y = F(n);
            if (!std::isfinite(y)) fail(tr("O termo com ⟨0⟩ = ⟨1⟩ não está definido.", {v, lang.T(n)}));
            values.push_back(y);
            total += y;
        }
        std::string shown;
        const auto append = [&](const std::string& s) {
            shown += shown.empty() ? s : s.rfind("-", 0) == 0 ? s : "+" + s;
        };
        if (values.size() <= 8)
            for (double y : values) append(nice(y));
        else {
            for (std::size_t i = 0; i < 4; ++i) append(nice(values[i]));
            append("\\dots");
            append(nice(values[values.size() - 2]));
            append(nice(values.back()));
        }
        steps.push_back(tr("São ⟨0⟩ termos. Substituímos $⟨1⟩$ por $⟨2⟩, ⟨3⟩, \\dots, ⟨4⟩$: $⟨5⟩$.",
                           {std::to_string(values.size()), v, lang.T(a), lang.T(a + 1 <= b ? a + 1 : a), lang.T(b), shown}));
        const bool whole = isExact(total) && total == std::floor(total);
        return solved("$" + head + term + "=" + nice(total) + "$" + (whole ? "" : " $\\;\\approx " + T(total, 6) + "$"));
    }
    std::vector<double> first;
    for (int k = 0; k < 6; ++k) {
        first.push_back(F(a + k));
        if (!std::isfinite(first.back())) fail(tr("Há um termo que não está definido."));
    }
    const double r = first[1] / first[0];
    bool geometric = first[0] != 0 && std::fabs(F(a + 30) - first[0] * std::pow(r, 30)) < 1e-10;
    for (std::size_t i = 1; geometric && i < first.size(); ++i) geometric = std::fabs(first[i] - first[i - 1] * r) < 1e-10 * std::fabs(first[i - 1]);
    if (geometric) {
        if (std::fabs(r) < 1) {
            const std::string result = "$" + head + term + "=" + nice(first[0] / (1 - r)) + "$";
            steps.push_back(tr("É uma <strong>série geométrica</strong> com primeiro termo $⟨0⟩$ e razão $r=⟨1⟩$. Como $|r|\\lt 1$, soma $\\dfrac{a_1}{1-r}$.", {nice(first[0]), nice(r)}));
            return solved(result);
        }
        steps.push_back(tr("É uma série geométrica com razão $⟨0⟩$, com $|r|\\ge 1$.", {nice(r)}));
        return diverges();
    }
    double total = 0, last = 0;
    const int N = 100000;
    for (int k = 0; k < N; ++k) {
        last = F(a + k);
        if (!std::isfinite(last)) break;
        total += last;
    }
    if (std::isfinite(last) && std::fabs(last) * N < 1e-3 * std::max(1.0, std::fabs(total)) * 10) {
        steps.push_back(tr("Somámos os primeiros $100\\,000$ termos; os seguintes já são muito pequenos, por isso o valor é <strong>aproximado</strong>."));
        return solved("$" + head + term + "\\approx " + T(total, 4) + "$");
    }
    // termos do tamanho de c/n somam como a série harmónica, que diverge
    const double p1 = F(a + N) * (a + N), p2 = F(a + 10 * N) * (a + 10 * N);
    if (std::fabs(p1) > 1e-6 && std::fabs(p1 - p2) < 1e-2 * std::fabs(p1)) {
        steps.push_back(tr("Para $n$ grande, os termos são do tamanho de $\\tfrac{c}{n}$: comportam-se como a <strong>série harmónica</strong>."));
        return diverges();
    }
    const bool apart = std::fabs(F(a + N)) > 1e-3;
    steps.push_back(apart ? tr("Os termos não tendem para zero, por isso a série <strong>diverge</strong>.")
                    : std::fabs(last) > 1e-9 ? tr("Os termos encolhem devagar demais: não consigo confirmar que a série converge.")
                                             : tr("Não consigo confirmar que a série converge."));
    out.answer = apart ? tr("a série diverge") : tr("não consigo confirmar que converge");
    return out;
}

}  // namespace ml::cas
