// Exemplos resolvidos dos temas de funções (os de web/funcoes.js).
#include "common.h"
#include "ml/expr.h"

namespace ml::detail {
namespace {

using Fn = std::function<double(double)>;

bool isZero(double v) { return std::fabs(v) < 1e-7; }

double value(const std::vector<double>& cs, double x) {
    double s = 0;
    for (double c : cs) s = s * x + c;
    return s;
}

struct Division {
    std::vector<double> products, sums, quotient;
    double remainder;
};

Division ruffini(const std::vector<double>& cs, double k) {
    Division d{{}, {cs[0]}, {}, 0};
    for (std::size_t i = 1; i < cs.size(); ++i) {
        d.products.push_back(d.sums[i - 1] * k);
        d.sums.push_back(cs[i] + d.products[i - 1]);
    }
    d.quotient.assign(d.sums.begin(), d.sums.end() - 1);
    d.remainder = d.sums.back();
    return d;
}

/// Raízes racionais p/q (coeficientes inteiros), com multiplicidade, e o que sobra por fatorizar.
std::pair<std::vector<std::pair<int, int>>, std::vector<double>> factorise(const std::vector<double>& cs) {
    std::vector<double> rest = cs;
    std::vector<std::pair<int, int>> roots;
    for (double c : cs)
        if (c != std::floor(c) || std::fabs(c) > 1e6) return {roots, rest};
    const auto divisors = [](int n) {
        std::vector<int> out;
        for (int d = 1; d <= std::min(std::abs(n), 1000); ++d)
            if (n % d == 0) out.push_back(d);
        return out;
    };
    while (rest.size() > 1) {
        const double last = rest.back();
        std::pair<int, int> found{0, 0};
        if (isZero(last)) found = {0, 1};
        else
            for (int p : divisors(static_cast<int>(std::lround(last)))) {
                for (int q : divisors(static_cast<int>(cs[0]))) {
                    for (int s : {p, -p})
                        if (isZero(value(rest, double(s) / q))) {
                            found = {s, q};
                            break;
                        }
                    if (found.second) break;
                }
                if (found.second) break;
            }
        if (!found.second) break;
        roots.push_back(found);
        rest = ruffini(rest, double(found.first) / found.second).quotient;
    }
    return {roots, rest};
}

std::vector<double> realZeros(const std::vector<double>& cs) {
    std::vector<double> out;
    const auto add = [&](double z) {
        if (std::none_of(out.begin(), out.end(), [&](double o) { return std::fabs(o - z) < .05; })) out.push_back(z);
    };
    for (const auto& [p, q] : factorise(cs).first) add(double(p) / q);
    for (int k = -2000; k <= 2000; ++k) {
        const double x = k / 100.0, a = value(cs, x), b = value(cs, x + .01);
        if (std::fabs(a) < 1e-9) add(x);
        else if (a * b < 0) {
            double l = x, r = x + .01;
            for (int n = 0; n < 40; ++n) {
                const double m = (l + r) / 2;
                if (value(cs, l) * value(cs, m) <= 0) r = m;
                else l = m;
            }
            add((l + r) / 2);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

Sketch graphOf(Fn f, std::vector<std::pair<double, double>> points = {}, double span = 14) { return {{std::move(f)}, std::move(points), span}; }

}  // namespace

void addFunctionExamples(Examples& examples) {
    examples["funcao"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"f", c.tr("Regra f(x)"), "x^2 - 3x + 1", true}, {"x", c.tr("Valor de x"), "4"}};
        },
        [](const Ctx& c) {
            return Values{{"f", c.pick<const char*>({"2x+5", "x^2-4", "3x^2-2x", "|x-3|+1", "10/(x+1)"})}, {"x", num(c.rint(1, 6))}};
        },
        [](const Ctx& c, const Input& in) {
            const std::string rule = in.text("f");
            const double x = in.number("x");
            std::optional<Expression> f;
            try {
                f = Expression::parse(rule);
                f->evaluate({{"x", x}});
            } catch (const std::exception&) {
                complain(c.L("Não consigo ler a regra. Exemplo: x^2 - 3x + 1", "I cannot read the rule. Example: x^2 - 3x + 1",
                             "No consigo leer la regla. Ejemplo: x^2 - 3x + 1"));
            }
            const Fn g = [f](double t) { return f->evaluate({{"x", t}}); };
            const double y = g(x);
            std::string shown = rule;
            shown.erase(std::remove_if(shown.begin(), shown.end(), [](char ch) { return ch == '<' || ch == '>' || ch == '&' || ch == '$'; }), shown.end());
            const bool ok = std::isfinite(y);
            return Resolution{{c.tr("Regra: <code>f(x) = ⟨0⟩</code>.", {shown}), c.tr("Substituímos cada $x$ por $⟨0⟩$.", {c.P(x)}),
                               ok ? c.tr("Calculamos: $f(⟨0⟩) = ⟨1⟩$.", {c.T(x), c.T(y)})
                                  : c.tr("Para $x=⟨0⟩$ a regra não dá um número real, logo ⟨1⟩ não pertence ao domínio.", {c.T(x), c.lang.fmt(x)}),
                               ok ? c.tr("No gráfico é o ponto $(⟨0⟩;\\,⟨1⟩)$.", {c.T(x), c.T(y)}) : c.tr("No gráfico não há nenhum ponto nessa vertical.")},
                              graphOf(g, ok ? std::vector<std::pair<double, double>>{{x, y}} : std::vector<std::pair<double, double>>{})};
        }};

    examples["grau1"] = {
        [](const Ctx&) { return std::vector<Field>{{"a", "a", "2"}, {"b", "b", "-6"}}; },
        [](const Ctx& c) { return Values{{"a", num(c.rnz(-5, 5))}, {"b", num(c.rint(-9, 9))}}; },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b");
            if (a == 0)
                return Resolution{{c.tr("Com $a=0$ temos $f(x)=⟨0⟩$: uma reta horizontal (função constante).", {c.T(b)})},
                                  graphOf([b](double) { return b; })};
            const std::string p = c.poly({a, b});
            Sketch g = graphOf([a, b](double x) { return a * x + b; }, {{0, b}, {-b / a, 0}});
            fit(g, std::min(0.0, -b / a), std::max(0.0, -b / a), std::min(0.0, b), std::max(0.0, b));
            return Resolution{{c.tr("Função: $f(x)=⟨0⟩$, com $a=⟨1⟩$ e $b=⟨2⟩$.", {p, c.T(a), c.T(b)}),
                               c.tr("Como $a ⟨0⟩ 0$, a função é <strong>⟨1⟩</strong>.",
                                    {a > 0 ? "\\gt" : "\\lt", a > 0 ? c.tr("crescente") : c.tr("decrescente")}),
                               c.tr("Corta o eixo $y$: $f(0)=⟨0⟩$.", {c.T(b)}),
                               c.tr("Zero: $⟨0⟩=0 \\iff x=⟨1⟩$.", {p, c.T(-b / a)}),
                               c.tr("Outro ponto para desenhar: $f(1)=⟨0⟩$. Une os pontos com uma reta.", {c.T(a + b)})},
                              g};
        }};

    examples["grau2"] = {
        [](const Ctx&) { return std::vector<Field>{{"a", "a", "1"}, {"b", "b", "-5"}, {"c", "c", "6"}}; },
        [](const Ctx& c) {
            const int r = c.rint(-5, 5), s = c.rint(-5, 5), a = c.pick({1, 1, -1, 2});
            return Values{{"a", num(a)}, {"b", num(-a * (r + s))}, {"c", num(a * r * s)}};
        },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b"), k = in.number("c");
            if (a == 0) complain(c.tr("Numa função do 2.º grau, a não pode ser 0."));
            const double D = b * b - 4 * a * k, xv = -b / (2 * a);
            const Fn f = [a, b, k](double x) { return a * x * x + b * x + k; };
            Resolution r{{c.tr("Função: $f(x)=⟨0⟩$. A parábola abre para <strong>⟨1⟩</strong>.", {c.poly({a, b, k}), a > 0 ? c.tr("cima") : c.tr("baixo")}),
                          c.tr("Discriminante: $\\Delta=⟨0⟩^2-4\\cdot⟨1⟩\\cdot⟨2⟩=⟨3⟩$.", {c.P(b), c.P(a), c.P(k), c.T(D)})}};
            Sketch g = graphOf(f, {{xv, f(xv)}});
            double x0 = xv - 3, x1 = xv + 3;
            if (D < 0) {
                const double root = std::sqrt(-D), im = root / (2 * std::fabs(a));
                const std::string eq = std::fabs(root - std::round(root)) < 1e-9 ? "=" : "\\approx ";
                r.steps.push_back(c.tr("Como $\\Delta\\lt0$, <strong>não há zeros reais</strong>: a parábola não toca no eixo $x$ e a função é sempre <strong>⟨0⟩</strong>.",
                                       {a > 0 ? c.tr("positiva") : c.tr("negativa")}));
                r.steps.push_back(c.tr("Nos números complexos: $\\sqrt{⟨0⟩}=\\sqrt{⟨1⟩}\\cdot\\sqrt{-1}⟨2⟩⟨3⟩\\,i$.", {c.T(D), c.T(-D), eq, c.T(root)}));
                r.steps.push_back(c.tr("Fórmula resolvente: $x=\\dfrac{⟨0⟩\\pm i\\sqrt{⟨1⟩}}{⟨2⟩}$.", {c.T(-b), c.T(-D), c.T(2 * a)}));
                r.steps.push_back(c.tr("As duas raízes são conjugadas: $x_1⟨0⟩⟨1⟩+⟨2⟩\\,i$ e $x_2⟨3⟩⟨4⟩-⟨5⟩\\,i$.", {eq, c.T(xv), c.T(im), eq, c.T(xv), c.T(im)}));
                r.steps.push_back(c.tr("Confirmação: a soma é $-\\dfrac{b}{a}=⟨0⟩$ e o produto é $\\dfrac{c}{a}=⟨1⟩$.", {c.T(-b / a), c.T(k / a)}));
            } else {
                const double r1 = (-b - std::sqrt(D)) / (2 * a), r2 = (-b + std::sqrt(D)) / (2 * a);
                r.steps.push_back(c.tr("Fórmula resolvente: $x=\\dfrac{⟨0⟩\\pm\\sqrt{⟨1⟩}}{⟨2⟩}$, logo $x_1=⟨3⟩$ e $x_2=⟨4⟩$.", {c.T(-b), c.T(D), c.T(2 * a), c.T(r1), c.T(r2)}));
                g.points.push_back({r1, 0});
                g.points.push_back({r2, 0});
                x0 = std::min(r1, r2);
                x1 = std::max(r1, r2);
            }
            r.steps.push_back(c.tr("Vértice: $x_v=-\\dfrac{b}{2a}=⟨0⟩$ e $y_v=f(x_v)=⟨1⟩$.", {c.T(xv), c.T(f(xv))}));
            r.steps.push_back(c.tr("Corta o eixo $y$ em $(0;\\,⟨0⟩)$.", {c.T(k)}));
            fit(g, std::min(x0, xv) - 1, std::max(x1, xv) + 1, std::max(-12.0, std::min(0.0, f(xv))), std::min(12.0, std::max(0.0, f(xv))));
            r.graph = g;
            return r;
        },
        [](const Ctx& c) {
            return std::vector<Preset>{{c.tr("Caso Δ < 0"), {{"a", "1"}, {"b", "-2"}, {"c", "5"}}}, {c.tr("Caso Δ = 0"), {{"a", "1"}, {"b", "-4"}, {"c", "4"}}}};
        }};

    examples["grau3"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"r", c.L("1.º zero", "1st zero", "1.er cero"), "-2"}, {"s", c.L("2.º zero", "2nd zero", "2.º cero"), "1"},
                                      {"t", c.L("3.º zero", "3rd zero", "3.er cero"), "3"}};
        },
        [](const Ctx& c) { return Values{{"r", num(c.rint(-4, -1))}, {"s", num(c.rint(0, 2))}, {"t", num(c.rint(3, 4))}}; },
        [](const Ctx& c, const Input& in) {
            const double r = in.number("r"), s = in.number("s"), t = in.number("t");
            const double b = -(r + s + t), k = r * s + r * t + s * t, d = -r * s * t;
            Sketch g = graphOf([r, s, t](double x) { return (x - r) * (x - s) * (x - t); }, {{r, 0}, {s, 0}, {t, 0}});
            g.cx = (r + s + t) / 3;
            g.span = std::max((std::max({r, s, t}) - std::min({r, s, t})) * 1.6, 8.0);
            return Resolution{{c.tr("Construímos uma cúbica a partir dos zeros: $f(x)=(x ⟨0⟩)(x ⟨1⟩)(x ⟨2⟩)$.", {c.S(-r), c.S(-s), c.S(-t)}),
                               c.tr("Um produto é zero quando um dos fatores é zero, logo os zeros são $⟨0⟩$, $⟨1⟩$ e $⟨2⟩$.", {c.T(r), c.T(s), c.T(t)}),
                               c.tr("Desenvolvendo: $f(x)=⟨0⟩$.", {c.poly({1, b, k, d})}), c.tr("Corta o eixo $y$ em $f(0)=⟨0⟩$.", {c.T(d)}),
                               c.tr("Como o coeficiente de $x^3$ é positivo, vem de $-\\infty$ e vai para $+\\infty$.")},
                              g};
        }};

    examples["polinomios"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"a", "x⁴", "0"}, {"b", "x³", "1"}, {"c", "x²", "-2"}, {"d", "x", "-5"}, {"e", c.tr("termo indep."), "6"},
                                      {"k", c.tr("dividir por x − k, k ="), "1"}};
        },
        [](const Ctx& c) {
            const int r0 = c.rint(-3, -1), r1 = c.rint(1, 2), r2 = c.rint(3, 4), k = c.pick({r0, r1, r2, c.rnz(-3, 3)});
            return Values{{"a", "0"}, {"b", "1"}, {"c", num(-(r0 + r1 + r2))}, {"d", num(r0 * r1 + r0 * r2 + r1 * r2)}, {"e", num(-r0 * r1 * r2)}, {"k", num(k)}};
        },
        [](const Ctx& c, const Input& in) {
            std::vector<double> cs{in.number("a"), in.number("b"), in.number("c"), in.number("d"), in.number("e")};
            const double k = in.number("k");
            while (cs.size() > 1 && cs.front() == 0) cs.erase(cs.begin());
            const int n = static_cast<int>(cs.size()) - 1;
            if (!n) complain(c.tr("Escreve pelo menos um coeficiente de x diferente de 0."));
            const Division d = ruffini(cs, k);
            std::vector<std::string> top{""}, middle{c.lang.fmt(k), ""}, bottom{""};
            for (double v : cs) top.push_back(c.lang.fmt(v));
            for (double v : d.products) middle.push_back(c.lang.fmt(v));
            for (double v : d.sums) bottom.push_back(c.lang.fmt(v));
            bottom.back() = "<strong>" + bottom.back() + "</strong>";
            Resolution r{{c.tr("Polinómio: $P(x)=⟨0⟩$, de grau $⟨1⟩$.", {c.poly(cs), num(n)}),
                          c.tr("Regra de Ruffini para dividir por $x ⟨0⟩$:⟨1⟩", {c.S(-k), table(top, {middle, bottom})}),
                          c.tr("Quociente $Q(x)=⟨0⟩$ e resto $R=⟨1⟩$, ou seja: $P(x)=(x ⟨2⟩)(⟨3⟩) ⟨4⟩$.",
                               {c.poly(d.quotient), c.T(d.remainder), c.S(-k), c.poly(d.quotient), c.S(d.remainder)}),
                          isZero(d.remainder) ? c.tr("Como o resto é 0, $x ⟨0⟩$ é um <strong>fator</strong> e $⟨1⟩$ é um zero.", {c.S(-k), c.T(k)})
                                              : c.tr("Pelo teorema do resto, $P(⟨0⟩)=⟨1⟩$. Não é 0, logo $⟨2⟩$ não é um zero.", {c.T(k), c.T(d.remainder), c.T(k)})}};
            const auto [roots, rest] = factorise(cs);
            if (!roots.empty()) {
                std::vector<std::pair<std::string, int>> factors;
                for (const auto& [p, q] : roots) {
                    const std::string name = p == 0 ? "x" : "\\left(x " + std::string(double(p) / q < 0 ? "+" : "-") + " " + c.lang.frac(std::abs(p), std::abs(q)) + "\\right)";
                    const auto found = std::find_if(factors.begin(), factors.end(), [&](const auto& f) { return f.first == name; });
                    if (found == factors.end()) factors.push_back({name, 1});
                    else ++found->second;
                }
                std::string product = rest.size() == 1 ? (rest[0] == 1 ? "" : rest[0] == -1 ? "-" : c.T(rest[0])) : "";
                for (const auto& [name, times] : factors) product += times > 1 ? name + "^{" + num(times) + "}" : name;
                if (rest.size() > 1) product += "\\left(" + c.poly(rest) + "\\right)";
                r.steps.push_back(c.tr("Fatorização: $P(x)=⟨0⟩$.", {product}));
            }
            const std::vector<double> zeros = realZeros(cs);
            std::string shown;
            for (double z : zeros) shown += (shown.empty() ? "$" : ", $") + c.T(z) + "$";
            r.steps.push_back(zeros.empty() ? c.tr("Não tem zeros reais entre −20 e 20.") : c.tr("Zeros reais (entre −20 e 20): ⟨0⟩.", {shown}));
            if (rest.size() == 3 && rest[1] * rest[1] - 4 * rest[0] * rest[2] < 0)
                r.steps.push_back(c.tr("O fator $⟨0⟩$ tem $\\Delta\\lt0$: não se decompõe mais nos reais (ver a função do 2.º grau).", {c.poly(rest)}));
            Sketch g = graphOf([cs](double x) { return value(cs, x); });
            for (double z : zeros) g.points.push_back({z, 0});
            g.points.push_back({k, value(cs, k)});
            r.graph = g;
            return r;
        }};

    examples["modulo"] = {
        [](const Ctx& c) { return std::vector<Field>{{"a", "a", "1"}, {"b", "b", "-3"}, {"c", c.tr("c (lado direito)"), "5"}}; },
        [](const Ctx& c) { return Values{{"a", num(c.pick({1, 2, 3}))}, {"b", num(c.rnz(-7, 7))}, {"c", num(c.rint(1, 9))}}; },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b"), k = in.number("c");
            if (a == 0) complain(c.tr("O coeficiente a não pode ser 0."));
            const std::string p = c.poly({a, b});
            Resolution r{{c.tr("Vamos resolver a equação $|⟨0⟩|=⟨1⟩$.", {p, c.T(k)})}};
            Sketch g = graphOf([a, b](double x) { return std::fabs(a * x + b); }, {{-b / a, 0}});
            g.dashed = {[k](double) { return k; }};
            double reach = 3;
            if (k < 0) r.steps.push_back(c.tr("Um módulo nunca é negativo, por isso a equação <strong>não tem solução</strong>."));
            else {
                const double x1 = (k - b) / a, x2 = (-k - b) / a;
                r.steps.push_back(c.tr("Há dois casos: $⟨0⟩=⟨1⟩$ ou $⟨2⟩=⟨3⟩$.", {p, c.T(k), p, c.T(-k)}));
                r.steps.push_back(c.tr("1.º caso: $x=⟨0⟩$.", {c.T(x1)}));
                r.steps.push_back(c.tr("2.º caso: $x=⟨0⟩$.", {c.T(x2)}));
                r.steps.push_back(k != 0 ? c.tr("No gráfico, são os pontos onde o V cruza a reta horizontal.") : c.tr("Aqui os dois casos coincidem."));
                g.points.push_back({x1, k});
                g.points.push_back({x2, k});
                reach = std::fabs(x1 - x2) / 2 + 1;
            }
            fit(g, -b / a - reach, -b / a + reach, 0, std::max(k, 2.0));
            r.graph = g;
            return r;
        }};

    examples["exponencial"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"a", c.tr("Valor inicial"), "100"}, {"p", c.tr("Variação por período (%)"), "5"}, {"t", c.tr("Número de períodos"), "10"}};
        },
        [](const Ctx& c) { return Values{{"a", num(c.pick({100, 500, 1000, 2000}))}, {"p", num(c.pick({2, 3, 5, 10, -10, -20}))}, {"t", num(c.rint(3, 12))}}; },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), p = in.number("p"), t = in.number("t"), b = 1 + p / 100;
            if (b <= 0) complain(c.tr("A variação tem de ser maior que −100 %."));
            const Fn f = [a, b](double x) { return a * std::pow(b, x); };
            const double end = f(t);
            Sketch g = graphOf(f, {{0, a}, {t, end}});
            fitFree(g, 0, t, 0, std::max(a, end));
            Resolution r{{c.tr("Cada período multiplica por $b=1 ⟨0⟩ \\frac{⟨1⟩}{100}=⟨2⟩$.", {p < 0 ? "-" : "+", c.T(std::fabs(p)), c.lang.T(b, 4)}),
                          c.tr("Modelo: $f(t)=⟨0⟩\\cdot ⟨1⟩^{t}$.", {c.T(a), c.lang.T(b, 4)}),
                          c.tr("Depois de ⟨0⟩ períodos: $f(⟨1⟩)=⟨2⟩\\cdot ⟨3⟩^{⟨4⟩}\\approx ⟨5⟩$.",
                               {c.lang.fmt(t), c.T(t), c.T(a), c.lang.T(b, 4), c.T(t), c.lang.T(end, 2)}),
                          p != 0 ? c.tr("É ⟨0⟩ exponencial.", {p > 0 ? c.tr("crescimento") : c.tr("decaimento")})
                                 : c.tr("Sem variação, o valor fica constante.")}};
            r.graph = g;
            return r;
        }};

    examples["logaritmo"] = {
        [](const Ctx& c) { return std::vector<Field>{{"b", c.tr("Base"), "2"}, {"x", c.tr("Número"), "32"}}; },
        [](const Ctx& c) {
            const int b = c.pick({2, 3, 5, 10});
            return Values{{"b", num(b)}, {"x", num(static_cast<int>(std::lround(std::pow(b, c.rint(2, 4)))))}};
        },
        [](const Ctx& c, const Input& in) {
            const double b = in.number("b"), x = in.number("x");
            if (b <= 0 || b == 1) complain(c.tr("A base tem de ser positiva e diferente de 1."));
            if (x <= 0) complain(c.tr("Só há logaritmo de números positivos."));
            const double y = std::log(x) / std::log(b);
            const bool exact = std::fabs(y - std::round(y)) < 1e-9;
            const std::string n = c.T(std::round(y));
            Sketch g = graphOf([b](double v) { return v > 0 ? std::log(v) / std::log(b) : std::nan(""); }, {{x, y}});
            fitFree(g, 0, x, std::min(0.0, y), std::max(1.0, y));
            return Resolution{{c.tr("Queremos $\\log_{⟨0⟩} ⟨1⟩$.", {c.T(b), c.T(x)}), c.tr("Pergunta: $⟨0⟩^{?}=⟨1⟩$.", {c.T(b), c.T(x)}),
                               exact ? c.tr("Como $⟨0⟩^{⟨1⟩}=⟨2⟩$, o resultado é $⟨3⟩$.", {c.T(b), n, c.T(x), n})
                                     : c.tr("Usamos a mudança de base: $\\dfrac{\\ln ⟨0⟩}{\\ln ⟨1⟩}\\approx ⟨2⟩$.", {c.T(x), c.T(b), c.lang.T(y, 4)}),
                               c.tr("No gráfico é o ponto $(⟨0⟩;\\,⟨1⟩)$.", {c.T(x), c.T(y)})},
                              g};
        }};

    examples["raiz"] = {
        [](const Ctx& c) { return std::vector<Field>{{"a", c.tr("a (dentro: ax + b)"), "2"}, {"b", "b", "-6"}}; },
        [](const Ctx& c) { return Values{{"a", num(c.rnz(-4, 4))}, {"b", num(c.rnz(-12, 12))}}; },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b");
            if (a == 0) complain(c.tr("O coeficiente a não pode ser 0."));
            const double x0 = -b / a;
            const std::string p = c.poly({a, b});
            Sketch g = graphOf([a, b](double x) { return a * x + b >= -1e-9 ? std::sqrt(std::max(0.0, a * x + b)) : std::nan(""); }, {{x0, 0}});
            g.cx = x0 + (a > 0 ? 4 : -4);
            return Resolution{{c.tr("Domínio de $f(x)=\\sqrt{⟨0⟩}$.", {p}), c.tr("Exigimos $⟨0⟩\\ge0$.", {p}),
                               c.tr("Logo $x ⟨0⟩ ⟨1⟩$⟨2⟩.", {a > 0 ? "\\ge" : "\\le", c.T(x0), a < 0 ? c.tr(" (ao dividir por um número negativo, o sinal inverte)") : ""}),
                               c.tr("O gráfico começa em $(⟨0⟩;\\,0)$.", {c.T(x0)})},
                              g};
        }};

    examples["racional"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"a", c.tr("Numerador a"), "1"}, {"b", c.tr("Numerador b"), "4"}, {"c", c.tr("Denominador c"), "1"},
                                      {"d", c.tr("Denominador d"), "-2"}};
        },
        [](const Ctx& c) { return Values{{"a", num(c.rnz(-4, 4))}, {"b", num(c.rint(-8, 8))}, {"c", "1"}, {"d", num(c.rnz(-5, 5))}}; },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b"), k = in.number("c"), d = in.number("d");
            if (k == 0) complain(c.tr("c não pode ser 0."));
            const double h = -d / k, level = a / k;
            const Fn f = [a, b, k, d](double x) { return std::fabs(k * x + d) < 1e-9 ? std::nan("") : (a * x + b) / (k * x + d); };
            Sketch g = graphOf(f);
            g.cx = h;
            g.cy = level;
            if (std::fabs(a * d - b * k) < 1e-9)
                return Resolution{{c.tr("Numerador e denominador são proporcionais: a função é constante e igual a $⟨0⟩$, exceto em $x=⟨1⟩$.", {c.T(level), c.T(h)})}, g};
            g.dashed = {[level](double) { return level; }};
            g.segments = {{h, level - 100, h, level + 100, 3, false, true}};
            return Resolution{{c.tr("Estudamos $f(x)=\\dfrac{⟨0⟩}{⟨1⟩}$.", {c.poly({a, b}), c.poly({k, d})}),
                               c.tr("Domínio: $⟨0⟩\\neq0$, ou seja $x\\neq ⟨1⟩$ (assíntota vertical).", {c.poly({k, d}), c.T(h)}),
                               c.tr("Para $x$ muito grande, $f(x)\\to \\dfrac{a}{c}=⟨0⟩$ (assíntota horizontal).", {c.T(level)}),
                               a != 0 ? c.tr("Zero: o numerador anula-se em $x=⟨0⟩$.", {c.T(-b / a)}) : c.tr("Não tem zeros."),
                               d != 0 ? c.tr("Corta o eixo $y$ em $⟨0⟩$.", {c.T(b / d)}) : c.tr("Não corta o eixo $y$.")},
                              g};
        }};

    examples["trigfun"] = {
        [](const Ctx&) { return std::vector<Field>{{"A", "A", "3"}, {"B", "B", "2"}, {"D", "D", "1"}}; },
        [](const Ctx& c) { return Values{{"A", num(c.rnz(-4, 4))}, {"B", num(c.pick({1, 2, 3, 4}))}, {"D", num(c.rint(-3, 3))}}; },
        [](const Ctx& c, const Input& in) {
            const double A = in.number("A"), B = in.number("B"), D = in.number("D");
            if (B == 0) complain(c.tr("B não pode ser 0."));
            Sketch g = graphOf([A, B, D](double x) { return A * std::sin(B * x) + D; }, {}, 4 * pi);
            g.dashed = {[D](double) { return D; }};
            return Resolution{{c.tr("Estudamos $f(x)=⟨0⟩\\sin(⟨1⟩) ⟨2⟩$.", {c.T(A), c.poly({B, 0}), c.S(D)}),
                               c.tr("Amplitude: $|A|=⟨0⟩$.", {c.T(std::fabs(A))}),
                               c.tr("Período: $\\dfrac{2\\pi}{|B|}\\approx ⟨0⟩$.", {c.T(2 * pi / std::fabs(B))}),
                               c.tr("Máximo: $D+|A|=⟨0⟩$. Mínimo: $D-|A|=⟨1⟩$.", {c.T(D + std::fabs(A)), c.T(D - std::fabs(A))})},
                              g};
        }};
}

}  // namespace ml::detail
