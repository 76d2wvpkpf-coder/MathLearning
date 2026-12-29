// Perguntas de álgebra linear e progressões (as de web/algebra.js e web/sucessoes.js).
#include "common.h"

namespace ml::detail {

void addAlgebra(Bank& bank) {
    static const int triples[][3] = {{3, 4, 5}, {6, 8, 10}, {5, 12, 13}, {8, 15, 17}};
    const auto pair = [](int a, int b) { return "$(" + num(a) + ";\\," + num(b) + ")$"; };
    static const auto point = pair;

    bank["vetores"] = {
        [](const Ctx& c) {
            const auto& t = triples[c.rint(0, 3)];
            return c.QN(c.tr("Qual é a norma de $(⟨0⟩;\\,⟨1⟩)$?", {num(t[0]), num(t[1])}), t[2],
                        {double(t[0] + t[1]), double(t[2] + 1), double(t[2] - 2)},
                        "$\\sqrt{" + num(t[0]) + "^2+" + num(t[1]) + "^2}=" + num(t[2]) + "$");
        },
        [](const Ctx& c) {
            const int a = c.rint(-5, 5), b = c.rint(-5, 5), d = c.rint(-5, 5), e = c.rint(-5, 5);
            return c.QN(c.tr("Quanto é $(⟨0⟩;\\,⟨1⟩)\\cdot(⟨2⟩;\\,⟨3⟩)$?", {num(a), num(b), num(d), num(e)}), a * d + b * e,
                        {double(a * e + b * d), double(a * d - b * e), double(a + b + d + e)},
                        "$" + c.P(a) + "\\cdot" + c.P(d) + "+" + c.P(b) + "\\cdot" + c.P(e) + "=" + c.T(a * d + b * e) + "$");
        },
        [](const Ctx& c) {
            const int a = c.rint(1, 6), b = c.rint(1, 6);
            return c.Q(c.tr("Qual destes vetores é perpendicular a $(⟨0⟩;\\,⟨1⟩)$?", {num(a), num(b)}), point(-b, a),
                       {point(b, a), point(a, -b), point(-a, -b)}, c.tr("O produto escalar tem de dar zero."));
        },
        [](const Ctx& c) {
            const int a = c.rint(-5, 5), b = c.rint(-5, 5), d = c.rint(-5, 5), e = c.rint(-5, 5);
            return c.Q(c.tr("Quanto é $(⟨0⟩;\\,⟨1⟩)+(⟨2⟩;\\,⟨3⟩)$?", {num(a), num(b), num(d), num(e)}), point(a + d, b + e),
                       {point(a - d, b - e), point(a + e, b + d), point(a * d, b * e), point(a + d + 1, b + e), point(a + d, b + e - 1)},
                       c.tr("Soma-se componente a componente."));
        }};

    bank["matrizes"] = {
        [](const Ctx& c) {
            const double a = c.rint(1, 4), b = c.rint(0, 3), d = c.rint(0, 3), e = c.rint(1, 4);
            const double f = c.rint(1, 4), g = c.rint(0, 3), h = c.rint(1, 3), k = c.rint(1, 4);
            const double first = a * f + b * h;
            return c.QN(c.tr("Qual é o elemento da linha 1, coluna 1 de $⟨0⟩⟨1⟩$?",
                             {c.lang.matrix({{a, b}, {d, e}}), c.lang.matrix({{f, g}, {h, k}})}),
                        first, {a * f, a * g + b * k, d * f + e * h}, c.tr("Multiplica a linha 1 pela coluna 1 e soma."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Uma matriz $2\\times3$ pode multiplicar uma matriz…"), "$3\\times4$",
                       {"$2\\times3$", "$4\\times2$", "$2\\times2$"},
                       c.tr("O número de colunas da primeira tem de igualar o número de linhas da segunda."));
        },
        [](const Ctx& c) {
            const auto m = [&](double a, double b, double d, double e) { return "$" + c.lang.matrix({{a, b}, {d, e}}) + "$"; };
            return c.Q(c.tr("Qual é a matriz identidade $2\\times2$?"), m(1, 0, 0, 1), {m(1, 1, 1, 1), m(0, 1, 1, 0), m(0, 0, 0, 0)},
                       c.tr("Deixa todos os vetores como estão."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Em geral, $AB$ e $BA$…"), c.tr("podem ser diferentes"),
                       {c.tr("são sempre iguais"), c.tr("são sempre zero"), c.tr("são sempre inversas")},
                       c.tr("O produto de matrizes não é comutativo."));
        }};

    bank["determinantes"] = {
        [](const Ctx& c) {
            const double a = c.rint(-5, 5), b = c.rint(-5, 5), d = c.rint(-5, 5), e = c.rint(-5, 5);
            return c.QN(c.tr("Quanto é $\\det⟨0⟩$?", {c.lang.matrix({{a, b}, {d, e}})}), a * e - b * d,
                        {a * e + b * d, a * b - d * e, b * d - a * e},
                        "$" + c.P(a) + "\\cdot" + c.P(e) + "-" + c.P(b) + "\\cdot" + c.P(d) + "=" + c.T(a * e - b * d) + "$");
        },
        [](const Ctx& c) {
            const int k = c.rint(2, 6);
            return c.QN(c.tr("Se $\\det A=⟨0⟩$ e $\\det B=⟨1⟩$, quanto é $\\det(AB)$?", {num(k), num(k + 1)}), k * (k + 1),
                        {double(2 * k + 1), double(k * k), 1.0},
                        c.tr("Teorema de Binet: o determinante do produto é o produto dos determinantes."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Quando é que uma matriz quadrada tem inversa?"), c.tr("Quando o determinante é diferente de zero"),
                       {c.tr("Quando o determinante é zero"), c.tr("Sempre"), c.tr("Quando é simétrica")},
                       c.tr("Com determinante zero perde-se informação."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Se trocares duas linhas, o determinante…"), c.tr("muda de sinal"),
                       {c.tr("não muda"), c.tr("fica zero"), c.tr("duplica")}, c.tr("É uma das propriedades dos determinantes."));
        }};

    bank["pa"] = {
        [](const Ctx& c) {
            const int u = c.rint(-6, 8), r = c.rnz(-5, 5), n = c.rint(6, 20);
            return c.QN(c.tr("Numa progressão aritmética, $u_1=⟨0⟩$ e $r=⟨1⟩$. Quanto vale $u_{⟨2⟩}$?", {num(u), num(r), num(n)}),
                        u + (n - 1) * r, {double(u + n * r), double(u + (n - 2) * r), double(n * r)},
                        "$u_{" + num(n) + "}=" + num(u) + "+" + num(n - 1) + "\\cdot " + c.P(r) + "=" + num(u + (n - 1) * r) + "$");
        },
        [](const Ctx& c) {
            const int u = c.rint(-5, 6), r = c.rnz(-4, 4);
            return c.QN(c.tr("Qual é a razão da progressão aritmética $⟨0⟩,\\; ⟨1⟩,\\; ⟨2⟩,\\; \\dots$?", {num(u), num(u + r), num(u + 2 * r)}),
                        r, {double(-r), double(u + r), double(2 * r)}, "$r=u_2-u_1=" + num(u + r) + "-" + c.P(u) + "=" + num(r) + "$");
        },
        [](const Ctx& c) {
            const int n = c.pick({10, 20, 40, 50, 100}), s = n * (n + 1) / 2;
            return c.QN(c.tr("Quanto vale a soma $1+2+3+\\dots+⟨0⟩$?", {num(n)}), s, {n * n / 2.0, double(n * (n - 1) / 2), double(n * (n + 1))},
                        "$S=\\dfrac{(1+" + num(n) + ")\\cdot " + num(n) + "}{2}=" + num(s) + "$");
        },
        [](const Ctx& c) {
            const int a = c.rint(1, 9), r = c.rint(2, 6);
            return c.QN(c.tr("Numa progressão aritmética, $u_3=⟨0⟩$ e $u_7=⟨1⟩$. Qual é a razão?", {num(a + 2 * r), num(a + 6 * r)}), r,
                        {double(4 * r), double(r + 1), double(2 * r)}, "$r=\\dfrac{u_7-u_3}{7-3}=\\dfrac{" + num(4 * r) + "}{4}=" + num(r) + "$");
        }};

    bank["pg"] = {
        [](const Ctx& c) {
            const int u = c.rint(1, 5), r = c.pick({2, 3, -2}), n = c.rint(4, 6);
            const double last = u * std::pow(r, n - 1);
            return c.QN(c.tr("Numa progressão geométrica, $u_1=⟨0⟩$ e $r=⟨1⟩$. Quanto vale $u_{⟨2⟩}$?", {num(u), num(r), num(n)}), last,
                        {u * std::pow(r, n), double(u * r * (n - 1)), double(u + (n - 1) * r)},
                        "$u_{" + num(n) + "}=" + num(u) + "\\cdot " + c.P(r) + "^{" + num(n - 1) + "}=" + c.T(last) + "$");
        },
        [](const Ctx& c) {
            const int u = c.rint(1, 6), r = c.pick({2, 3, 4, -2, -3});
            return c.QN(c.tr("Qual é a razão da progressão geométrica $⟨0⟩,\\; ⟨1⟩,\\; ⟨2⟩,\\; \\dots$?", {num(u), num(u * r), num(u * r * r)}),
                        r, {double(-r), double(u * r - u), double(r * r)},
                        "$r=\\dfrac{u_2}{u_1}=\\dfrac{" + num(u * r) + "}{" + num(u) + "}=" + num(r) + "$");
        },
        [](const Ctx& c) {
            const int u = c.rint(1, 4), r = c.pick({2, 3}), n = c.rint(3, 5);
            const double s = u * (std::pow(r, n) - 1) / (r - 1);
            return c.QN(c.tr("Numa progressão geométrica, $u_1=⟨0⟩$ e $r=⟨1⟩$. Qual é a soma dos ⟨2⟩ primeiros termos?", {num(u), num(r), num(n)}),
                        s, {u * std::pow(r, n - 1), u * std::pow(r, n), s - u},
                        "$S_{" + num(n) + "}=" + num(u) + "\\cdot\\dfrac{1-" + num(r) + "^{" + num(n) + "}}{1-" + num(r) + "}=" + c.T(s) + "$");
        },
        [](const Ctx& c) {
            const int k = c.rint(1, 9);
            const std::string t = num(k);
            return c.QN(c.tr("Quanto vale a soma infinita $⟨0⟩+⟨1⟩+\\dfrac{⟨2⟩}{2}+\\dfrac{⟨3⟩}{4}+\\dots$?", {num(2 * k), t, t, t}), 4 * k,
                        {double(3 * k), double(2 * k), double(8 * k)},
                        "$S=\\dfrac{u_1}{1-r}=\\dfrac{" + num(2 * k) + "}{1-1/2}=" + num(4 * k) + "$");
        }};
}

}  // namespace ml::detail
