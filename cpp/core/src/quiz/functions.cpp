// Perguntas dos temas de funções (as de web/funcoes.js).
#include "common.h"

namespace ml::detail {
namespace {

constexpr double pi = 3.14159265358979323846;

Sketch sketch(std::function<double(double)> f, double span = 16) { return {{std::move(f)}, {}, span}; }

}  // namespace

void addFunctions(Bank& bank) {
    bank["funcao"] = {
        [](const Ctx& c) {
            const int a = c.rnz(-5, 5), b = c.rnz(-6, 6), x = c.rint(-4, 4);
            return c.QN(c.tr("Se $f(x)=⟨0⟩$, quanto é $f(⟨1⟩)$?", {c.poly({double(a), double(b)}), num(x)}), a * x + b,
                        {double(a + x + b), double(a * x - b), double(-a * x + b)},
                        "$f(" + num(x) + ")=" + num(a) + "\\cdot " + c.P(x) + " " + c.S(b) + " = " + num(a * x + b) + "$");
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Qual destes conjuntos de pontos <strong>não</strong> pode ser o gráfico de uma função?"),
                       "$(1;2),\\ (1;5),\\ (3;4)$",
                       {"$(1;2),\\ (2;2),\\ (3;2)$", "$(0;0),\\ (1;1),\\ (2;4)$", "$(-1;3),\\ (1;3),\\ (5;0)$"},
                       c.tr("A entrada 1 teria duas saídas diferentes (2 e 5)."));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-7, 7);
            return c.Q(c.tr("Qual é o domínio de $f(x)=\\dfrac{1}{x ⟨0⟩}$?", {c.S(-a)}), "$x \\neq " + num(a) + "$",
                       {"$x \\neq " + num(-a) + "$", "$x \\gt " + num(a) + "$", c.tr("todos os reais")},
                       c.tr("Não se pode dividir por zero, e o denominador é zero quando $x=⟨0⟩$.", {num(a)}));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-4, 4), k = c.rint(1, 6);
            const std::string p = c.poly({double(a), double(-a * k)});
            return c.QN(c.tr("Qual é o zero da função $f(x)=⟨0⟩$?", {p}), k, {double(-k), double(a * k), double(-a * k)},
                        "$" + p + "=0 \\Rightarrow x=" + num(k) + "$");
        }};

    bank["grau1"] = {
        [](const Ctx& c) {
            const int a = c.rnz(-4, 4), b = c.rint(-5, 5);
            const auto f = [&](double m, double n) { return "$f(x)=" + c.poly({m, n}) + "$"; };
            return c.Q(c.tr("Que função está no gráfico?"), f(a, b),
                       {f(-a, b), f(a, b ? -b : 2), f(b ? b : 1, a), f(a, b + 2)},
                       c.tr("Corta o eixo $y$ em $⟨0⟩$ e, ao avançar 1, ⟨1⟩ ⟨2⟩.",
                            {num(b), a > 0 ? c.tr("sobe") : c.tr("desce"), num(std::abs(a))}),
                       sketch([a, b](double x) { return a * x + b; }));
        },
        [](const Ctx& c) {
            const int x1 = c.rint(-3, 2), dx = c.rint(1, 3), a = c.rnz(-4, 4), y1 = c.rint(-4, 4);
            return c.QN(c.tr("Qual é o declive da reta que passa em $(⟨0⟩;⟨1⟩)$ e $(⟨2⟩;⟨3⟩)$?",
                             {num(x1), num(y1), num(x1 + dx), num(y1 + a * dx)}),
                        a, {double(-a), double(a * dx), double(a + 1)},
                        "$a=\\dfrac{" + num(y1 + a * dx) + "-" + c.P(y1) + "}{" + num(x1 + dx) + "-" + c.P(x1) + "}=" + num(a) + "$");
        },
        [](const Ctx& c) {
            const int f = c.rint(2, 6), k = c.rint(1, 4), x = c.rint(3, 12);
            return c.QN(c.tr("Um táxi cobra ⟨0⟩ € fixos e ⟨1⟩ € por km. Quanto custam ⟨2⟩ km (em euros)?", {num(f), num(k), num(x)}),
                        f + k * x, {double(f * x + k), double(k * x), double((f + k) * x)},
                        c.tr("$C(x)=⟨0⟩x+⟨1⟩$, logo $C(⟨2⟩)=⟨3⟩$.", {num(k), num(f), num(x), num(f + k * x)}));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-5, 5), z = c.rnz(-5, 5);
            return c.QN(c.tr("Qual é o zero de $f(x)=⟨0⟩$?", {c.poly({double(a), double(-a * z)})}), z,
                        {double(-z), double(-a * z), double(a * z)}, "$x=-\\dfrac{b}{a}=" + num(z) + "$");
        }};

    bank["grau2"] = {
        [](const Ctx& c) {
            const int r = c.rint(-5, 2), s = r + c.rint(1, 5);
            const auto two = [&](int a, int b) { return "$" + num(a) + "$ " + c.L("e", "and", "y") + " $" + num(b) + "$"; };
            return c.Q(c.tr("Quais são os zeros de $f(x)=⟨0⟩$?", {c.poly({1, double(-(r + s)), double(r * s)})}), two(r, s),
                       {two(-r, -s), two(r, -s), two(r + 1, s + 1)},
                       c.tr("Fatorizando: $(x ⟨0⟩)(x ⟨1⟩)=0$.", {c.S(-r), c.S(-s)}));
        },
        [](const Ctx& c) {
            const int h = c.rnz(-4, 4), k = c.rint(-5, 5), a = c.pick({1, -1, 2});
            const auto point = [](int x, int y) { return "$(" + num(x) + ";\\," + num(y) + ")$"; };
            return c.Q(c.tr("Qual é o vértice de $f(x)=⟨0⟩$?", {c.poly({double(a), double(-2 * a * h), double(a * h * h + k)})}),
                       point(h, k), {point(-h, k), point(h, a * h * h + k), point(k, h)},
                       c.tr("$x_v=-\\dfrac{b}{2a}=⟨0⟩$ e $f(⟨1⟩)=⟨2⟩$.", {num(h), num(h), num(k)}));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-3, 3), b = c.rint(-6, 6), k = c.rint(-6, 6), d = b * b - 4 * a * k;
            return c.Q(c.tr("Quantos zeros reais tem $f(x)=⟨0⟩$?", {c.poly({double(a), double(b), double(k)})}),
                       d > 0 ? c.tr("Dois") : d == 0 ? c.L("Um", "One", "Uno") : c.tr("Nenhum"),
                       {c.tr("Dois"), c.L("Um", "One", "Uno"), c.tr("Nenhum"), c.tr("Três")}, "$\\Delta=" + num(d) + "$.");
        },
        [](const Ctx& c) {
            const int a = c.pick({1, -1}), h = c.rint(-3, 3), k = c.rint(-3, 3);
            const auto f = [&](int A, int H, int K) {
                return "$f(x)=" + c.poly({double(A), double(-2 * A * H), double(A * H * H + K)}) + "$";
            };
            return c.Q(c.tr("Que função está no gráfico?"), f(a, h, k), {f(-a, h, k), f(a, h + 2, k), f(a, h, k + 2)},
                       c.tr("O vértice é $(⟨0⟩;⟨1⟩)$ e abre para ⟨2⟩.", {num(h), num(k), a > 0 ? c.tr("cima") : c.tr("baixo")}),
                       sketch([a, h, k](double x) { return a * (x - h) * (x - h) + k; }));
        },
        [](const Ctx& c) {
            const int h = c.rnz(-4, 4), k = c.rint(1, 5);
            const auto z = [&](int re, int im) { return "$" + c.T(re) + "\\pm " + num(im) + "i$"; };
            return c.Q(c.tr("Quais são as soluções complexas de $⟨0⟩=0$?", {c.poly({1, double(-2 * h), double(h * h + k * k)})}),
                       z(h, k), {z(-h, k), z(h, 2 * k), z(h, k * k + 1)},
                       c.tr("$\\Delta=⟨0⟩$ e $\\sqrt{\\Delta}=⟨1⟩i$, logo $x=\\dfrac{⟨2⟩\\pm ⟨3⟩i}{2}$.",
                            {num(-4 * k * k), num(2 * k), num(2 * h), num(2 * k)}));
        },
        [](const Ctx& c) {
            const int a = c.pick({1, 2, -1, -3}), h = c.rint(-4, 4), k = c.rint(1, 6) * (a > 0 ? 1 : -1);
            const std::string f = c.poly({double(a), double(-2 * a * h), double(a * h * h + k)});
            return c.Q(c.tr("$f(x)=⟨0⟩$ tem $\\Delta\\lt0$. O que se pode dizer do seu sinal?", {f}),
                       a > 0 ? c.tr("É sempre positiva") : c.tr("É sempre negativa"),
                       {c.tr("É sempre positiva"), c.tr("É sempre negativa"), c.tr("Muda de sinal duas vezes"), c.tr("É sempre zero")},
                       c.tr("Sem zeros reais, a parábola fica toda do mesmo lado do eixo: o do sinal de $a$."));
        },
        [](const Ctx& c) {
            const int h = c.rnz(-5, 5), q = h * h;
            return c.Q(c.tr("Para que valores de $c$ a equação $⟨0⟩+c=0$ <strong>não</strong> tem soluções reais?",
                            {c.poly({1, double(-2 * h), 0})}),
                       "$c\\gt " + num(q) + "$", {"$c\\lt " + num(q) + "$", "$c=" + num(q) + "$", "$c\\gt " + num(4 * q) + "$"},
                       c.tr("$\\Delta=⟨0⟩-4c\\lt0$ quando $c\\gt ⟨1⟩$.", {num(4 * q), num(q)}));
        }};

    bank["grau3"] = {
        [](const Ctx& c) {
            const int r = c.rnz(-4, 4), s = c.rnz(-4, 4), t = c.rnz(-4, 4);
            std::vector<std::string> wrong;
            for (int v : {-r, -s, -t, r + 7, r - 7, r + 9})
                if (v != r && v != s && v != t) wrong.push_back("$" + num(v) + "$");
            return c.Q(c.tr("Qual destes é um zero de $f(x)=(x ⟨0⟩)(x ⟨1⟩)(x ⟨2⟩)$?", {c.S(-r), c.S(-s), c.S(-t)}),
                       "$" + num(r) + "$", wrong, c.tr("Cada fator anula-se no valor com o sinal contrário ao que aparece."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Quantos zeros reais tem, no mínimo, uma função do 3.º grau?"), "1", {"0", "2", "3"},
                       c.tr("Os extremos vão para lados opostos, por isso a curva tem de atravessar o eixo."));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-4, 4);
            const std::string up = "$f(x)\\to+\\infty$", down = "$f(x)\\to-\\infty$";
            return c.Q(c.tr("Para $f(x)=⟨0⟩$, o que acontece quando $x\\to+\\infty$?", {c.poly({double(a), 2, -1, 1})}),
                       a > 0 ? up : down, {up, down, "$f(x)\\to 0$", "$f(x)\\to 1$"},
                       c.tr("Para valores grandes manda o termo de maior grau."));
        },
        [](const Ctx& c) {
            const int a = c.pick({1, -1});
            const auto f = [&](int A) { return "$f(x)=" + c.poly({double(A), 0, double(-4 * A), 0}) + "$"; };
            return c.Q(c.tr("Que função está no gráfico?"), f(a),
                       {f(-a), "$f(x)=" + c.poly({double(a), 0, double(4 * a), 0}) + "$", "$f(x)=" + c.poly({double(a), double(-4 * a), 0}) + "$"},
                       c.tr("Os zeros são −2, 0 e 2, e o sinal de $a$ vê-se no extremo direito."),
                       sketch([a](double x) { return a * (x * x * x - 4 * x); }, 12));
        }};

    bank["polinomios"] = {
        [](const Ctx& c) {
            const int n = c.rint(2, 4), m = c.rint(1, 3);
            return c.QN(c.tr("Se $P$ tem grau $⟨0⟩$ e $Q$ tem grau $⟨1⟩$, qual é o grau de $P\\cdot Q$?", {num(n), num(m)}), n + m,
                        {double(n * m), double(std::max(n, m)), double(n + m + 1)},
                        c.tr("Os termos de maior grau multiplicam-se e os expoentes somam-se."));
        },
        [](const Ctx& c) {
            const std::vector<double> cs{1, double(c.rint(-3, 3)), double(c.rint(-4, 4)), double(c.rint(-5, 5))};
            const int k = c.rnz(-3, 3);
            const auto value = [&](double x) {
                double s = 0;
                for (double a : cs) s = s * x + a;
                return s;
            };
            const double v = value(k);
            return c.QN(c.tr("Qual é o resto da divisão de $⟨0⟩$ por $x ⟨1⟩$?", {c.poly(cs), c.S(-k)}), v,
                        {value(-k), cs[3], v + k}, c.tr("Teorema do resto: $R=P(⟨0⟩)=⟨1⟩$.", {num(k), c.T(v)}));
        },
        [](const Ctx& c) {
            const int r = c.rnz(-4, 4), s = c.rnz(-4, 4);
            const auto p = [&](int b, int d) { return "$" + c.poly({1, double(b), double(d)}) + "$"; };
            return c.Q(c.tr("Quanto é $(x ⟨0⟩)(x ⟨1⟩)$?", {c.S(r), c.S(s)}), p(r + s, r * s),
                       {p(r * s, r + s), p(0, r * s), p(r + s, -r * s), p(-(r + s), r * s)},
                       c.tr("Multiplica todos os termos por todos."));
        },
        [](const Ctx& c) {
            const int m = c.rint(2, 7);
            const std::string n = num(m);
            return c.Q(c.tr("Como se fatoriza $x^2-⟨0⟩$?", {num(m * m)}), "$(x-" + n + ")(x+" + n + ")$",
                       {"$(x-" + n + ")^2$", "$(x+" + n + ")^2$", "$(x-" + num(m * m) + ")(x+1)$"}, c.tr("Diferença de quadrados."));
        },
        [](const Ctx& c) {
            const int k = c.rnz(-3, 3), b = c.rint(-4, 4), m = -(k * k + b * k);
            return c.QN(c.tr("Para que valor de $m$ o polinómio $⟨0⟩+m$ é divisível por $x ⟨1⟩$?",
                             {c.poly({1, double(b), 0}), c.S(-k)}),
                        m, {double(-m), double(k), double(m + k)},
                        c.tr("É preciso $P(⟨0⟩)=0$, ou seja, $⟨1⟩ ⟨2⟩+m=0$.", {num(k), num(k * k), c.S(b * k)}));
        },
        [](const Ctx& c) {
            const double a = c.rnz(-4, 4), b = c.rnz(-5, 5), e = c.rnz(-4, 4), d = c.rnz(-5, 5);
            const auto p = [&](double x, double y, double z) { return "$" + c.poly({x, y, z}) + "$"; };
            return c.Q(c.tr("Quanto é $(⟨0⟩)+(⟨1⟩)$?", {c.poly({a, b, 0}), c.poly({e, d})}), p(a, b + e, d),
                       {p(a + e, b + d, 0), p(a, b - e, d), p(a, b + e, -d), p(a + e, b, d)},
                       c.tr("Só se juntam termos com o mesmo expoente."));
        },
        [](const Ctx& c) {
            const int r = c.rint(-4, -1), s = c.rint(1, 4);
            const auto f = [&](int p, int q, int t) { return "$(x " + c.S(-p) + ")(x " + c.S(-q) + ")(x " + c.S(-t) + ")$"; };
            return c.Q(c.tr("Que fatores correspondem aos zeros do gráfico?"), f(r, s, s + 2),
                       {f(-r, -s, -s - 2), f(r - 1, s, s + 2), f(r, s + 1, s + 3)},
                       c.tr("A curva corta o eixo em $⟨0⟩$, $⟨1⟩$ e $⟨2⟩$.", {num(r), num(s), num(s + 2)}),
                       sketch([r, s](double x) { return .5 * (x - r) * (x - s) * (x - s - 2); }, 18));
        }};

    bank["modulo"] = {
        [](const Ctx& c) {
            const int x = c.rint(2, 9), y = c.rint(1, 9);
            return c.QN(c.tr("Quanto é $|-⟨0⟩| - |⟨1⟩|$?", {num(x), num(y)}), x - y, {double(-x - y), double(x + y), double(y - x)},
                        c.tr("$|-⟨0⟩|=⟨1⟩$ e $|⟨2⟩|=⟨3⟩$.", {num(x), num(x), num(y), num(y)}));
        },
        [](const Ctx& c) {
            const int h = c.rnz(-5, 5), d = c.rint(1, 5);
            const auto two = [&](int a, int b) { return "$x=" + num(a) + "$ " + c.L("ou", "or", "o") + " $x=" + num(b) + "$"; };
            return c.Q(c.tr("Resolve $|x ⟨0⟩|=⟨1⟩$.", {c.S(-h), num(d)}), two(h - d, h + d),
                       {two(-h - d, -h + d), "$x=" + num(h + d) + "$", two(-d, d)},
                       c.tr("São os pontos à distância ⟨0⟩ de ⟨1⟩.", {num(d), num(h)}));
        },
        [](const Ctx& c) {
            const int h = c.rnz(-4, 4), k = c.rnz(-4, 4);
            const auto point = [](int x, int y) { return "$(" + num(x) + ";" + num(y) + ")$"; };
            return c.Q(c.tr("Onde está o vértice de $f(x)=|x ⟨0⟩| ⟨1⟩$?", {c.S(-h), c.S(k)}), point(h, k),
                       {point(-h, k), point(h, -k), point(k, h)},
                       c.tr("O que está dentro do módulo anula-se em $h$; o que está fora é $k$."));
        },
        [](const Ctx& c) {
            const int h = c.rint(-3, 3), k = c.rint(-3, 3), a = c.pick({1, -1, 2});
            const auto f = [&](int A, int H, int K) {
                return "$f(x)=" + std::string(A == 1 ? "" : A == -1 ? "-" : num(A)) + "|x" + (H ? " " + c.S(-H) : "") + "|" +
                       (K ? " " + c.S(K) : "") + "$";
            };
            return c.Q(c.tr("Que função está no gráfico?"), f(a, h, k), {f(-a, h, k), f(a, h + 2, k), f(a, h, k + 2), f(a, h - 2, k)},
                       c.tr("Vértice em $(⟨0⟩;⟨1⟩)$.", {num(h), num(k)}),
                       sketch([a, h, k](double x) { return a * std::fabs(x - h) + k; }));
        }};

    bank["exponencial"] = {
        [](const Ctx& c) {
            const int b = c.rint(2, 5), x = c.rint(2, 4);
            const double v = std::pow(b, x);
            return c.QN(c.tr("Se $f(x)=⟨0⟩^x$, quanto é $f(⟨1⟩)$?", {num(b), num(x)}), v,
                        {double(b * x), std::pow(x, b), std::pow(b, x - 1)}, "$" + num(b) + "^{" + num(x) + "}=" + c.T(v) + "$");
        },
        [](const Ctx& c) {
            const int b = c.rint(2, 3), x = c.rint(3, 5);
            const double v = std::pow(b, x);
            return c.QN(c.tr("Resolve $⟨0⟩^x=⟨1⟩$.", {num(b), c.T(v)}), x, {v / b, double(x - 1), double(x + 1)},
                        "$" + c.T(v) + "=" + num(b) + "^{" + num(x) + "}$");
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Qual destas funções é <strong>decrescente</strong>?"), "$f(x)=0{,}5^{x}$",
                       {"$f(x)=2^{x}$", "$f(x)=1{,}1^{x}$", "$f(x)=e^{x}$"}, c.tr("Com base entre 0 e 1, cada passo reduz o valor."));
        },
        [](const Ctx& c) {
            const int h = c.rint(3, 5), v = 10 << h;
            return c.QN(c.tr("Uma colónia com 10 bactérias duplica a cada hora. Quantas há ao fim de ⟨0⟩ horas?", {num(h)}), v,
                        {double(20 * h), double(10 + (1 << h)), double(10 * h * h)}, "$10\\cdot 2^{" + num(h) + "}=" + num(v) + "$");
        }};

    bank["logaritmo"] = {
        [](const Ctx& c) {
            const int b = c.pick({2, 3, 5}), y = c.rint(2, 4);
            const double v = std::pow(b, y);
            return c.QN(c.tr("Quanto é $\\log_{⟨0⟩} ⟨1⟩$?", {num(b), c.T(v)}), y, {v / b, double(y + 1), double(b)},
                        "$" + num(b) + "^{" + num(y) + "}=" + c.T(v) + "$");
        },
        [](const Ctx& c) {
            const int y = c.rint(1, 5);
            const double v = std::pow(10, y);
            return c.QN(c.tr("Quanto é $\\log_{10} ⟨0⟩$?", {c.T(v)}), y, {v / 10, double(y + 1), double(10 * y)},
                        "$10^{" + num(y) + "}=" + c.T(v) + "$");
        },
        [](const Ctx& c) {
            return c.Q(c.tr("A que é igual $\\log(a\\cdot b)$?"), "$\\log a+\\log b$",
                       {"$\\log a\\cdot\\log b$", "$\\log(a+b)$", "$\\log a-\\log b$"}, c.tr("O logaritmo transforma produtos em somas."));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-6, 6);
            return c.Q(c.tr("Qual é o domínio de $f(x)=\\ln(x ⟨0⟩)$?", {c.S(-a)}), "$x\\gt " + num(a) + "$",
                       {"$x\\gt " + num(-a) + "$", "$x\\ne " + num(a) + "$", "$x\\ge " + num(a) + "$"},
                       c.tr("O argumento do logaritmo tem de ser positivo."));
        }};

    bank["raiz"] = {
        [](const Ctx& c) {
            const int n = c.rint(3, 12);
            return c.QN(c.tr("Quanto é $\\sqrt{⟨0⟩}$?", {num(n * n)}), n, {n * n / 2.0, double(n + 1), double(-n)},
                        c.tr("$⟨0⟩^2=⟨1⟩$ e a raiz quadrada é não negativa.", {num(n), num(n * n)}));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-8, 8);
            return c.Q(c.tr("Qual é o domínio de $\\sqrt{x ⟨0⟩}$?", {c.S(-a)}), "$x\\ge " + num(a) + "$",
                       {"$x\\ge " + num(-a) + "$", "$x\\gt " + num(a) + "$", "$x\\le " + num(a) + "$"},
                       c.tr("O radicando não pode ser negativo."));
        },
        [](const Ctx& c) {
            const int n = c.rint(2, 8), a = c.rint(1, 9);
            return c.QN(c.tr("Resolve $\\sqrt{x+⟨0⟩}=⟨1⟩$.", {num(a), num(n)}), n * n - a,
                        {double(n - a), double(n * n + a), double(n * n)},
                        c.tr("Elevando ao quadrado: $x+⟨0⟩=⟨1⟩$.", {num(a), num(n * n)}));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("A que é igual $\\sqrt{x^2}$?"), "$|x|$", {"$x$", "$-x$", "$x^2$"},
                       c.tr("Por exemplo $\\sqrt{(-3)^2}=3$."));
        }};

    bank["racional"] = {
        [](const Ctx& c) {
            const int h = c.rnz(-5, 5), k = c.rnz(-5, 5);
            const auto lines = [&](int x, int y) { return "$x=" + num(x) + "$ " + c.L("e", "and", "y") + " $y=" + num(y) + "$"; };
            return c.Q(c.tr("Quais são as assíntotas de $f(x)=\\dfrac{3}{x ⟨0⟩} ⟨1⟩$?", {c.S(-h), c.S(k)}), lines(h, k),
                       {lines(-h, k), lines(k, h), lines(h, 3), lines(h, -k), lines(-h, -k)},
                       c.tr("A vertical anula o denominador; a horizontal é o termo somado."));
        },
        [](const Ctx& c) {
            const int t = c.rint(2, 6), n = c.rint(2, 6);
            return c.QN(c.tr("⟨0⟩ pessoas pintam um muro em ⟨1⟩ horas. Ao mesmo ritmo, quantas horas demoram ⟨2⟩ pessoas?",
                             {num(n), num(t * 2), num(2 * n)}),
                        t, {double(t * 4), double(t * 2), double(t + 1)}, c.tr("O dobro das pessoas demora metade do tempo."));
        },
        [](const Ctx& c) {
            const int a = c.rnz(-5, 5);
            const auto f = [](int v) { return "$f(x)=\\dfrac{" + num(v) + "}{x}$"; };
            Sketch g = sketch([a](double x) { return x != 0 ? a / x : std::nan(""); });
            g.points = {{1.0, double(a)}};
            return c.Q(c.tr("Que função está no gráfico?"), f(a), {f(-a), f(a * 3), "$f(x)=" + c.poly({double(a), 0}) + "$"},
                       c.tr("Passa em $(1;⟨0⟩)$.", {num(a)}), g);
        }};

    bank["trigfun"] = {
        [](const Ctx& c) {
            const int b = c.pick({2, 3, 4, 6});
            return c.Q(c.tr("Qual é o período de $\\sin(⟨0⟩x)$?", {num(b)}), b == 2 ? "$\\pi$" : "$" + c.lang.frac(2, b) + "\\pi$",
                       {"$" + num(b) + "\\pi$", "$" + num(2 * b) + "\\pi$", "$2\\pi$", "$\\frac{\\pi}{" + num(2 * b) + "}$"},
                       "$T=\\dfrac{2\\pi}{" + num(b) + "}$");
        },
        [](const Ctx& c) {
            const int a = c.rint(2, 6), d = c.rnz(-4, 4);
            return c.QN(c.tr("Qual é o valor máximo de $f(x)=⟨0⟩\\sin x ⟨1⟩$?", {num(a), c.S(d)}), a + d,
                        {double(a - d), double(a), double(d - a)}, c.tr("O seno vale no máximo 1."));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Que função está no gráfico?"), "$\\cos x$", {"$\\sin x$", "$-\\cos x$", "$\\tan x$"}, c.tr("Em $x=0$ vale 1."),
                       sketch([](double x) { return std::cos(x); }, 4 * pi));
        },
        [](const Ctx& c) {
            return c.Q(c.tr("Qual é o período da tangente?"), "$\\pi$", {"$2\\pi$", "$\\frac{\\pi}{2}$", "$4\\pi$"},
                       c.tr("A tangente repete-se a cada meia volta."));
        }};
}

}  // namespace ml::detail
