// Resolver equações e inequações passo a passo; domínio de uma função.
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

#include "engine.h"

namespace ml::cas {
namespace {

constexpr double pi = 3.14159265358979323846;
constexpr double inf = std::numeric_limits<double>::infinity();

std::string join(const std::vector<std::string>& parts, const std::string& with) {
    std::string out;
    for (const std::string& p : parts) out += (out.empty() ? "" : with) + p;
    return out;
}

/// A reta partida pelos pontos críticos, ficando onde ok(x).
std::vector<Interval> intervals(const std::vector<double>& points, const std::function<bool(double)>& ok) {
    const std::vector<double> p = uniq(points);
    std::vector<Interval> out;
    std::optional<Interval> current;
    const auto piece = [&](double a, double b, bool point, bool in) {
        if (in) {
            if (!current) current = Interval{a, b, point, point};
            else current->b = b, current->closedB = point;
        } else if (current) {
            out.push_back(*current);
            current.reset();
        }
    };
    for (std::size_t i = 0; i <= p.size(); ++i) {
        const double a = i ? p[i - 1] : -inf, b = i < p.size() ? p[i] : inf;
        const double m = std::isinf(a) && std::isinf(b) ? 0.1234 : std::isinf(a) ? b - 1.2345 : std::isinf(b) ? a + 1.2345 : (a + b) / 2;
        piece(a, b, false, ok(m));
        if (i < p.size()) piece(b, b, true, ok(b));
    }
    if (current) out.push_back(*current);
    return out;
}

bool satisfies(const Condition& c, double x) {
    const double v = eval(c.arg, x);
    return std::isfinite(v) && (c.op == 0 ? std::fabs(v) > 1e-9 : c.op == 1 ? v > 0 : v >= -1e-12);
}

}  // namespace

std::string Engine::surdRoot(double a, double b, double d, double v, const std::string& name) const {
    if (isExact(v)) return equals(v, name);
    const auto whole = [](double k) { return k == std::floor(k) && std::fabs(k) < 1e9; };
    if (whole(a) && whole(b) && whole(d)) {
        long long c = 1, m = static_cast<long long>(d), top = -static_cast<long long>(b), den = 2 * static_cast<long long>(a);
        for (long long k = 2; k * k <= m; ++k)
            while (m % (k * k) == 0) m /= k * k, c *= k;
        const bool plus = v - static_cast<double>(top) / static_cast<double>(den) > 0;
        const long long g = std::max(std::gcd(std::gcd(top, c), den), 1LL);
        top /= g, c /= g, den /= g;
        if (den < 0) den = -den, top = -top;
        const std::string radical = (c == 1 ? "" : std::to_string(c)) + "\\sqrt{" + std::to_string(m) + "}";
        const std::string body = top ? std::to_string(top) + (plus ? " + " : " - ") + radical : (plus ? "" : "-") + radical;
        return name + "=" + (den == 1 ? body : "\\dfrac{" + body + "}{" + std::to_string(den) + "}") + "\\approx " + T(v, 4);
    }
    return name + "\\approx " + T(v, 4);
}

Roots Engine::solvePoly(Poly p, std::vector<std::string>& steps) const {
    while (p.size() > 1 && std::fabs(p[0]) < 1e-10) p.erase(p.begin());
    for (double& c : p) c = clean(c);
    const std::size_t n = p.size() - 1;
    const auto paren = [&](double k) { return k < 0 ? "(" + nice(k) + ")" : nice(k); };
    if (n == 0) {
        const bool all = std::fabs(p[0]) < 1e-10;
        steps.push_back(all ? tr("Fica $0=0$: é verdade para <strong>qualquer</strong> $x$.")
                            : tr("Fica $⟨0⟩=0$, que é falso: <strong>não há solução</strong>.", {nice(p[0])}));
        return {{}, std::nullopt, all};
    }
    if (n == 1) {
        const double a = p[0], b = p[1], x = -b / a;
        if (b != 0) steps.push_back(tr("Passamos o termo sem $x$ para o outro lado: $⟨0⟩=⟨1⟩$.", {polyTex({a, 0}), nice(-b)}));
        if (a != 1) steps.push_back(tr("Dividimos por $⟨0⟩$: $⟨1⟩$.", {nice(a), equals(x)}));
        else steps.push_back("$" + equals(x) + "$.");
        return {{x}};
    }
    if (n == 2) {
        const double a = p[0], b = p[1], c = p[2], D = clean(b * b - 4 * a * c);
        steps.push_back(tr("Equação do 2.º grau com $a=⟨0⟩$, $b=⟨1⟩$, $c=⟨2⟩$.", {nice(a), nice(b), nice(c)}));
        steps.push_back(tr("Discriminante: $\\Delta=b^2-4ac=⟨0⟩^2-4\\cdot ⟨1⟩\\cdot ⟨2⟩=⟨3⟩$.", {paren(b), paren(a), paren(c), nice(D)}));
        const double xv = -b / (2 * a);
        if (D < 0) {
            const double im = std::sqrt(-D) / (2 * std::fabs(a));
            steps.push_back(tr("Como $\\Delta\\lt0$, <strong>não há soluções reais</strong>."));
            steps.push_back(tr("Nos complexos, com $i^2=-1$: $x=\\dfrac{-b\\pm i\\sqrt{-\\Delta}}{2a}$, ou seja, $x_1=⟨0⟩+⟨1⟩\\,i$ e $x_2=⟨2⟩-⟨3⟩\\,i$.",
                               {nice(xv), nice(im), nice(xv), nice(im)}));
            return {{}, std::pair{xv, im}};
        }
        if (D == 0) {
            steps.push_back(tr("Como $\\Delta=0$, há uma solução (dupla): $x=-\\dfrac{b}{2a}$, logo $⟨0⟩$.", {equals(xv)}));
            return {{xv}};
        }
        std::vector<double> s{(-b - std::sqrt(D)) / (2 * a), (-b + std::sqrt(D)) / (2 * a)};
        std::sort(s.begin(), s.end());
        steps.push_back(tr("Como $\\Delta\\gt0$, há duas soluções: $x=\\dfrac{-b\\pm\\sqrt{\\Delta}}{2a}=\\dfrac{⟨0⟩\\pm\\sqrt{⟨1⟩}}{⟨2⟩}$.",
                           {nice(-b), nice(D), nice(2 * a)}));
        steps.push_back(tr("Logo $⟨0⟩$ e $⟨1⟩$.", {surdRoot(a, b, D, s[0], "x_1"), surdRoot(a, b, D, s[1], "x_2")}));
        return {s};
    }
    // grau 3 ou mais
    if (std::fabs(p[n]) < 1e-10) {
        const Poly lower(p.begin(), p.end() - 1);
        steps.push_back(tr("Não há termo independente, por isso pomos $x$ em evidência: $x\\left(⟨0⟩\\right)=0$. Então $x=0$ ou o que está entre parênteses é zero.", {polyTex(lower)}));
        Roots r = solvePoly(lower, steps);
        r.sols.push_back(0);
        r.sols = uniq(r.sols);
        return r;
    }
    std::optional<double> candidate;
    if (ratio(p[0], 100) && ratio(p[n], 100)) {
        double den = 1;
        for (double c : p) {
            const auto r = ratio(c, 100);
            if (!r || den > 1e5) {
                den = inf;
                break;
            }
            const long long m = static_cast<long long>(den), q = static_cast<long long>(r->second);
            den = static_cast<double>(m / std::gcd(m, q) * q);
        }
        if (den < 1e5) {
            const auto divisors = [](double m) {
                std::vector<double> d;
                const long long k = static_cast<long long>(std::llround(m));
                for (long long i = 1; i <= std::min(k, 2000LL); ++i)
                    if (k % i == 0) d.push_back(static_cast<double>(i));
                return d;
            };
            for (double u : divisors(std::fabs(p[n] * den)))
                for (double v : divisors(std::fabs(p[0] * den)))
                    for (double z : {u / v, -u / v})
                        if (!candidate && std::fabs(polyValue(p, z)) < 1e-8) candidate = z;
        }
    }
    if (candidate) {
        Poly q{p[0]};
        for (std::size_t i = 1; i + 1 < p.size(); ++i) q.push_back(clean(p[i] + q[i - 1] * *candidate));
        steps.push_back(tr("Testando divisores, $P(⟨0⟩)=0$. Pela regra de Ruffini: $⟨1⟩=\\left(x ⟨2⟩ ⟨3⟩\\right)\\left(⟨4⟩\\right)$.",
                           {nice(*candidate), polyTex(p), *candidate < 0 ? "+" : "-", nice(std::fabs(*candidate)), polyTex(q)}));
        Roots r = solvePoly(q, steps);
        r.sols.push_back(*candidate);
        r.sols = uniq(r.sols);
        return r;
    }
    double bound = 1;
    for (std::size_t i = 1; i < p.size(); ++i) bound = std::max(bound, 1 + std::fabs(p[i] / p[0]));
    const std::vector<double> z = scan([&](double x) { return polyValue(p, x); }, -std::min(bound, 1e4), std::min(bound, 1e4));
    steps.push_back(tr("O polinómio $⟨0⟩$ não tem uma fatorização simples, por isso procuramos os zeros <strong>numericamente</strong> (onde muda de sinal ou toca no eixo).", {polyTex(p)}));
    std::vector<std::string> found;
    for (double v : z) found.push_back("$x\\approx " + T(v, 4) + "$");
    steps.push_back(z.empty() ? tr("Não há zeros reais.") : tr("Obtemos ⟨0⟩.", {join(found, ", ")}));
    return {z, std::nullopt, false, true};
}

/// Resolve u(x) = v (constante) quando x aparece uma só vez.
std::optional<std::vector<double>> Engine::isolate(const Expr& u, double v, std::vector<std::string>& steps,
                                                   std::optional<Periodic>& periodic, int depth) const {
    using Result = std::optional<std::vector<double>>;
    const auto none = [&](const std::string& why) -> Result {
        steps.push_back(why + tr(" Este caso não dá solução."));
        return std::vector<double>{};
    };
    const auto next = [&](const Expr& a, double b, const std::string& how) -> Result {
        steps.push_back(how + ": $" + tex(a) + "=" + nice(b) + "$.");
        return isolate(a, b, steps, periodic, depth + 1);
    };
    const auto both = [&](const Expr& a, double first, double second) -> Result {
        const Result p = isolate(a, first, steps, periodic, depth + 1);
        const Result q = isolate(a, second, steps, periodic, depth + 1);
        if (!p || !q) return std::nullopt;
        std::vector<double> all = *p;
        all.insert(all.end(), q->begin(), q->end());
        return all;
    };
    if (u->kind == Kind::X) return std::vector<double>{v};
    if (depth > 12) return std::nullopt;
    if (u->kind == Kind::Neg) return next(u->a, -v, tr("Trocamos o sinal dos dois lados"));
    if (u->kind == Kind::Add || u->kind == Kind::Sub || u->kind == Kind::Mul || u->kind == Kind::Div) {
        const bool left = hasX(u->a);
        const Expr w = left ? u->a : u->b;
        const double k = eval(left ? u->b : u->a, 0);
        if (!std::isfinite(k)) return std::nullopt;
        if (u->kind == Kind::Add) return next(w, v - k, tr("Subtraímos $⟨0⟩$ aos dois lados", {nice(k)}));
        if (u->kind == Kind::Sub)
            return left ? next(w, v + k, tr("Somamos $⟨0⟩$ aos dois lados", {nice(k)}))
                        : next(w, k - v, tr("Passamos o termo com $x$ para um lado e o resto para o outro"));
        if (u->kind == Kind::Mul) {
            if (k == 0) return std::nullopt;
            return next(w, v / k, tr("Dividimos os dois lados por $⟨0⟩$", {nice(k)}));
        }
        if (left) {
            if (k == 0) return std::nullopt;
            return next(w, v * k, tr("Multiplicamos os dois lados por $⟨0⟩$", {nice(k)}));
        }
        if (std::fabs(v) < 1e-12) return none(tr("Uma fração com numerador $⟨0⟩$ nunca é zero.", {nice(k)}));
        if (k == 0) return std::nullopt;
        return next(w, k / v, tr("Trocamos o denominador com o resultado"));
    }
    if (u->kind == Kind::Pow) {
        if (!hasX(u->b)) {
            const double k = eval(u->b, 0);
            if (k == std::floor(k) && k > 1) {
                if (std::fmod(k, 2) == 0) {
                    if (v < -1e-12) return none(tr("Uma potência de expoente par nunca é negativa."));
                    const double r = std::pow(std::max(v, 0.0), 1 / k);
                    if (r < 1e-12) return next(u->a, 0, tr("Aplicamos a raiz"));
                    steps.push_back(tr("Expoente par: há o caso positivo e o negativo, $⟨0⟩=\\pm ⟨1⟩$.", {tex(u->a), nice(r)}));
                    return both(u->a, r, -r);
                }
                return next(u->a, (v < 0 ? -1 : 1) * std::pow(std::fabs(v), 1 / k), tr("Aplicamos a raiz de índice ⟨0⟩", {lang.fmt(k)}));
            }
            if (k == 0 || v < 0 || !std::isfinite(k)) return std::nullopt;
            return next(u->a, std::pow(v, 1 / k), tr("Elevamos os dois lados a $\\frac{1}{⟨0⟩}$", {nice(k)}));
        }
        if (!hasX(u->a)) {
            const double base = eval(u->a, 0);
            if (!(base > 0) || base == 1) return std::nullopt;
            if (v <= 0) return none(tr("Uma exponencial é sempre positiva."));
            const double exact = std::log(v) / std::log(base), w = clean(exact);
            steps.push_back(tr("Aplicamos logaritmo aos dois lados: $⟨0⟩=\\log_{⟨1⟩}⟨2⟩$, isto é, $⟨3⟩⟨4⟩⟨5⟩$.",
                               {tex(u->b), tex(u->a), nice(v), tex(u->b), isExact(w) ? "=" : "\\approx ", nice(w)}));
            return isolate(u->b, exact, steps, periodic, depth + 1);
        }
        return std::nullopt;
    }
    if (u->kind != Kind::Fn) return std::nullopt;
    const Expr a = u->a;
    const std::string& f = u->name;
    if (f == "sqrt") return v < 0 ? none(tr("Uma raiz quadrada nunca é negativa.")) : next(a, v * v, tr("Elevamos os dois lados ao quadrado"));
    if (f == "cbrt") return next(a, v * v * v, tr("Elevamos os dois lados ao cubo"));
    if (f == "abs") {
        if (v < 0) return none(tr("Um módulo nunca é negativo."));
        if (v == 0) return next(a, 0, tr("O módulo só é zero se o que está dentro for zero"));
        steps.push_back(tr("Módulo: há dois casos, $⟨0⟩=⟨1⟩$ ou $⟨2⟩=⟨3⟩$.", {tex(a), nice(v), tex(a), nice(-v)}));
        return both(a, v, -v);
    }
    if (f == "ln") return next(a, std::exp(v), tr("Aplicamos a exponencial de base $e$"));
    if (f == "log") return next(a, std::pow(10, v), tr("Usamos a base 10 nos dois lados"));
    if (f == "logb") return next(a, std::pow(u->v, v), tr("Usamos a base ⟨0⟩ nos dois lados", {lang.fmt(u->v)}));
    if (f == "asin" || f == "acos" || f == "atan") {
        const bool ok = f == "asin" ? std::fabs(v) <= pi / 2 : f == "acos" ? v >= 0 && v <= pi : std::fabs(v) < pi / 2;
        if (!ok) return none(tr("Esse valor está fora do que a função inversa pode dar."));
        return next(a, clean(f == "asin" ? std::sin(v) : f == "acos" ? std::cos(v) : std::tan(v)), tr("Aplicamos a função trigonométrica"));
    }
    if (f == "sec" || f == "csc" || f == "cot") {
        if (v == 0) return f == "cot" ? isolate(fn("cos", a), 0, steps, periodic, depth + 1) : none(tr("Essa função nunca é zero."));
        return next(fn(f == "sec" ? "cos" : f == "csc" ? "sin" : "tan", a), 1 / v, tr("Usamos o inverso"));
    }
    if (f == "sinh") return next(a, std::asinh(v), tr("Aplicamos a função inversa do seno hiperbólico"));
    if (f == "tanh")
        return std::fabs(v) >= 1 ? none(tr("A tangente hiperbólica está sempre entre −1 e 1."))
                                 : next(a, std::atanh(v), tr("Aplicamos a função inversa da tangente hiperbólica"));
    if (f == "cosh") {
        if (v < 1) return none(tr("O cosseno hiperbólico nunca é menor que 1."));
        const double w = std::acosh(v);
        if (w < 1e-9) return next(a, 0, tr("O mínimo do cosseno hiperbólico é em 0"));
        steps.push_back(tr("O cosseno hiperbólico é par: $⟨0⟩=\\pm ⟨1⟩$.", {tex(a), nice(w)}));
        return both(a, w, -w);
    }
    if (f == "sin" || f == "cos" || f == "tan") {
        const auto line = toPoly(a);
        if (!line || line->size() != 2 || (depth > 0 && periodic)) return std::nullopt;
        if (f != "tan" && std::fabs(v) > 1 + 1e-12) return none(tr("O seno e o cosseno estão sempre entre −1 e 1."));
        const double w = std::max(-1.0, std::min(1.0, v));
        const std::vector<double> angles = f == "tan" ? std::vector<double>{std::atan(v)}
                                           : f == "sin" ? std::vector<double>{std::asin(w), pi - std::asin(w)}
                                                        : std::vector<double>{std::acos(w), -std::acos(w)};
        const double period = f == "tan" ? pi : 2 * pi;
        std::vector<double> list;
        std::vector<std::string> shown;
        for (std::size_t i = 0; i < angles.size(); ++i)
            if (!i || std::fabs(std::sin((angles[i] - angles[0]) / 2)) > 1e-9) list.push_back(angles[i]), shown.push_back(nice(angles[i]));
        steps.push_back(tr("Os ângulos que servem são $⟨0⟩=⟨1⟩$, repetindo-se de $⟨2⟩$ em $⟨3⟩$.",
                           {tex(a), join(shown, "$ " + tr("ou") + " $" + tex(a) + "="), nice(period), nice(period)}));
        const double m = (*line)[0], b = (*line)[1], per = period / std::fabs(m);
        std::vector<double> bases;
        for (double t : list) bases.push_back(std::fmod(std::fmod((t - b) / m, per) + per, per));
        if (!periodic) periodic = Periodic{per, {}};
        periodic->bases.insert(periodic->bases.end(), bases.begin(), bases.end());
        std::vector<std::string> families;
        for (double z : uniq(bases)) families.push_back("$x=" + (std::fabs(z) < 1e-10 ? "" : nice(z) + "+") + nice(per) + "\\,k$");
        steps.push_back(tr("Resolvendo em ordem a $x$, com $k$ inteiro: ⟨0⟩.", {join(families, " " + tr("ou") + " ")}));
        std::vector<double> sols;
        for (int k = -2; k <= 2; ++k)
            for (double z : bases) sols.push_back(z + k * per);
        return sols;
    }
    return std::nullopt;
}

std::vector<Condition> Engine::conditions(const Expr& node) const {
    std::vector<Condition> out;
    std::set<std::string> seen;
    const auto put = [&](const Expr& arg, int op, const std::string& text) {
        if (hasX(arg) && seen.insert(text).second) out.push_back({arg, op, text});
    };
    std::function<void(const Expr&)> walk = [&](const Expr& k) {
        if (k->kind == Kind::Div) put(k->b, 0, tex(k->b) + "\\neq 0");
        if (k->kind == Kind::Fn) {
            const std::string& f = k->name;
            if (f == "sqrt") put(k->a, 2, tex(k->a) + "\\ge 0");
            if (f == "ln" || f == "log" || f == "logb") put(k->a, 1, tex(k->a) + "\\gt 0");
            if (f == "tan" || f == "sec") put(fn("cos", k->a), 0, "\\cos\\left(" + tex(k->a) + "\\right)\\neq 0");
            if (f == "cot" || f == "csc") put(fn("sin", k->a), 0, "\\sin\\left(" + tex(k->a) + "\\right)\\neq 0");
            if (f == "asin" || f == "acos") put(bin(Kind::Sub, num(1), fn("abs", k->a)), 2, "-1\\le " + tex(k->a) + "\\le 1");
        }
        if (k->kind == Kind::Pow) {
            if (!hasX(k->b)) {
                const double e = eval(k->b, 0);
                if (e != std::floor(e)) {
                    const auto q = ratio(e, 99);
                    if (!q || std::fmod(q->second, 2) == 0) put(k->a, e > 0 ? 2 : 1, tex(k->a) + (e > 0 ? "\\ge" : "\\gt") + " 0");
                    else if (e < 0) put(k->a, 0, tex(k->a) + "\\neq 0");
                } else if (e < 0) put(k->a, 0, tex(k->a) + "\\neq 0");
            } else if (hasX(k->a)) put(k->a, 1, tex(k->a) + "\\gt 0");
        }
        if (k->a) walk(k->a);
        if (k->b) walk(k->b);
    };
    walk(node);
    return out;
}

Domain Engine::domain(const Expr& node) const {
    Domain d;
    d.conditions = conditions(node);
    if (d.conditions.empty()) {
        d.tex = "\\mathbb{R}";
        d.list = {{-inf, inf}};
        return d;
    }
    std::vector<std::string> texts;
    for (const Condition& c : d.conditions) {
        d.periodic = d.periodic || some(c.arg, [](const Node& k) {
            return k.kind == Kind::Fn && (k.name == "sin" || k.name == "cos" || k.name == "tan" || k.name == "cot" || k.name == "sec" || k.name == "csc");
        });
        const auto p = toPoly(c.arg);
        std::vector<std::string> ignored;
        const std::vector<double> found = p && p->size() > 1 ? solvePoly(*p, ignored).sols : scan([&](double x) { return eval(c.arg, x); });
        d.breaks.insert(d.breaks.end(), found.begin(), found.end());
        texts.push_back(c.tex);
    }
    d.breaks = uniq(d.breaks);
    if (d.periodic) {
        d.tex = "\\{x\\in\\mathbb{R}: " + join(texts, ",\\ ") + "\\}";
        return d;
    }
    d.list = intervals(d.breaks, [&](double x) {
        return std::all_of(d.conditions.begin(), d.conditions.end(), [&](const Condition& c) { return satisfies(c, x); }) &&
               std::isfinite(eval(node, x));
    });
    d.tex = intervalTex(d.list);
    return d;
}

Solution Engine::solve(const Expr& lhs, const Expr& rhs) const {
    Solution out;
    std::vector<std::string>& steps = out.steps;
    std::optional<Periodic> periodic;
    const Expr L = simplify(lhs), R = simplify(rhs), h = bin(Kind::Sub, L, R);
    const auto f = [&](double x) { return eval(L, x) - eval(R, x); };
    const bool zeroRight = R->kind == Kind::Num && R->v == 0;
    steps.push_back(tr("Queremos resolver $⟨0⟩=⟨1⟩$.", {tex(L), tex(R)}));
    const std::vector<Condition> conds = conditions(bin(Kind::Sub, lhs, rhs));
    if (!conds.empty()) {
        std::vector<std::string> texts;
        for (const auto& c : conds) texts.push_back("$" + c.tex + "$");
        steps.push_back(tr("Condições para a equação fazer sentido: ⟨0⟩.", {join(texts, ", ")}));
    }
    std::optional<Roots> res;
    std::string bothAnswer;
    if (countX(h) == 1) {
        const bool left = hasX(L);
        const std::size_t mark = steps.size();
        if (auto s = isolate(left ? L : R, eval(left ? R : L, 0), steps, periodic, 0)) res = Roots{*s};
        else {
            steps.resize(mark);
            periodic.reset();
        }
    }
    if (!res && zeroRight && L->kind == Kind::Mul && hasX(L->a) && hasX(L->b)) {
        steps.push_back(tr("Um produto é zero quando um dos fatores é zero: $⟨0⟩=0$ ou $⟨1⟩=0$.", {tex(L->a), tex(L->b)}));
        const Solution a = solve(L->a, num(0)), b = solve(L->b, num(0));
        for (const Solution* part : {&a, &b})
            for (std::size_t i = 1; i + 1 < part->steps.size(); ++i) steps.push_back(part->steps[i]);  // sem o enunciado e a solução
        res = Roots{a.sols};
        res->sols.insert(res->sols.end(), b.sols.begin(), b.sols.end());
        res->numeric = a.numeric || b.numeric;
        if (a.periodic || b.periodic) bothAnswer = a.answer + " " + tr("ou") + " " + b.answer;
    }
    if (!res) {
        if (const auto p = toPoly(h)) {
            if (!zeroRight || polyTex(*p) != tex(L))
                steps.push_back(tr("Passamos tudo para o primeiro membro e juntamos os termos semelhantes: $⟨0⟩=0$.", {polyTex(*p)}));
            res = solvePoly(*p, steps);
        } else if (const auto r = toRat(h); r && r->q.size() > 1) {
            const std::string whole = "\\dfrac{" + polyTex(r->p) + "}{" + polyTex(r->q) + "}";
            if (whole != tex(L) || !zeroRight) steps.push_back(tr("Reduzimos tudo ao mesmo denominador: $⟨0⟩=0$.", {whole}));
            steps.push_back(tr("Uma fração é zero quando o numerador é zero e o denominador não: resolvemos $⟨0⟩=0$.", {polyTex(r->p)}));
            res = solvePoly(r->p, steps);
        }
    }
    if (!res) {
        const std::vector<double> z = scan(f);
        steps.push_back(tr("Esta equação não se resolve isolando o $x$ com as operações habituais. Procuramos então as soluções <strong>numericamente</strong>, entre −60 e 60."));
        if (z.empty()) steps.push_back(tr("Não encontrámos nenhuma solução real nesse intervalo."));
        else {
            std::vector<double> near = z;
            std::stable_sort(near.begin(), near.end(), [](double a, double b) { return std::fabs(a) < std::fabs(b); });
            if (near.size() > 12) near.resize(12);
            std::sort(near.begin(), near.end());
            std::vector<std::string> texts;
            for (double v : near) texts.push_back("$x\\approx " + T(v, 4) + "$");
            steps.push_back(tr("Encontrámos ⟨0⟩⟨1⟩.", {z.size() > 12 ? tr("muitas; as 12 mais próximas de zero são ") : "", join(texts, ", ")}));
        }
        res = Roots{z, std::nullopt, false, true};
    }
    std::vector<double> sols;
    for (double x : res->sols)
        if (std::isfinite(x)) sols.push_back(x);
    sols = uniq(sols);
    out.numeric = res->numeric;
    out.all = res->all;
    if (!bothAnswer.empty()) {
        steps.push_back(tr("<strong>Solução:</strong> ⟨0⟩.", {bothAnswer}));
        for (double x : sols)
            if (std::fabs(f(x)) < 1e-5) out.sols.push_back(x);
        out.answer = bothAnswer;
        out.periodic = Periodic{};
        return out;
    }
    std::vector<std::string> bad;
    for (double x : sols) {
        const double v = f(x);
        if (std::isfinite(v) && std::fabs(v) < 1e-5 * std::max(1.0, std::fabs(eval(L, x)))) out.sols.push_back(x);
        else bad.push_back("$x=" + nice(x) + "$");
    }
    if (!bad.empty() && !periodic)
        steps.push_back(tr("Verificação: ⟨0⟩ não serve (não respeita as condições), por isso rejeitamos.", {join(bad, ", ")}));
    if (periodic && !out.sols.empty()) {
        Periodic per{periodic->period, uniq(periodic->bases)};
        // junta famílias igualmente espaçadas: 0 + 2πk e π + 2πk é o mesmo que πk
        if (per.bases.size() > 1) {
            const double step = per.period / static_cast<double>(per.bases.size());
            bool even = true;
            for (std::size_t i = 0; i < per.bases.size(); ++i)
                even = even && std::fabs(per.bases[i] - per.bases[0] - static_cast<double>(i) * step) < 1e-9;
            if (even) per.period = step, per.bases.resize(1);
        }
        out.periodic = per;
    }
    if (res->all) out.answer = tr("todos os números reais") + (conds.empty() ? "" : tr(" do domínio"));
    else if (out.periodic) {
        std::vector<std::string> families;
        for (double z : out.periodic->bases)
            families.push_back("$x=" + (std::fabs(z) < 1e-10 ? "" : nice(z) + "+") + nice(out.periodic->period) + "\\,k$");
        out.answer = join(families, " " + tr("ou") + " ") + tr(", com $k$ inteiro");
    } else if (!out.sols.empty()) {
        std::vector<std::string> texts;
        for (std::size_t i = 0; i < out.sols.size() && i < 12; ++i) texts.push_back("$" + equals(out.sols[i]) + "$");
        out.answer = join(texts, " ; ") + (out.sols.size() > 12 ? " …" : "");
    } else if (res->complex)
        out.answer = tr("sem soluções reais; complexas: $⟨0⟩\\pm ⟨1⟩\\,i$", {nice(res->complex->first), nice(res->complex->second)});
    else out.answer = tr("não há solução real");
    steps.push_back(tr("<strong>Solução:</strong> ⟨0⟩.", {out.answer}));
    return out;
}

Solution Engine::solveInequation(const Expr& lhs, const Expr& rhs, const std::string& op) const {
    Solution out;
    const Expr L = simplify(lhs), R = simplify(rhs), h = bin(Kind::Sub, L, R);
    const std::string opTex = op == "<" ? "\\lt" : op == ">" ? "\\gt" : op == "≤" ? "\\le" : "\\ge";
    const auto f = [&](double x) { return eval(L, x) - eval(R, x); };
    std::vector<std::string>& steps = out.steps;
    steps.push_back(tr("Queremos resolver $⟨0⟩⟨1⟩⟨2⟩$.", {tex(L), opTex + " ", tex(R)}));
    const Solution inner = solve(L, R);
    const Domain dom = domain(bin(Kind::Sub, lhs, rhs));
    if (!dom.conditions.empty()) {
        std::vector<std::string> texts;
        for (const auto& c : dom.conditions) texts.push_back("$" + c.tex + "$");
        steps.push_back(tr("Condições: ⟨0⟩.", {join(texts, ", ")}));
    }
    steps.push_back(tr("Primeiro descobrimos onde os dois lados são <strong>iguais</strong>: ⟨0⟩.", {inner.answer}));
    const bool periodic = inner.periodic || dom.periodic;
    const std::vector<double> zeros = periodic ? scan(f, -10, 10, 4000) : inner.sols;
    std::vector<double> critical = zeros;
    const std::vector<double> more = periodic ? scan([&](double x) { const double v = 1 / f(x); return std::fabs(v) < 1e-7 ? 0 : v; }, -10, 10, 4000) : dom.breaks;
    critical.insert(critical.end(), more.begin(), more.end());
    critical = uniq(critical);
    out.list = intervals(critical, [&](double x) {
        double v = f(x);
        if (!std::isfinite(v)) return false;
        if (std::fabs(v) < 1e-8) v = 0;
        return op == "<" ? v < 0 : op == ">" ? v > 0 : op == "≤" ? v <= 0 : v >= 0;
    });
    if (!critical.empty() && critical.size() <= 8) {
        std::vector<double> edges{-inf};
        edges.insert(edges.end(), critical.begin(), critical.end());
        edges.push_back(inf);
        const auto n = [&](double v) { return std::isinf(v) ? std::string(v < 0 ? "-\\infty" : "+\\infty") : nice(v); };
        std::string rows;
        for (std::size_t i = 0; i + 1 < edges.size(); ++i) {
            const double a = edges[i], b = edges[i + 1], m = std::isinf(a) ? b - 1.2345 : std::isinf(b) ? a + 1.2345 : (a + b) / 2, v = f(m);
            rows += "<tr><td>$\\left]" + n(a) + ";\\," + n(b) + "\\right[$</td><td>" +
                    (!std::isfinite(v) ? tr("não definida") : v > 0 ? "+" : v < 0 ? "−" : "0") + "</td></tr>";
        }
        steps.push_back(tr("Depois vemos o sinal de $⟨0⟩$ em cada intervalo:", {tex(simplify(h))}) +
                        "<table><tr><th>" + tr("Intervalo") + "</th><th>" + tr("Sinal") + "</th></tr>" + rows + "</table>");
    } else steps.push_back(tr("Depois testamos um ponto em cada intervalo entre essas soluções."));
    if (periodic) {
        std::vector<Interval> shown;
        for (const Interval& s : out.list)
            if (s.b > -10 && s.a < 10)
                shown.push_back({std::max(s.a, -10.0), std::min(s.b, 10.0), s.a < -10 || s.closedA, s.b > 10 || s.closedB});
        out.answer = tr("$⟨0⟩$ (mostrado apenas entre −10 e 10, porque repete-se)", {intervalTex(shown)});
    } else out.answer = "$x\\in " + intervalTex(out.list) + "$";
    steps.push_back(tr("<strong>Solução:</strong> ⟨0⟩.", {out.answer}));
    out.sols = zeros;
    return out;
}

}  // namespace ml::cas
