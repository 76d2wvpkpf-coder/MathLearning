// O que se mostra: a resolução de cada tipo de entrada, o estudo de uma função e o gráfico.
#include <algorithm>
#include <cmath>
#include <limits>

#include "engine.h"

namespace ml::cas {
namespace {

constexpr double inf = std::numeric_limits<double>::infinity();
using Curve = std::function<double(double)>;

struct Point {
    double x, y;
    bool vertex = false, hollow = false;
};

Curve curve(const Expr& n) {
    return [n](double x) { return eval(n, x); };
}

std::string join(const std::vector<std::string>& parts, const std::string& with) {
    std::string out;
    for (const std::string& p : parts) out += (out.empty() ? "" : with) + p;
    return out;
}

bool uses(const Expr& n, std::initializer_list<const char*> names) {
    return n && some(n, [&](const Node& k) {
        return k.kind == Kind::Fn && std::any_of(names.begin(), names.end(), [&](const char* s) { return k.name == s; });
    });
}

bool imaginary(const Expr& n) {
    return n && some(n, [](const Node& k) { return k.kind == Kind::Const && k.name == "i"; });
}

/// Regra de Simpson.
double simpson(const Curve& f, double a, double b) {
    const int n = 400;
    const double h = (b - a) / n;
    double s = f(a) + f(b);
    for (int i = 1; i < n; ++i) s += f(a + i * h) * (i % 2 ? 4 : 2);
    return s * h / 3;
}

/// Janela do gráfico à volta dos pontos importantes.
void view(Sketch& g, const std::vector<Point>& points) {
    double lo = -4, hi = 4;
    for (const Point& p : points)
        if (std::isfinite(p.x) && std::fabs(p.x) < 40) lo = std::min(lo, p.x), hi = std::max(hi, p.x);
    g.cx = (lo + hi) / 2;
    g.span = std::max(12.0, (hi - lo) * 1.35);
    double y0 = -2, y1 = 2;
    // também entram alguns valores da própria curva, para não ficar fora da janela
    for (const Curve& f : g.functions)
        for (double x : {0.0, g.cx - 2, g.cx, g.cx + 2})
            if (const double v = f(x); std::fabs(v) <= 15) y0 = std::min(y0, v), y1 = std::max(y1, v);
    for (const Point& p : points)
        if (std::isfinite(p.y) && std::fabs(p.y) < 60) y0 = std::min(y0, p.y), y1 = std::max(y1, p.y);
    g.cy = (y0 + y1) / 2;
    g.spanY = std::max(10.0, (y1 - y0) * 1.35);
}

/// Vértices (parábola, V do módulo) e extremos de polinómios, para os destacar no gráfico.
std::vector<Point> turns(const Engine& engine, const Expr& node) {
    const auto f = curve(node);
    std::vector<double> xs;
    const Expr S = simplify(node);
    const auto inner = S->kind == Kind::Fn && S->name == "abs" ? toPoly(S->a) : std::nullopt;
    const auto poly = toPoly(S);
    if (inner && inner->size() == 2) xs = {-(*inner)[1] / (*inner)[0]};
    else if (poly && poly->size() >= 3 && poly->size() <= 5) {
        if (const auto d = toPoly(simplify(tidy(engine.derive(S))))) {
            std::vector<std::string> ignored;
            for (double x : engine.solvePoly(*d, ignored).sols)
                if ((f(x - 1e-3) - f(x)) * (f(x + 1e-3) - f(x)) > 0) xs.push_back(x);
        }
    }
    std::vector<Point> out;
    for (double x : xs)
        if (std::isfinite(f(x)) && std::fabs(x) < 40) out.push_back({x, f(x), true});
    return out;
}

/// Passa os pontos para o gráfico; o primeiro vértice fica destacado.
void put(Sketch& g, const std::vector<Point>& points) {
    g.marks = true;
    for (const Point& p : points) {
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) continue;
        if (p.hollow) g.holes.push_back({p.x, p.y});
        else if (p.vertex && !g.vertex) g.vertex = {p.x, p.y};
        else if (std::fabs(p.x) > 1e-9 && std::fabs(p.y) > 1e-9) g.points.push_back({p.x, p.y});  // os dos eixos já vão nas marcas
    }
}

/// O polígono entre a curva e o eixo, para sombrear uma área.
void shade(Sketch& g, const Curve& f, double a, double b) {
    const int n = 200;
    g.area = {{a, 0.0}};
    for (int i = 0; i <= n; ++i) {
        const double x = a + (b - a) * i / n, y = f(x);
        if (std::isfinite(y)) g.area.push_back({x, y});
    }
    g.area.push_back({b, 0.0});
}

struct Study {
    std::vector<Section> sections;
    std::vector<Point> points;
    std::vector<double> vertical, horizontal;
    Expr derivative;
    Domain domain;
};

struct Row {
    double a, b;
    std::optional<int> sign;
};

Study analyse(const Engine& e, const Expr& node) {
    const auto f = curve(node);
    const Expr S = simplify(node);
    Study out;
    std::vector<Section>& sections = out.sections;
    std::vector<Point>& points = out.points;
    out.domain = e.domain(node);
    const Domain& dom = out.domain;
    const auto poly = toPoly(S);
    const auto rat = poly ? std::nullopt : toRat(S);
    const bool trig = uses(S, {"sin", "cos", "tan", "cot", "sec", "csc"});
    const bool expo = some(S, [](const Node& k) { return k.kind == Kind::Pow && hasX(k.b); });
    const std::string kind =
        poly ? (poly->size() <= 1 ? e.tr("constante")
                : poly->size() == 2 ? e.tr("polinomial do 1.º grau (reta)")
                : poly->size() == 3 ? e.tr("polinomial do 2.º grau (parábola)")
                                    : e.tr("polinomial de grau ⟨0⟩", {std::to_string(poly->size() - 1)}))
        : rat ? e.tr("racional (quociente de polinómios)")
        : trig ? e.tr("trigonométrica")
        : uses(S, {"sinh", "cosh", "tanh"}) ? e.tr("hiperbólica")
        : expo ? e.tr("exponencial")
        : uses(S, {"ln", "log", "logb"}) ? e.tr("logarítmica")
        : uses(S, {"sqrt", "cbrt"}) ? e.tr("com radicais")
        : uses(S, {"abs"}) ? e.tr("com módulo")
                           : e.tr("composta");
    const std::string symmetry = [&] {
        bool even = true, odd = true;
        int n = 0;
        for (double x : {.37, 1.13, 2.71, 4.9, 7.3}) {
            const double a = f(x), b = f(-x);
            if (std::isfinite(a) != std::isfinite(b)) return e.tr("nem par nem ímpar");
            if (!std::isfinite(a)) continue;
            ++n;
            const double tol = 1e-8 * std::max(1.0, std::fabs(a));
            if (std::fabs(a - b) > tol) even = false;
            if (std::fabs(a + b) > tol) odd = false;
        }
        return !n ? e.tr("nem par nem ímpar")
               : even ? e.tr("par (simétrica em relação ao eixo y)")
               : odd ? e.tr("ímpar (simétrica em relação à origem)")
                     : e.tr("nem par nem ímpar");
    }();

    // 1. a expressão
    std::vector<std::string> first{e.tr("Função: $f(x)=⟨0⟩$.", {e.tex(node)})};
    if (e.tex(S) != e.tex(node)) first.push_back(e.tr("Simplificando: $f(x)=⟨0⟩$.", {e.tex(S)}));
    if (poly && poly->size() > 1 && e.polyTex(*poly) != e.tex(S)) first.push_back(e.tr("Desenvolvida e ordenada: $f(x)=⟨0⟩$.", {e.polyTex(*poly)}));
    first.push_back(e.tr("É uma função <strong>⟨0⟩</strong>, ⟨1⟩.", {kind, symmetry}));
    sections.push_back({e.tr("A expressão"), first, true});

    // 2. domínio
    std::vector<std::string> restrictions;
    for (const auto& c : dom.conditions) restrictions.push_back("$" + c.tex + "$");
    sections.push_back({e.tr("Domínio"),
                        dom.conditions.empty()
                            ? std::vector<std::string>{e.tr("Não há divisões por zero, raízes de negativos nem logaritmos de não positivos."), e.tr("Domínio: $D=\\mathbb{R}$.")}
                            : std::vector<std::string>{e.tr("Restrições: ⟨0⟩.", {join(restrictions, ", ")}), e.tr("Domínio: $D=⟨0⟩$.", {dom.tex})},
                        true});

    // 3. cortes com os eixos
    const double y0 = f(0);
    const Solution zeros = e.solve(node, num(0));
    for (std::size_t i = 0; i < zeros.sols.size() && i < 12; ++i) points.push_back({zeros.sols[i], 0});
    if (std::isfinite(y0)) points.push_back({0, y0});
    sections.push_back({e.tr("Zeros: resolver f(x) = 0"), zeros.steps, true});
    sections.push_back({e.tr("Corte com o eixo y"),
                        {std::isfinite(y0) ? e.tr("Substituímos $x$ por 0: $f(0)=⟨0⟩$. Ponto $(0;\\,⟨1⟩)$.", {e.nice(y0), e.nice(y0)})
                                           : e.tr("$x=0$ não pertence ao domínio, por isso o gráfico não corta o eixo $y$.")}});

    // 4. assíntotas
    std::vector<std::string> asym;
    if (!dom.periodic)
        for (double b : dom.breaks) {
            const double l = f(b - 1e-7), r = f(b + 1e-7), l2 = f(b - 1e-10), r2 = f(b + 1e-10);
            const auto big = [](double v) { return std::isfinite(v) && std::fabs(v) > 12; };
            if ((big(l) && std::fabs(l2) > std::fabs(l) * 1.2) || (big(r) && std::fabs(r2) > std::fabs(r) * 1.2)) {
                out.vertical.push_back(b);
                asym.push_back(e.tr("Assíntota vertical $x=⟨0⟩$: perto desse ponto a função cresce sem limite.", {e.nice(b)}));
            } else if (std::isfinite(l) && std::isfinite(r) && std::fabs(l - r) < 1e-4 && !std::isfinite(f(b))) {
                asym.push_back(e.tr("Em $x=⟨0⟩$ há um <strong>buraco</strong>: a função não está definida, mas aproxima-se de $⟨1⟩$.",
                                    {e.nice(b), e.nice(std::round((l + r) / 2 * 1e4) / 1e4)}));
                points.push_back({b, (l + r) / 2, false, true});
            }
        }
    if (!poly)
        for (const auto& [s, name] : {std::pair{1.0, "+\\infty"}, std::pair{-1.0, "-\\infty"}}) {
            const double a = f(s * 1e5), b = f(s * 1e6), c = f(s * 1e7);
            if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(c)) continue;
            if (!(std::fabs(c - b) < 1e-3 && std::fabs(b - a) < 1e-2)) continue;
            const double L = std::round(c * 1e4) / 1e4;
            asym.push_back(e.tr("Quando $x\\to ⟨0⟩$, $f(x)\\to ⟨1⟩$: assíntota horizontal $y=⟨2⟩$.", {name, e.nice(L), e.nice(L)}));
            if (std::find(out.horizontal.begin(), out.horizontal.end(), L) == out.horizontal.end()) out.horizontal.push_back(L);
        }
    // divisão exata (ex.: (x²−1)/(x−1)) não dá assíntota, só um buraco
    if (rat && rat->p.size() == rat->q.size() + 1) {
        Poly r = rat->p;
        while (r.size() >= rat->q.size()) {
            const double k = r[0] / rat->q[0];
            for (std::size_t i = 0; i < rat->q.size(); ++i) r[i] -= k * rat->q[i];
            r.erase(r.begin());
        }
        if (!std::all_of(r.begin(), r.end(), [](double v) { return std::fabs(v) < 1e-9; })) {
            const double m = rat->p[0] / rat->q[0], b = std::round((f(1e6) - m * 1e6) * 1e3) / 1e3;
            if (std::isfinite(b)) asym.push_back(e.tr("O numerador tem mais um grau que o denominador: assíntota oblíqua $y=⟨0⟩$.", {e.polyTex({m, b})}));
        }
    }
    if (!asym.empty()) sections.push_back({e.tr("Assíntotas e descontinuidades"), asym});

    // 5. derivada, monotonia e extremos
    std::vector<RuleUse> log;
    const Expr d = simplify(tidy(e.derive(S, &log)));
    out.derivative = d;
    const auto df = curve(d);
    std::vector<std::string> ds{e.tr("Derivamos $f(x)=⟨0⟩$.", {e.tex(S)})};
    std::set<std::string> used;
    for (std::size_t i = log.size() > 8 ? log.size() - 8 : 0; i < log.size(); ++i)
        if (used.insert(log[i].name + log[i].from).second)
            ds.push_back(e.tr("<em>⟨0⟩</em>, $⟨1⟩$: a derivada de $⟨2⟩$ é $⟨3⟩$.", {log[i].name, log[i].rule, log[i].from, log[i].to}));
    const auto dp = toPoly(d);
    ds.push_back("<strong>$f'(x)=" + (dp ? e.polyTex(*dp) : e.tex(d)) + "$</strong>");
    if (!dp)
        if (const auto dr = toRat(d); dr && dr->q.size() > 1)
            ds.push_back(e.tr("Desenvolvendo: $f'(x)=\\dfrac{⟨0⟩}{⟨1⟩}$.", {e.polyTex(dr->p), e.polyTex(dr->q)}));
    sections.push_back({e.tr("Derivada, passo a passo"), ds});

    const bool periodic = dom.periodic || trig;
    const double lo = periodic ? -10 : -60, hi = periodic ? 10 : 60;
    const auto signTable = [&](const Expr& g, const std::vector<double>& breaks) {
        std::vector<double> found;
        if (const auto p = toRat(g)) {
            if (p->p.size() > 1) {
                std::vector<std::string> ignored;
                found = e.solvePoly(p->p, ignored).sols;
            }
        } else found = scan(curve(g), lo, hi, 12000);
        std::vector<double> at;
        for (double x : found)
            if (std::isfinite(f(x))) at.push_back(x);
        std::vector<double> critical = at;
        critical.insert(critical.end(), breaks.begin(), breaks.end());
        critical = uniq(critical);
        std::vector<double> edges{-inf};
        edges.insert(edges.end(), critical.begin(), critical.end());
        edges.push_back(inf);
        std::vector<Row> rows;
        for (std::size_t i = 0; i + 1 < edges.size(); ++i) {
            const double a = edges[i], b = edges[i + 1];
            const double m = std::isinf(a) && std::isinf(b) ? .1234 : std::isinf(a) ? b - .7531 : std::isinf(b) ? a + .7531 : (a + b) / 2;
            const double v = eval(g, m);
            Row row{a, b, std::nullopt};
            if (std::isfinite(f(m)) && std::isfinite(v)) row.sign = std::fabs(v) < 1e-10 ? 0 : v > 0 ? 1 : -1;
            rows.push_back(row);
        }
        return std::pair{at, rows};
    };
    const auto nb = [&](double v) { return std::isinf(v) ? std::string(v < 0 ? "-\\infty" : "+\\infty") : e.nice(v); };
    const auto table = [&](const std::vector<Row>& rows, const std::string& up, const std::string& down, const std::string& flat) {
        std::string body;
        for (const Row& r : rows)
            if (r.sign)
                body += "<tr><td>$\\left]" + nb(r.a) + ";\\," + nb(r.b) + "\\right[$</td><td>" + (*r.sign > 0 ? "+" : *r.sign < 0 ? "−" : "0") +
                        "</td><td>" + (*r.sign > 0 ? up : *r.sign < 0 ? down : flat) + "</td></tr>";
        return "<table><tr><th>" + e.tr("Intervalo") + "</th><th>" + e.tr("Sinal") + "</th><th>" +
               e.tr("Função") + "</th></tr>" + body + "</table>";
    };
    std::vector<double> corners;
    if (uses(S, {"abs"}))
        for (double x : scan([&](double t) { const double v = df(t); return std::isfinite(v) ? 1.0 : 0.0; }, lo, hi, 12000))
            if (std::isfinite(f(x))) corners.push_back(x);
    std::vector<double> breaks = dom.breaks;
    breaks.insert(breaks.end(), corners.begin(), corners.end());
    const auto [stationary, mono] = signTable(d, breaks);
    const auto list = [&](const std::vector<double>& xs, std::size_t most) {
        std::vector<std::string> texts;
        for (std::size_t i = 0; i < xs.size() && i < most; ++i) texts.push_back("$" + e.equals(xs[i]) + "$");
        return join(texts, ", ");
    };
    if (poly && poly->size() <= 1) sections.push_back({e.tr("Monotonia e extremos"), {e.tr("A função é constante: não sobe nem desce.")}});
    else if (mono.size() <= 14) {
        std::vector<std::string> ms{
            e.tr("Os candidatos a máximo ou mínimo são onde $f'(x)=0$: ⟨0⟩.", {stationary.empty() ? e.tr("nenhum") : list(stationary, 20)}),
            e.tr("Sinal de $f'$:⟨0⟩", {table(mono, e.tr("crescente ↗"), e.tr("decrescente ↘"), e.tr("constante →"))})};
        std::vector<std::string> found;
        std::vector<double> candidates = stationary;
        candidates.insert(candidates.end(), corners.begin(), corners.end());
        for (double x : uniq(candidates)) {
            const double a = df(x - 1e-4), b = df(x + 1e-4), y = f(x);
            if (!(a * b < 0) || !std::isfinite(y)) continue;
            found.push_back(e.tr("⟨0⟩ local em $(⟨1⟩;\\,⟨2⟩)$", {a > 0 ? e.tr("Máximo") : e.tr("Mínimo"), e.nice(x), e.nice(y)}));
            points.push_back({x, y, true});
        }
        ms.push_back(found.empty() ? e.tr("Não há máximos nem mínimos locais.") : join(found, "; ") + ".");
        sections.push_back({e.tr("Monotonia e extremos"), ms});
    } else if (stationary.empty()) {
        sections.push_back({e.tr("Monotonia e extremos"), {e.tr("Não há máximos nem mínimos locais.")}});
    } else {
        std::vector<double> near;
        for (double x : stationary)
            if (std::fabs(x) < 7) near.push_back(x);
        sections.push_back({e.tr("Monotonia e extremos"), {e.tr("A função oscila muitas vezes. Extremos onde $f'(x)=0$, por exemplo ⟨0⟩.", {list(near, 6)})}});
    }

    // 6. concavidade
    const Expr d2 = simplify(tidy(e.derive(d)));
    const auto d2p = toPoly(d2);
    const auto [turning, conc] = signTable(d2, dom.breaks);
    std::vector<std::string> cs{e.tr("Segunda derivada: $f''(x)=⟨0⟩$.", {d2p ? e.polyTex(*d2p) : e.tex(d2)})};
    if (poly && poly->size() <= 2) cs.push_back(e.tr("É nula: o gráfico é uma reta, sem concavidade."));
    else if (conc.size() <= 14) {
        cs.push_back(e.tr("Sinal de $f''$:⟨0⟩", {table(conc, e.tr("concavidade para cima ∪"), e.tr("concavidade para baixo ∩"), e.tr("reta"))}));
        std::vector<std::string> inflections;
        for (double x : turning)
            if (eval(d2, x - 1e-4) * eval(d2, x + 1e-4) < 0 && std::isfinite(f(x))) {
                points.push_back({x, f(x)});
                inflections.push_back("$(" + e.nice(x) + ";\\," + e.nice(f(x)) + ")$");
            }
        cs.push_back(inflections.empty() ? e.tr("Não há pontos de inflexão.") : e.tr("Pontos de inflexão: ⟨0⟩.", {join(inflections, ", ")}));
    } else cs.push_back(e.tr("A concavidade muda muitas vezes (a função oscila)."));
    sections.push_back({e.tr("Concavidade e inflexão"), cs});
    return out;
}

/// Contas sem x, uma operação de cada vez.
std::vector<std::string> arithmetic(const Engine& e, const Expr& node) {
    std::vector<std::string> lines{e.tex(node)};
    std::function<Expr(const Expr&)> reduce = [&](const Expr& n) -> Expr {
        if (n->kind == Kind::Num || n->kind == Kind::Const) return nullptr;
        if (n->a)
            if (Expr r = reduce(n->a)) return std::make_shared<const Node>(Node{n->kind, n->v, n->name, n->z, r, n->b});
        if (n->b)
            if (Expr r = reduce(n->b)) return std::make_shared<const Node>(Node{n->kind, n->v, n->name, n->z, n->a, r});
        const auto atom = [](const Expr& k) { return !k || k->kind == Kind::Num || k->kind == Kind::Const; };
        if (!atom(n->a) || !atom(n->b)) return nullptr;
        if (n->kind == Kind::Neg) return n->a->kind == Kind::Num ? num(-n->a->v) : nullptr;
        const double v = eval(n, 0);
        return std::isfinite(v) ? num(clean(v)) : nullptr;
    };
    Expr current = node;
    const auto plain = [](std::string s) {
        for (std::size_t at; (at = s.find("dfrac")) != std::string::npos;) s.replace(at, 5, "frac");
        return s;
    };
    for (int k = 0; k < 40; ++k) {
        const Expr r = reduce(current);
        if (!r) break;
        current = r;
        const std::string written = e.tex(current);
        if (plain(written) != plain(lines.back())) lines.push_back(written);
    }
    for (std::size_t i = 0; i < lines.size(); ++i) lines[i] = std::string("$") + (i ? "=" : "") + lines[i] + "$";
    return lines;
}

/// d/dx, integrais, limites e somatórios.
void operation(Engine& e, const Input& in, Calculation& out) {
    using Type = Input::Type;
    const auto f = curve(in.lhs);
    const auto draw = [&](Sketch g, std::vector<Point> points) {
        const std::vector<Point> marks = turns(e, in.lhs);
        points.insert(points.end(), marks.begin(), marks.end());
        view(g, points);
        put(g, points);
        out.graph = std::move(g);
    };
    if (in.type == Type::Derivative) {
        std::vector<RuleUse> log;
        const Expr S = simplify(in.lhs), d = simplify(tidy(e.derive(S, &log)));
        const auto dp = toPoly(d);
        std::vector<std::string> steps{e.tr("Derivamos $f(x)=⟨0⟩$.", {e.tex(S)})};
        std::set<std::string> used;
        for (std::size_t i = log.size() > 10 ? log.size() - 10 : 0; i < log.size(); ++i)
            if (used.insert(log[i].name + log[i].from).second)
                steps.push_back(e.tr("<em>⟨0⟩</em>, $⟨1⟩$: a derivada de $⟨2⟩$ é $⟨3⟩$.", {log[i].name, log[i].rule, log[i].from, log[i].to}));
        const std::string result = "$f'(x)=" + (dp ? e.polyTex(*dp) : e.tex(d)) + "$";
        steps.push_back(e.tr("<strong>Solução:</strong> ⟨0⟩.", {result}));
        out.sections.push_back({e.tr("Derivada, passo a passo"), steps, true});
        out.answer = result;
        Sketch g{{f, curve(d)}, {}};
        g.dashFrom = 1;
        draw(g, {});
        out.note = e.tr("Coral: a função. Azul tracejado: a derivada.");
    } else if (in.type == Type::Integral) {
        const auto r = e.antiderivative(in.lhs);
        if (!r) e.fail(e.tr("Não encontrei uma primitiva com as regras que conheço. Podes calcular um integral definido (∫ com limites): esse faz-se por aproximação."));
        const std::string result = "$\\displaystyle\\int " + e.tex(in.lhs) + "\\,dx=" + e.tex(r->F) + "+C$";
        std::vector<std::string> steps{e.tr("Procuramos uma função cuja derivada seja $⟨0⟩$.", {e.tex(in.lhs)})};
        for (const std::string& rule : r->rules) steps.push_back(e.tr("Usamos a regra $⟨0⟩$.", {rule}));
        steps.push_back(e.tr("Conferimos: a derivada do resultado dá a função inicial. $C$ é uma constante qualquer."));
        steps.push_back(e.tr("<strong>Solução:</strong> ⟨0⟩.", {result}));
        out.sections.push_back({e.tr("Primitiva, passo a passo"), steps, true});
        out.answer = result;
        draw(Sketch{{f, curve(r->F)}, {}}, {});
        out.note = e.tr("Coral: a função. Azul: a primitiva com C = 0.");
    } else if (in.type == Type::DefiniteIntegral) {
        const double a = in.a, b = in.b, lo = std::min(a, b), hi = std::max(a, b);
        if (!std::isfinite(a) || !std::isfinite(b)) e.fail(e.tr("Ainda não calculo integrais com limites infinitos."));
        bool bad = false;
        for (double x : e.domain(in.lhs).breaks) bad = bad || (x >= lo && x <= hi && !std::isfinite(f(x)));
        for (int k = 0; k <= 1000; ++k) bad = bad || !std::isfinite(f(lo + (hi - lo) * k / 1000));
        if (bad) e.fail(e.tr("A função não está definida em todo o intervalo, por isso não calculo este integral."));
        const auto r = e.antiderivative(in.lhs);
        const double approx = simpson(f, a, b);
        const std::string head = "\\displaystyle\\int_{" + e.nice(a) + "}^{" + e.nice(b) + "} " + e.tex(in.lhs) + "\\,dx";
        double value = approx;
        bool exact = false;
        std::vector<std::string> steps{e.tr("Queremos $⟨0⟩$.", {head})};
        if (r) {
            const double Fa = eval(r->F, a), Fb = eval(r->F, b);
            if (std::isfinite(Fa) && std::isfinite(Fb) && std::fabs(Fb - Fa - approx) < 1e-4 * std::max(1.0, std::fabs(approx))) {
                value = Fb - Fa;
                exact = true;
                for (const std::string& rule : r->rules) steps.push_back(e.tr("Usamos a regra $⟨0⟩$.", {rule}));
                steps.push_back(e.tr("Uma primitiva é $F(x)=⟨0⟩$.", {e.tex(r->F)}));
                steps.push_back(e.tr("Pela fórmula de Barrow: $F(⟨0⟩)-F(⟨1⟩)=⟨2⟩-⟨3⟩=⟨4⟩$.",
                                     {e.nice(b), e.nice(a), e.nice(Fb), Fa < 0 ? "(" + e.nice(Fa) + ")" : e.nice(Fa), e.nice(value)}));
            }
        }
        if (!exact) steps.push_back(e.tr("Não uso uma primitiva aqui: somamos muitas fatias finas por baixo da curva (regra de Simpson), o que dá um valor <strong>aproximado</strong>."));
        const std::string result = "$" + head + (exact ? "=" + e.nice(value) : "\\approx " + e.T(value, 6)) + "$";
        steps.push_back(e.tr("<strong>Solução:</strong> ⟨0⟩.", {result}));
        out.sections.push_back({e.tr("Integral, passo a passo"), steps, true});
        out.answer = result;
        Sketch g{{f}, {}};
        shade(g, f, a, b);
        draw(g, {{a, f(a)}, {b, f(b)}, {lo, 0}, {hi, 0}});
        out.note = e.tr("A área sombreada é o integral; o que fica abaixo do eixo conta como negativo.");
    } else if (in.type == Type::Limit) {
        const auto r = e.limit(in.lhs, in.a, in.side);
        out.sections.push_back({e.tr("Limite, passo a passo"), r.steps, true});
        out.answer = r.answer;
        std::vector<Point> points;
        if (std::isfinite(in.a)) {
            const bool there = r.value && std::isfinite(*r.value);
            if (there) points.push_back({in.a, *r.value, false, !std::isfinite(f(in.a))});
            else points.push_back({in.a, 0});
        }
        Sketch g{{f}, {}};
        view(g, points);
        if (r.value && std::isfinite(*r.value)) put(g, points);
        out.graph = std::move(g);
    } else {
        e.varName = in.var;
        const auto r = e.sum(in.lhs, in.a, in.b);
        e.varName = "x";
        out.sections.push_back({e.tr("Somatório, passo a passo"), r.steps, true});
        out.answer = r.answer;
    }
}

}  // namespace
}  // namespace ml::cas

namespace ml {

std::string previewLatex(const std::string& expression, const Lang& lang) {
    cas::Engine engine(lang);
    return engine.preview(engine.parse(expression));
}

std::string areaText(const Calculation& result, double a, double b, const Lang& lang, Sketch* graph) {
    cas::Engine e(lang);
    if (!std::isfinite(a) || !std::isfinite(b)) return e.tr("Os limites a e b têm de ser números.");
    if (result.functions.empty()) return {};
    const auto& f = result.functions.front();
    const double lo = std::min(a, b), hi = std::max(a, b);
    bool bad = false;
    for (double x : result.breaks) bad = bad || (x >= lo && x <= hi);
    for (int k = 0; k <= 400; ++k) bad = bad || !std::isfinite(f(a + (b - a) * k / 400));
    if (bad) return e.tr("Não calculado: a função não está definida em todo o intervalo.");
    if (graph) cas::shade(*graph, f, a, b);
    return e.tr("$\\displaystyle\\int_{⟨0⟩}^{⟨1⟩} f(x)\\,dx\\approx ⟨2⟩$ (as partes abaixo do eixo contam como negativas)",
                {e.nice(a), e.nice(b), e.T(cas::simpson(f, a, b), 5)});
}

Calculation calculate(const std::vector<std::string>& expressions, const Lang& lang) {
    using namespace cas;
    using Type = cas::Input::Type;
    Engine e(lang);
    Calculation out;
    std::vector<cas::Input> inputs;
    for (std::size_t n = 0; n < expressions.size() && n < 3; ++n) {
        if (expressions[n].find_first_not_of(" \t") == std::string::npos) continue;
        try {
            inputs.push_back(e.parse(expressions[n]));
        } catch (const std::invalid_argument& problem) {
            if (expressions.size() == 1) throw;
            e.fail(e.tr("Expressão ⟨0⟩: ⟨1⟩", {std::to_string(n + 1), problem.what()}));
        }
    }
    if (inputs.empty()) e.fail(e.tr("Escreve uma expressão primeiro."));
    const cas::Input& p = inputs[0];
    if (p.type == Type::Derivative || p.type == Type::Integral || p.type == Type::DefiniteIntegral || p.type == Type::Limit || p.type == Type::Sum) {
        if (imaginary(p.lhs)) e.fail(e.tr("Com i não há gráfico de uma função: escreve uma conta ou uma equação."));
        operation(e, p, out);
        return out;
    }
    if (std::any_of(inputs.begin(), inputs.end(), [](const cas::Input& q) { return imaginary(q.lhs) || imaginary(q.rhs); })) {
        e.solveComplex(p, out);
        return out;
    }
    if (p.type == Type::Expression) {
        const double v = eval(p.lhs, 0);
        if (!std::isfinite(v)) {
            const auto z = e.evalComplex(p.lhs);
            if (std::isfinite(z.real()) && std::isfinite(z.imag())) {
                e.solveComplex(p, out);
                return out;
            }
            e.fail(e.tr("Esta conta não tem um resultado real (por exemplo, dividir por zero ou raiz de um negativo)."));
        }
        out.sections.push_back({e.tr("Passo a passo"), arithmetic(e, p.lhs), true});
        const bool whole = e.isExact(v) && v == std::floor(v);
        out.answer = "$" + e.nice(v) + "$" + (whole ? "" : " $\\;\\approx " + e.T(v, 6) + "$");
        return out;
    }
    if (p.type == Type::Equation || p.type == Type::Inequation) {
        const bool inequation = p.type == Type::Inequation;
        const Solution r = inequation ? e.solveInequation(p.lhs, p.rhs, p.relation) : e.solve(p.lhs, p.rhs);
        out.sections.push_back({e.tr("Passo a passo"), r.steps, true});
        out.answer = r.answer;
        const auto g = curve(p.rhs);
        const bool zeroRight = !hasX(p.rhs) && eval(p.rhs, 0) == 0;
        std::vector<Point> points;
        for (std::size_t i = 0, taken = 0; i < r.sols.size() && taken < 20; ++i)
            if (std::fabs(r.sols[i]) < 40) points.push_back({r.sols[i], g(r.sols[i])}), ++taken;
        const std::vector<Point> marks = turns(e, p.lhs);
        points.insert(points.end(), marks.begin(), marks.end());
        Sketch s{{curve(p.lhs)}, {}};
        view(s, points);
        if (!zeroRight) s.functions.push_back(g);
        put(s, points);
        if (inequation)  // a verde, a zona que respeita a inequação
            for (const Interval& part : r.list) {
                const double a = std::max(part.a, s.cx - 3 * s.span), b = std::min(part.b, s.cx + 3 * s.span);
                if (b > a) s.segments.push_back({(a + b) / 2, -1e4, (a + b) / 2, 1e4, 2, false, false, b - a});
            }
        out.graph = std::move(s);
        out.note = zeroRight ? (!r.sols.empty() || inequation ? e.tr("As soluções são onde a curva cruza o eixo x.")
                                                              : e.tr("A curva não cruza o eixo x: não há soluções reais."))
                             : e.tr("Coral: lado esquerdo. Azul: lado direito. As soluções são onde se cruzam.");
        if (inequation) out.note += e.tr(" A verde, a zona que respeita a inequação.");
        return out;
    }
    // uma função (e, se houver, outras para comparar)
    if (some(p.lhs, [](const Node& k) { return k.kind == Kind::Comb || (k.kind == Kind::Fn && k.name == "fact"); }))
        e.fail(e.tr("Os fatoriais e as combinações só existem em números inteiros: usa-os em contas ou no somatório, sem x."));
    std::vector<cas::Input> functions;
    for (const cas::Input& q : inputs)
        if (q.type == Type::Function) functions.push_back(q);
    Study study = analyse(e, p.lhs);
    std::vector<Point> points = study.points;
    static const char* const letters[] = {"f", "g", "h"};
    std::vector<Section> crossings;
    for (std::size_t i = 0; i < functions.size(); ++i)
        for (std::size_t j = i + 1; j < functions.size(); ++j) {
            Solution r = e.solve(functions[i].lhs, functions[j].lhs);
            std::vector<std::string> found;
            for (std::size_t k = 0; k < r.sols.size() && k < 10; ++k) {
                const double x = r.sols[k], y = eval(functions[i].lhs, x);
                points.push_back({x, y});
                found.push_back("$(" + e.nice(x) + ";\\," + e.nice(y) + ")$");
            }
            if (!found.empty()) r.steps.push_back(e.tr("Pontos: ⟨0⟩.", {join(found, ", ")}));
            crossings.push_back({e.tr("Interseções entre ⟨0⟩", {std::string(letters[i]) + " " + e.tr("e") + " " + letters[j]}), r.steps, true});
        }
    Sketch g{{}, {}};
    for (const cas::Input& q : functions) g.functions.push_back(curve(q.lhs));
    view(g, points);
    put(g, points);
    for (double x : study.vertical) g.segments.push_back({x, -1e4, x, 1e4, 3, false, true});
    for (double y : study.horizontal) g.dashed.push_back([y](double) { return y; });
    out.graph = std::move(g);
    for (const cas::Input& q : functions) out.functions.push_back(curve(q.lhs));
    if (study.derivative) out.derivative = curve(study.derivative);
    out.breaks = study.domain.breaks;
    for (Section& s : study.sections) {
        if (functions.size() > 1) s.title = "f: " + s.title;
        out.sections.push_back(std::move(s));
    }
    for (Section& s : crossings) out.sections.push_back(std::move(s));
    if (inputs.size() > functions.size())
        out.note = e.tr("Para comparar, as expressões extra têm de ser funções (sem =, < ou >).");
    return out;
}

}  // namespace ml
