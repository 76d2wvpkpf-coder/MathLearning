// Perguntas de trigonometria, números especiais e cálculo (as de web/temas.js).
#include <numeric>

#include "common.h"

namespace ml::detail {

void addNumbers(Bank& bank) {
    bank["trigonometria"] = {
        [](const Ctx& c) {
            // ângulos notáveis: graus, seno, cosseno
            static const char* special[][3] = {{"30", "\\frac12", "\\frac{\\sqrt3}{2}"},
                                               {"45", "\\frac{\\sqrt2}{2}", "\\frac{\\sqrt2}{2}"},
                                               {"60", "\\frac{\\sqrt3}{2}", "\\frac12"}};
            const auto& r = special[c.rint(0, 2)];
            const bool sine = c.rint(0, 1) == 0;
            std::vector<std::string> wrong{"$\\frac12$", "$\\frac{\\sqrt3}{2}$", "$\\frac{\\sqrt2}{2}$", "$1$", "$\\sqrt3$"};
            std::shuffle(wrong.begin(), wrong.end(), c.random);
            return c.Q(c.tr("Quanto é $⟨0⟩ ⟨1⟩^\\circ$?", {sine ? "\\sin" : "\\cos", r[0]}), std::string("$") + r[sine ? 1 : 2] + "$",
                       wrong, c.tr("Vê a tabela dos ângulos notáveis."));
        },
        [](const Ctx& c) {
            static const int triples[][3] = {{3, 4, 5}, {5, 12, 13}, {8, 15, 17}, {6, 8, 10}};
            const auto& t = triples[c.rint(0, 3)];
            return c.QN(c.tr("Um triângulo retângulo tem catetos ⟨0⟩ e ⟨1⟩. Quanto mede a hipotenusa?", {num(t[0]), num(t[1])}), t[2],
                        {double(t[0] + t[1]), double(t[2] + 2), double(t[2] - 1)},
                        "$\\sqrt{" + num(t[0]) + "^2+" + num(t[1]) + "^2}=" + num(t[2]) + "$");
        },
        [](const Ctx& c) {
            const int g = c.pick({30, 45, 60, 90, 120, 180, 270}), d = std::gcd(g, 180), n = g / d, den = 180 / d;
            const auto radians = [](int p, int q) {
                const std::string top = (p == 1 ? "" : num(p)) + "\\pi";
                return "$" + (q == 1 ? top : "\\frac{" + top + "}{" + num(q) + "}") + "$";
            };
            return c.Q(c.tr("Quanto é ⟨0⟩° em radianos?", {num(g)}), radians(n, den),
                       {radians(n, den + 1), radians(n + 1, den), radians(2 * n, den), radians(n, 2 * den)},
                       c.tr("Multiplica por $\\pi/180$."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("No círculo trigonométrico, em que quadrante o seno é positivo e o cosseno negativo?"), "2.º",
                       {"1.º", "3.º", "4.º"}, c.tr("No 2.º quadrante o ponto está à esquerda e em cima."));
        }};

    bank["dizimas"] = {
        [](const Ctx& c) {
            const std::string d = num(c.pick({1, 2, 4, 5, 7, 8}));
            const auto f = [&](const char* q) { return "$\\frac{" + d + "}{" + q + "}$"; };
            return c.Q(c.tr("Que fração é igual a $0{,}\\overline{⟨0⟩}$?", {d}), f("9"), {f("10"), f("99"), f("90")},
                       c.tr("$10x-x=⟨0⟩$, logo $9x=⟨1⟩$.", {d, d}));
        },
        [](const Ctx& c) {
            const std::string n = num(c.pick({12, 17, 23, 41, 53, 61}));
            const auto f = [&](const char* q) { return "$\\frac{" + n + "}{" + q + "}$"; };
            return c.Q(c.tr("Que fração é igual a $0{,}\\overline{⟨0⟩}$?", {n}), f("99"), {f("100"), f("9"), f("90")},
                       c.tr("Dois algarismos no período: dois noves."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Qual destas frações dá uma dízima <strong>finita</strong>?"),
                       c.pick<const char*>({"$\\frac{3}{8}$", "$\\frac{7}{20}$", "$\\frac{9}{25}$"}),
                       {"$\\frac13$", "$\\frac{2}{7}$", "$\\frac{5}{6}$", "$\\frac{4}{11}$"},
                       c.tr("O denominador só pode ter fatores 2 e 5."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Qual é o valor de $0{,}\\overline{9}$?"), c.tr("Exatamente 1"),
                       {c.tr("Um pouco menos que 1"), c.lang.fmt(0.9), c.tr("Não é um número")},
                       c.tr("Se $x=0{,}\\overline9$, então $10x-x=9$, logo $x=1$."));
        }};

    bank["pi"] = {
        [](const Ctx& c) {
            const int r = c.rint(2, 9);
            const auto p = [](int k) { return "$" + num(k) + "\\pi$"; };
            return c.Q(c.tr("Qual é o perímetro de um círculo de raio ⟨0⟩?", {num(r)}), p(2 * r), {p(r), p(r * r), p(4 * r)},
                       "$P=2\\pi r$");
        },
        [](const Ctx& c) {
            const int r = c.rint(3, 9);
            const auto p = [](int k) { return "$" + num(k) + "\\pi$"; };
            return c.Q(c.tr("Qual é a área de um círculo de raio ⟨0⟩?", {num(r)}), p(r * r), {p(2 * r), p(r), p(4 * r * r)},
                       "$A=\\pi r^2$");
        },
        [](const Ctx& c) {
            return c.Q(c.tr("$\\pi$ é um número…"), c.tr("irracional"),
                       {c.tr("inteiro"), c.tr("racional, igual a 22/7"), c.tr("com dízima periódica")},
                       c.tr("A dízima de π nunca acaba nem se repete."));
        }};

    bank["e"] = {
        [](const Ctx& c) {
            return c.Q(c.tr("Qual é a derivada de $e^x$?"), "$e^x$", {"$x\\,e^{x-1}$", "$\\ln x$", "$1$"},
                       c.tr("É a propriedade que torna $e$ tão especial."));
        },
        [](const Ctx& c) {
            const int k = c.rint(2, 9);
            return c.QN(c.tr("Quanto é $\\ln(e^{⟨0⟩})$?", {num(k)}), k, {1.0, double(k * 2), double(k - 1)},
                        c.tr("O logaritmo natural desfaz a exponencial de base $e$."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Qual é o valor aproximado de $e$?"), c.lang.fmt(2.718),
                       {c.lang.fmt(3.141), c.lang.fmt(1.618), c.lang.fmt(1.414)},
                       c.tr("π ≈ 3,141, número de ouro ≈ 1,618, √2 ≈ 1,414."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Quanto é $e^0$?"), "1", {"0", "e", c.tr("Não existe")},
                       c.tr("Qualquer número diferente de zero elevado a 0 dá 1."));
        }};

    bank["complexos"] = {
        [](const Ctx& c) {
            const int k = c.rint(2, 30);
            const char* values[] = {"$1$", "$i$", "$-1$", "$-i$"};
            return c.Q(c.tr("Quanto é $i^{⟨0⟩}$?", {num(k)}), values[k % 4], {values[0], values[1], values[2], values[3]},
                       c.tr("As potências repetem-se de 4 em 4, e o resto de ⟨0⟩ a dividir por 4 é ⟨1⟩.", {num(k), num(k % 4)}));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-5, 5), b = c.rnz(-5, 5), e = c.rnz(-5, 5), d = c.rnz(-5, 5);
            const auto z = [&](int re, int im) { return "$" + c.lang.complex(re, im) + "$"; };
            return c.Q(c.tr("Quanto é $(⟨0⟩)+(⟨1⟩)$?", {c.lang.complex(a, b), c.lang.complex(e, d)}), z(a + e, b + d),
                       {z(a - e, b - d), z(a + d, b + e), z(a * e, b * d), z(a + e + 1, b + d)},
                       c.tr("Somam-se as partes reais e as imaginárias."));
        },
        [](const Ctx& c) {
            static const int triples[][3] = {{3, 4, 5}, {6, 8, 10}, {5, 12, 13}};
            const auto& t = triples[c.rint(0, 2)];
            return c.QN(c.tr("Qual é o módulo de $⟨0⟩$?", {c.lang.complex(t[0], -t[1])}), t[2],
                        {double(t[0] + t[1]), double(t[1] - t[0]), double(t[0] * t[0] + t[1] * t[1])},
                        "$\\sqrt{" + num(t[0]) + "^2+" + num(t[1]) + "^2}=" + num(t[2]) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(2, 7);
            return c.Q(c.tr("Quais são as soluções de $x^2=-⟨0⟩$?", {num(n * n)}), "$\\pm " + num(n) + "i$",
                       {"$\\pm " + num(n) + "$", "$" + num(n * n) + "i$", c.tr("Não existem, nem nos complexos")},
                       "$(" + num(n) + "i)^2=-" + num(n * n) + "$");
        }};

    bank["limites"] = {
        [](const Ctx& c) {
            const int a = c.rnz(-6, 6);
            return c.QN("$\\lim_{x\\to " + num(a) + "}\\dfrac{x^2-" + num(a * a) + "}{x " + c.S(-a) + "}$", 2 * a,
                        {0.0, double(a), double(a * a)}, c.tr("Simplifica para $x ⟨0⟩$.", {c.S(a)}));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-4, 4), b = c.rint(-5, 5), x = c.rint(-3, 3);
            return c.QN("$\\lim_{x\\to " + num(x) + "}(" + c.poly({double(a), double(b)}) + ")$", a * x + b,
                        {double(a + b), double(x), double(b)}, c.tr("Numa função contínua basta substituir."));
        },
        [](const Ctx& c) {
            return c.Q("$\\lim_{x\\to+\\infty}\\dfrac1x$", "$0$", {"$1$", "$+\\infty$", c.tr("Não existe")},
                       c.tr("Dividir 1 por números cada vez maiores dá valores cada vez mais perto de 0."));
        },
        [](const Ctx& c) {
            const int a = c.rint(2, 9), b = c.rint(2, 5);
            return c.Q("$\\lim_{x\\to+\\infty}\\dfrac{" + num(a * b) + "x+1}{" + num(b) + "x-3}$", "$" + num(a) + "$",
                       {"$0$", "$+\\infty$", "$" + num(a * b) + "$"}, c.tr("Manda o quociente dos termos de maior grau."));
        }};

    bank["derivadas"] = {
        [](const Ctx& c) {
            const int a = c.rnz(-6, 6), n = c.rint(2, 5);
            const auto term = [&](int k, int e) {
                std::vector<double> cs(e + 1, 0);
                cs[0] = k;
                return "$" + c.poly(cs) + "$";
            };
            std::vector<double> cs(n + 1, 0);
            cs[0] = a;
            return c.Q(c.tr("Qual é a derivada de $⟨0⟩$?", {c.poly(cs)}), term(a * n, n - 1),
                       {term(a, n - 1), term(a * n, n), term(a * (n - 1), n - 1), term(a * n + 1, n - 1)},
                       c.tr("O expoente passa a multiplicar e baixa uma unidade."));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-4, 4), b = c.rnz(-6, 6), x = c.rint(-3, 3);
            return c.QN(c.tr("Se $f(x)=⟨0⟩$, quanto é $f'(⟨1⟩)$?", {c.poly({double(a), double(b), 0}), num(x)}), 2 * a * x + b,
                        {double(a * x * x + b * x), double(a * x + b), double(2 * a * x)},
                        "$f'(x)=" + c.poly({double(2 * a), double(b)}) + "$");
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Qual é a derivada de $\\sin x$?"), "$\\cos x$", {"$-\\cos x$", "$-\\sin x$", "$\\tan x$"},
                       c.tr("Onde o seno está mais inclinado, o cosseno vale ±1."));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-6, 6);
            return c.QN(c.tr("Em que ponto é horizontal a tangente a $f(x)=⟨0⟩$?", {c.poly({1, double(-2 * a), 1})}), a,
                        {double(-a), double(2 * a), 0.0}, "$f'(x)=" + c.poly({2, double(-2 * a)}) + "=0$");
        },
        [](const Ctx& c) {
            const std::string k = num(c.rint(2, 7));
            return c.Q(c.tr("Qual é a derivada de $\\sin(⟨0⟩x)$?", {k}), "$" + k + "\\cos(" + k + "x)$",
                       {"$\\cos(" + k + "x)$", "$-" + k + "\\cos(" + k + "x)$", "$" + k + "\\sin(x)$"},
                       c.tr("Regra da cadeia: multiplica pela derivada do que está dentro."));
        }};

    bank["integrais"] = {
        [](const Ctx& c) {
            const int n = c.rint(2, 5);
            const std::string up = num(n + 1);
            return c.Q(c.tr("Qual é uma primitiva de $x^{⟨0⟩}$?", {num(n)}), "$\\frac{x^{" + up + "}}{" + up + "}$",
                       {"$" + num(n) + "x^{" + num(n - 1) + "}$", "$x^{" + up + "}$", "$\\frac{x^{" + up + "}}{" + num(n) + "}$"},
                       c.tr("Sobe o expoente e divide pelo novo expoente."));
        },
        [](const Ctx& c) {
            const int b = c.rint(2, 6);
            return c.QN("$\\int_0^{" + num(b) + "} 2x\\,dx$", b * b, {double(2 * b), b * b / 2.0, double(2 * b * b)},
                        "$[x^2]_0^{" + num(b) + "}=" + num(b * b) + "$");
        },
        [](const Ctx& c) {
            const int k = c.rint(2, 8), a = c.rint(0, 3), b = a + c.rint(2, 5);
            return c.QN("$\\int_{" + num(a) + "}^{" + num(b) + "} " + num(k) + "\\,dx$", k * (b - a),
                        {double(k * b), double(k), double(b - a)}, c.tr("É a área de um retângulo."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Quanto é $\\int_{-2}^{2} x^3\\,dx$?"), "$0$", {"$8$", "$4$", "$16$"},
                       c.tr("As áreas positiva e negativa são iguais e cancelam-se."), Sketch{{[](double x) { return x * x * x; }}, {}, 14});
        }};
}

}  // namespace ml::detail
