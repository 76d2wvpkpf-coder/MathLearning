// Exemplos de trigonometria, números especiais e cálculo (os de web/temas.js).
#include <numeric>

#include "common.h"
#include "ml/expr.h"

namespace ml::detail {
namespace {

using Fn = std::function<double(double)>;

/// Só algarismos (até 8), para as dízimas.
std::string digits(const Ctx& c, const Input& in, const std::string& key) {
    const std::string s = in.text(key);
    if (s.size() > 8 || s.find_first_not_of("0123456789") != std::string::npos)
        complain(c.tr("«⟨0⟩» aceita apenas algarismos (até 8).", {in.label(key)}));
    return s;
}

long long toInt(const std::string& s) { return s.empty() ? 0 : std::stoll(s); }
long long power10(std::size_t n) {
    long long p = 1;
    while (n--) p *= 10;
    return p;
}

}  // namespace

void addNumberExamples(Examples& examples) {
    examples["trigonometria"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"d", c.tr("Distância ao prédio (m)"), "30"}, {"g", c.tr("Ângulo de elevação (graus)"), "40"}};
        },
        [](const Ctx& c) { return Values{{"d", num(c.rint(10, 80))}, {"g", num(c.pick({25, 30, 35, 40, 45, 50, 60}))}}; },
        [](const Ctx& c, const Input& in) {
            const double d = in.number("d"), g = in.number("g");
            if (d <= 0 || g <= 0 || g >= 90) complain(c.tr("Usa uma distância positiva e um ângulo entre 0° e 90°."));
            const double h = d * std::tan(g * pi / 180);
            Sketch s{{}, {{0, 0}, {d, h}}};
            s.segments = {{0, 0, d, 0, 2}, {d, 0, d, h, 0}, {0, 0, d, h, 1}};
            fit(s, 0, d, 0, h);
            return Resolution{{c.tr("Estás a ⟨0⟩ m de um prédio e vês o topo num ângulo de ⟨1⟩° (medido ao nível do chão).", {c.lang.fmt(d), c.lang.fmt(g)}),
                               c.tr("O oposto é a altura $h$ e o adjacente é a distância: $\\tan ⟨0⟩^\\circ=\\dfrac{h}{⟨1⟩}$.", {c.T(g), c.T(d)}),
                               c.tr("$h=⟨0⟩\\cdot\\tan ⟨1⟩^\\circ\\approx ⟨2⟩$ m.", {c.T(d), c.T(g), c.lang.T(h, 2)}),
                               c.tr("Hipotenusa (linha de visão): $\\sqrt{⟨0⟩^2+h^2}\\approx ⟨1⟩$ m.", {c.T(d), c.lang.T(std::hypot(d, h), 2)})},
                              s};
        }};

    examples["dizimas"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"i", c.tr("Parte inteira"), "1"}, {"a", c.tr("Anteperíodo (pode ficar vazio)"), "2"}, {"r", c.tr("Período"), "45"}};
        },
        [](const Ctx& c) {
            return Values{{"i", num(c.rint(0, 3))}, {"a", c.rint(0, 2) ? "" : num(c.rint(0, 9))}, {"r", num(c.rint(1, 98))}};
        },
        [](const Ctx& c, const Input& in) {
            std::string i = digits(c, in, "i");
            const std::string a = digits(c, in, "a"), r = digits(c, in, "r");
            if (i.empty()) i = "0";
            if (i.size() + a.size() + r.size() > 17) complain(c.L("São demasiados algarismos.", "Too many digits.", "Son demasiadas cifras."));
            const long long whole = toInt(i + a + r), before = toInt(i + a);
            const long long n = r.empty() ? before : whole - before;
            const long long d = r.empty() ? power10(a.size()) : (power10(r.size()) - 1) * power10(a.size());
            const long long g = std::max(std::gcd(n, d), 1LL);
            const std::string x = i + (a.empty() && r.empty() ? "" : c.lang.code == "en" ? "." : "{,}") + a + (r.empty() ? "" : "\\overline{" + r + "}");
            Resolution out{{c.tr("Seja $x=⟨0⟩$.", {x})}};
            if (!r.empty()) {
                out.steps.push_back(c.tr("Multiplicamos para pôr a vírgula depois do 1.º período: $10^{⟨0⟩}x=⟨1⟩{,}\\overline{⟨2⟩}$.",
                                         {num(int(a.size() + r.size())), num(whole), r}));
                out.steps.push_back(a.empty() ? c.tr("Temos também $x=⟨0⟩$.", {x})
                                              : c.tr("E para a pôr antes do período: $10^{⟨0⟩}x=⟨1⟩{,}\\overline{⟨2⟩}$.", {num(int(a.size())), num(before), r}));
                out.steps.push_back(c.tr("Ao subtrair, a parte repetida desaparece: $⟨0⟩\\,x=⟨1⟩$.", {num(d), num(n)}));
            } else {
                out.steps.push_back(c.tr("Não há período, por isso basta dividir por uma potência de 10: $x=\\dfrac{⟨0⟩}{⟨1⟩}$.", {num(n), num(d)}));
            }
            out.steps.push_back(c.tr("Simplificando: $x=\\dfrac{⟨0⟩}{⟨1⟩}$.", {num(n / g), num(d / g)}));
            return out;
        }};

    examples["pi"] = {
        [](const Ctx& c) { return std::vector<Field>{{"r", c.tr("Raio do círculo"), "5"}}; },
        [](const Ctx& c) { return Values{{"r", num(c.rint(1, 20))}}; },
        [](const Ctx& c, const Input& in) {
            const double r = in.number("r");
            if (r <= 0) complain(c.tr("O raio tem de ser positivo."));
            return Resolution{{c.tr("Círculo de raio $r=⟨0⟩$.", {c.T(r)}),
                               c.tr("Perímetro: $P=2\\pi r=⟨0⟩\\pi\\approx ⟨1⟩$.", {c.T(2 * r), c.lang.T(2 * pi * r, 2)}),
                               c.tr("Área: $A=\\pi r^2=⟨0⟩\\pi\\approx ⟨1⟩$.", {c.T(r * r), c.lang.T(pi * r * r, 2)}),
                               c.tr("Volume da esfera com o mesmo raio: $\\frac43\\pi r^3\\approx ⟨0⟩$.", {c.lang.T(4.0 / 3 * pi * r * r * r, 2)})}};
        }};

    examples["e"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"c", c.tr("Capital (€)"), "1000"}, {"r", c.tr("Taxa anual (%)"), "5"}, {"t", c.tr("Anos"), "10"}};
        },
        [](const Ctx& c) { return Values{{"c", num(c.pick({500, 1000, 5000}))}, {"r", num(c.rint(2, 10))}, {"t", num(c.rint(2, 20))}}; },
        [](const Ctx& c, const Input& in) {
            const double k = in.number("c"), r = in.number("r"), t = in.number("t"), i = r / 100;
            return Resolution{{c.tr("Capital ⟨0⟩ €, taxa ⟨1⟩ % ao ano, durante ⟨2⟩ anos.", {c.lang.fmt(k), c.lang.fmt(r), c.lang.fmt(t)}),
                               c.tr("Juros anuais: $C(1+r)^t\\approx ⟨0⟩$ €.", {c.lang.T(k * std::pow(1 + i, t), 2)}),
                               c.tr("Juros mensais: $C\\left(1+\\frac{r}{12}\\right)^{12t}\\approx ⟨0⟩$ €.", {c.lang.T(k * std::pow(1 + i / 12, 12 * t), 2)}),
                               c.tr("Juros contínuos: $C\\,e^{rt}\\approx ⟨0⟩$ €. É o limite quando se capitaliza cada vez mais vezes.", {c.lang.T(k * std::exp(i * t), 2)})}};
        }};

    examples["complexos"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"a", "z: real", "2"}, {"b", c.tr("z: imaginária"), "3"}, {"c", "w: real", "1"}, {"d", c.tr("w: imaginária"), "-1"}};
        },
        [](const Ctx& c) { return Values{{"a", num(c.rint(-5, 5))}, {"b", num(c.rnz(-5, 5))}, {"c", num(c.rnz(-5, 5))}, {"d", num(c.rnz(-5, 5))}}; },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b"), d = in.number("c"), e = in.number("d"), den = d * d + e * e;
            const auto z = [&](double re, double im) { return c.lang.complex(re, im); };
            const auto round3 = [](double v) { return std::round(v * 1000) / 1000; };
            Sketch s{{}, {}};
            s.segments = {{0, 0, a, b, 1, true}, {0, 0, d, e, 2, true}, {0, 0, a + d, b + e, 0, true}};
            fit(s, std::min({0.0, a, d, a + d}), std::max({0.0, a, d, a + d}), std::min({0.0, b, e, b + e}), std::max({0.0, b, e, b + e}));
            return Resolution{{c.tr("$z=⟨0⟩$ e $w=⟨1⟩$.", {z(a, b), z(d, e)}), c.tr("Soma: $z+w=⟨0⟩$.", {z(a + d, b + e)}),
                               c.tr("Produto: $(⟨0⟩)(⟨1⟩)=⟨2⟩$, usando $i^2=-1$.", {z(a, b), z(d, e), z(a * d - b * e, a * e + b * d)}),
                               den != 0 ? c.tr("Quociente: multiplicamos em cima e em baixo pelo conjugado $\\bar w=⟨0⟩$: $\\dfrac{z}{w}\\approx ⟨1⟩$.",
                                               {z(d, -e), z(round3((a * d + b * e) / den), round3((b * d - a * e) / den))})
                                        : c.tr("Não se pode dividir por zero."),
                               c.tr("Módulo de $z$: $\\sqrt{⟨0⟩^2+⟨1⟩^2}\\approx ⟨2⟩$.", {c.P(a), c.P(b), c.T(std::hypot(a, b))})},
                              s};
        }};

    examples["limites"] = {
        [](const Ctx& c) { return std::vector<Field>{{"f", c.tr("Função f(x)"), "(x^2-9)/(x-3)", true}, {"a", c.tr("x tende para"), "3"}}; },
        [](const Ctx& c) {
            const int a = c.rnz(-4, 4);
            return Values{{"f", "(x^2-" + num(a * a) + ")/(x-(" + num(a) + "))"}, {"a", num(a)}};
        },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a");
            std::optional<Expression> expression;
            try {
                expression = Expression::parse(in.text("f"));
                expression->evaluate({{"x", a}});
            } catch (const std::exception&) {
                complain(c.L("Não consigo ler a função. Exemplo: (x^2-9)/(x-3)", "I cannot read the function. Example: (x^2-9)/(x-3)",
                             "No consigo leer la función. Ejemplo: (x^2-9)/(x-3)"));
            }
            const Fn g = [expression](double x) { return expression->evaluate({{"x", x}}); };
            std::vector<std::vector<std::string>> rows;
            for (double h : {.1, .01, .001, .0001})
                rows.push_back({c.lang.fmt(a - h, 4), c.lang.fmt(g(a - h), 5), c.lang.fmt(a + h, 4), c.lang.fmt(g(a + h), 5)});
            const double l = g(a - 1e-6), r = g(a + 1e-6);
            const bool same = std::isfinite(l) && std::isfinite(r) && std::fabs(l - r) < 1e-3 * (1 + std::fabs(l)) && std::fabs(l) < 1e4;
            Sketch s{{g}, {}};
            s.cx = a;
            if (same) s.points = {{a, (l + r) / 2}}, s.cy = (l + r) / 2;
            return Resolution{{c.tr("Aproximamo-nos de $x=⟨0⟩$ pelos dois lados.", {c.T(a)}),
                               table({c.L("x (esq.)", "x (left)", "x (izq.)"), "f(x)", c.L("x (dir.)", "x (right)", "x (der.)"), "f(x)"}, rows),
                               same ? c.tr("Os dois lados aproximam-se do mesmo valor: a estimativa numérica do limite é $⟨0⟩$.", {c.T((l + r) / 2)})
                                    : c.tr("Os dois lados não se aproximam de um mesmo número finito, por isso o limite não parece existir (ou é infinito).")},
                              s};
        }};

    examples["derivadas"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"a", c.tr("a (de ax³)"), "1"}, {"b", c.tr("b (de bx²)"), "-3"}, {"c", c.tr("c (de cx)"), "0"}, {"d", "d", "2"},
                                      {"x", c.tr("Ponto x"), "1"}};
        },
        [](const Ctx& c) {
            return Values{{"a", num(c.rint(-2, 2))}, {"b", num(c.rnz(-4, 4))}, {"c", num(c.rint(-5, 5))}, {"d", num(c.rint(-5, 5))}, {"x", num(c.rint(-3, 3))}};
        },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b"), k = in.number("c"), d = in.number("d"), x = in.number("x");
            const Fn f = [a, b, k, d](double t) { return ((a * t + b) * t + k) * t + d; };
            const Fn df = [a, b, k](double t) { return (3 * a * t + 2 * b) * t + k; };
            const double m = df(x), y = f(x);
            Sketch s{{f, [y, m, x](double t) { return y + m * (t - x); }, df}, {{x, y}}};
            s.cx = x;
            s.cy = y / 2;
            return Resolution{{c.tr("$f(x)=⟨0⟩$.", {c.poly({a, b, k, d})}),
                               c.tr("Derivamos termo a termo com $(x^n)'=n x^{n-1}$: $f'(x)=⟨0⟩$.", {c.poly({3 * a, 2 * b, k})}),
                               c.tr("No ponto $x=⟨0⟩$: $f'(⟨1⟩)=⟨2⟩$.", {c.T(x), c.T(x), c.T(m)}),
                               c.tr("Reta tangente: $y=⟨0⟩(x ⟨1⟩) ⟨2⟩$.", {c.T(m), c.S(-x), c.S(y)})},
                              s};
        }};

    examples["integrais"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"n", c.tr("Expoente n (de k·xⁿ)"), "2"}, {"k", c.tr("Coeficiente k"), "3"}, {"a", c.tr("De a"), "0"}, {"b", c.tr("Até b"), "2"}};
        },
        [](const Ctx& c) { return Values{{"n", num(c.rint(1, 3))}, {"k", num(c.rint(1, 6))}, {"a", num(c.rint(-2, 0))}, {"b", num(c.rint(1, 3))}}; },
        [](const Ctx& c, const Input& in) {
            const double n = in.number("n"), k = in.number("k"), a = in.number("a"), b = in.number("b");
            if (n != std::floor(n) || n < 0 || n > 6) complain(c.tr("Usa um expoente inteiro entre 0 e 6."));
            const Fn f = [n, k](double x) { return k * std::pow(x, n); };
            const Fn F = [n, k](double x) { return k * std::pow(x, n + 1) / (n + 1); };
            std::vector<double> cs(static_cast<int>(n) + 1, 0);
            cs[0] = k;
            Sketch s{{f}, {}};
            const double width = (b - a) / 40;
            double top = 0, bottom = 0;
            for (int i = 0; i < 40; ++i) {
                const double x = a + (i + .5) * width, y = f(x);
                top = std::max(top, y);
                bottom = std::min(bottom, y);
                s.segments.push_back({x, 0, x, y, 1, false, false, width});
            }
            const double side = std::max(std::fabs(b - a) * .25, .5);
            fitFree(s, std::min(a, b) - side, std::max(a, b) + side, bottom, std::max(top, 1.0));
            return Resolution{{c.tr("Calculamos $\\int_{⟨0⟩}^{⟨1⟩} ⟨2⟩\\,dx$.", {c.T(a), c.T(b), n != 0 ? c.poly(cs) : c.T(k)}),
                               c.tr("Primitiva: $F(x)=\\dfrac{⟨0⟩\\,x^{⟨1⟩}}{⟨2⟩}$.", {c.T(k), c.T(n + 1), c.T(n + 1)}),
                               c.tr("$F(⟨0⟩)=⟨1⟩$ e $F(⟨2⟩)=⟨3⟩$.", {c.T(b), c.T(F(b)), c.T(a), c.T(F(a))}),
                               c.tr("Resultado: $F(b)-F(a)=⟨0⟩$.", {c.T(F(b) - F(a))})},
                              s};
        }};
}

}  // namespace ml::detail
