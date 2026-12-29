// Perguntas de combinatória, estatística, probabilidade e álgebra booleana
// (as de web/combinatoria.js, web/estatistica.js e web/logica.js).
#include "common.h"
#include "ml/combinatorics.h"

namespace ml::detail {
namespace {

long long fact(int n) { return static_cast<long long>(factorial(n)); }
long long comb(int n, int k) { return k < 0 || k > n ? 0 : static_cast<long long>(combinations(n, k)); }
long long arr(int n, int k) { return static_cast<long long>(arrangements(n, k)); }
double d(long long v) { return static_cast<double>(v); }

std::string list(const std::vector<int>& values, const char* separator = ", ") {
    std::string out;
    for (std::size_t i = 0; i < values.size(); ++i) out += (i ? separator : "") + num(values[i]);
    return out;
}
std::string over(int p, int q) { return "$\\frac{" + num(p) + "}{" + num(q) + "}$"; }

}  // namespace

void addDiscrete(Bank& bank) {
    bank["contagem"] = {
        [](const Ctx& c) {
            const int a = c.rint(2, 6), b = c.rint(2, 6), e = c.rint(2, 4);
            return c.QN(c.L("Há " + num(a) + " camisolas, " + num(b) + " calças e " + num(e) + " pares de sapatos. Quantos conjuntos diferentes se podem formar?",
                            "There are " + num(a) + " shirts, " + num(b) + " pairs of trousers and " + num(e) + " pairs of shoes. How many different outfits can be made?",
                            "Hay " + num(a) + " camisas, " + num(b) + " pantalones y " + num(e) + " pares de zapatos. ¿Cuántos conjuntos distintos se pueden formar?"),
                        a * b * e, {double(a + b + e), double(a * b), double(a * b + e)},
                        "$" + num(a) + "\\cdot " + num(b) + "\\cdot " + num(e) + "=" + num(a * b * e) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(3, 7);
            return c.QN(c.L("De quantas maneiras se podem sentar " + num(n) + " pessoas em fila?", "In how many ways can " + num(n) + " people sit in a row?",
                            "¿De cuántas maneras pueden sentarse " + num(n) + " personas en fila?"),
                        d(fact(n)), {double(n * n), d(fact(n - 1)), double(1 << n)}, "$" + num(n) + "!=" + num(fact(n)) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(4, 7);
            return c.QN(c.L("De quantas maneiras se podem sentar " + num(n) + " pessoas à volta de uma mesa redonda?",
                            "In how many ways can " + num(n) + " people sit around a round table?",
                            "¿De cuántas maneras pueden sentarse " + num(n) + " personas alrededor de una mesa redonda?"),
                        d(fact(n - 1)), {d(fact(n)), double(n * n), d(fact(n)) / 2}, "$(" + num(n) + "-1)!=" + num(fact(n - 1)) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(5, 9);
            return c.QN("$\\dfrac{" + num(n) + "!}{" + num(n - 2) + "!}=\\ ?$", n * (n - 1), {2.0, double(n), 2.0},
                        "$" + num(n) + "\\cdot " + num(n - 1) + "=" + num(n * (n - 1)) + "$");
        }};

    bank["arranjos"] = {
        [](const Ctx& c) {
            const int n = c.rint(5, 10), k = c.rint(2, 3);
            return c.QN(c.L("Quantas comissões de " + num(k) + " pessoas se podem formar com " + num(n) + " pessoas?",
                            "How many committees of " + num(k) + " can be formed from " + num(n) + " people?",
                            "¿Cuántas comisiones de " + num(k) + " personas se pueden formar con " + num(n) + " personas?"),
                        d(comb(n, k)), {d(arr(n, k)), double(n * k), std::pow(n, k)}, "$C^{" + num(n) + "}_{" + num(k) + "}=" + num(comb(n, k)) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(5, 10);
            return c.QN(c.L("Numa corrida com " + num(n) + " atletas, quantos pódios (1.º, 2.º, 3.º) são possíveis?",
                            "In a race with " + num(n) + " athletes, how many podiums (1st, 2nd, 3rd) are possible?",
                            "En una carrera con " + num(n) + " atletas, ¿cuántos podios (1.º, 2.º, 3.º) son posibles?"),
                        d(arr(n, 3)), {d(comb(n, 3)), std::pow(n, 3), double(3 * n)},
                        "$" + num(n) + "\\cdot " + num(n - 1) + "\\cdot " + num(n - 2) + "=" + num(arr(n, 3)) + "$");
        },
        [](const Ctx& c) {
            const int k = c.rint(3, 5);
            return c.QN(c.L("Quantos códigos de " + num(k) + " algarismos existem (podendo repetir)?", "How many " + num(k) + "-digit codes exist (repetition allowed)?",
                            "¿Cuántos códigos de " + num(k) + " dígitos existen (con repetición)?"),
                        std::pow(10, k), {d(arr(10, k)), d(comb(10, k)), double(10 * k)}, "$10^{" + num(k) + "}=" + c.T(std::pow(10, k)) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(5, 12);
            return c.QN(c.L("Numa sala com " + num(n) + " pessoas, todos se cumprimentam uma vez. Quantos apertos de mão há?",
                            "In a room of " + num(n) + " people, each pair shakes hands once. How many handshakes are there?",
                            "En una sala con " + num(n) + " personas, todos se saludan una vez. ¿Cuántos apretones de manos hay?"),
                        d(comb(n, 2)), {double(n * (n - 1)), double(n * n), double(2 * n)}, "$C^{" + num(n) + "}_{2}=" + num(comb(n, 2)) + "$");
        }};

    bank["newton"] = {
        [](const Ctx& c) {
            const int n = c.rint(5, 9), k = c.rint(2, 3);
            return c.QN(c.L("Qual é o número da linha " + num(n) + ", posição " + num(k) + ", do triângulo de Pascal (a contar de 0)?",
                            "What is the number in row " + num(n) + ", position " + num(k) + ", of Pascal's triangle (counting from 0)?",
                            "¿Qué número está en la fila " + num(n) + ", posición " + num(k) + ", del triángulo de Pascal (contando desde 0)?"),
                        d(comb(n, k)), {d(comb(n, k + 1) + 1), double(n * k), d(comb(n - 1, k))},
                        "$\\dbinom{" + num(n) + "}{" + num(k) + "}=" + num(comb(n, k)) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(3, 9);
            const std::string p = "$(x+1)^{" + num(n) + "}$";
            return c.QN(c.L("Qual é a soma dos coeficientes de " + p + "?", "What is the sum of the coefficients of " + p + "?",
                            "¿Cuál es la suma de los coeficientes de " + p + "?"),
                        1 << n, {double(n + 1), double(2 * n), double(n * n)}, "$2^{" + num(n) + "}=" + num(1 << n) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(4, 7), a = c.rint(2, 3);
            const std::string p = "$(x+" + num(a) + ")^{" + num(n) + "}$";
            const double v = comb(n, 2) * std::pow(a, n - 2);
            return c.QN(c.L("Qual é o coeficiente de $x^2$ em " + p + "?", "What is the coefficient of $x^2$ in " + p + "?",
                            "¿Cuál es el coeficiente de $x^2$ en " + p + "?"),
                        v, {d(comb(n, 2)), std::pow(a, n - 2), double(comb(n, 2) * a * a)},
                        "$\\dbinom{" + num(n) + "}{2}\\cdot " + num(a) + "^{" + num(n - 2) + "}=" + c.T(v) + "$");
        },
        [](const Ctx& c) {
            const int n = c.rint(3, 12);
            const std::string p = "$(a+b)^{" + num(n) + "}$";
            return c.QN(c.L("Quantos termos tem o desenvolvimento de " + p + "?", "How many terms does the expansion of " + p + " have?",
                            "¿Cuántos términos tiene el desarrollo de " + p + "?"),
                        n + 1, {double(n), double(2 * n), double(1 << n)}, "$n+1=" + num(n + 1) + "$");
        }};

    bank["estatistica"] = {
        [](const Ctx& c) {
            const int m = c.rint(5, 15), a = c.rint(1, 4), b = c.rint(1, 4);
            std::vector<int> data{m - a, m + a, m - b, m + b, m};
            std::shuffle(data.begin(), data.end(), c.random);
            const std::string s = list(data);
            return c.QN(c.L("Qual é a média de " + s + "?", "What is the mean of " + s + "?", "¿Cuál es la media de " + s + "?"), m,
                        {double(m + 1), double(m * 5), double(m - 1)}, "$\\dfrac{" + num(5 * m) + "}{5}=" + num(m) + "$");
        },
        [](const Ctx& c) {
            std::vector<int> data(5);
            for (int& v : data) v = c.rint(1, 30);
            std::vector<int> sorted = data;
            std::sort(sorted.begin(), sorted.end());
            const std::string s = list(data);
            return c.QN(c.L("Qual é a mediana de " + s + "?", "What is the median of " + s + "?", "¿Cuál es la mediana de " + s + "?"), sorted[2],
                        {double(data[2] == sorted[2] ? sorted[1] : data[2]), double(sorted[3]), double(sorted[4])}, "$" + list(sorted, ",\\;") + "$");
        },
        [](const Ctx& c) {
            const int m = c.rint(1, 9);
            std::vector<int> data{m, m, m, m + 1, m + 2, m + 3};
            std::shuffle(data.begin(), data.end(), c.random);
            const std::string s = list(data);
            return c.QN(c.L("Qual é a moda de " + s + "?", "What is the mode of " + s + "?", "¿Cuál es la moda de " + s + "?"), m,
                        {double(m + 1), double(m + 2), 3.0},
                        c.L("O " + num(m) + " aparece três vezes.", num(m) + " appears three times.", "El " + num(m) + " aparece tres veces."));
        },
        [](const Ctx& c) {
            const int k = c.rint(2, 30);
            const std::string s = list({k, k, k, k});
            return c.QN(c.L("Qual é o desvio-padrão de " + s + "?", "What is the standard deviation of " + s + "?", "¿Cuál es la desviación típica de " + s + "?"), 0,
                        {double(k), 1.0, 4.0},
                        c.L("Não há dispersão: todos os valores são iguais à média.", "There is no spread: every value equals the mean.",
                            "No hay dispersión: todos los valores son iguales a la media."));
        }};

    bank["probabilidade"] = {
        [](const Ctx& c) {
            const int r = c.rint(2, 8), b = c.rint(2, 8);
            return c.Q(c.L("Um saco tem " + num(r) + " bolas vermelhas e " + num(b) + " azuis. Qual é a probabilidade de sair vermelha?",
                           "A bag has " + num(r) + " red and " + num(b) + " blue balls. What is the probability of drawing red?",
                           "Una bolsa tiene " + num(r) + " bolas rojas y " + num(b) + " azules. ¿Cuál es la probabilidad de sacar roja?"),
                       over(r, r + b), {over(r, b), over(b, r + b), over(1, r + b), over(1, r)},
                       c.L("Casos favoráveis sobre casos possíveis.", "Favourable over possible outcomes.", "Casos favorables entre casos posibles."));
        },
        [](const Ctx& c) {
            const int s = c.rint(3, 11), n = 6 - std::abs(s - 7);
            return c.Q(c.L("Ao lançar dois dados, qual é a probabilidade de a soma ser " + num(s) + "?",
                           "Rolling two dice, what is the probability that the sum is " + num(s) + "?",
                           "Al lanzar dos dados, ¿cuál es la probabilidad de que la suma sea " + num(s) + "?"),
                       over(n, 36), {over(1, 11), over(n + 1, 36), over(n, 12), over(s, 36)},
                       c.L("Há " + num(n) + " pares favoráveis em 36.", "There are " + num(n) + " favourable pairs out of 36.", "Hay " + num(n) + " pares favorables de 36."));
        },
        [](const Ctx& c) {
            const int p = c.rint(1, 9) * 10;
            const std::string a = "$P(A)=" + c.T(p / 100.0) + "$";
            return c.QN(c.L("Se " + a + ", quanto é $P(\\bar{A})$?", "If " + a + ", what is $P(\\bar{A})$?", "Si " + a + ", ¿cuánto es $P(\\bar{A})$?"),
                        (100 - p) / 100.0, {p / 100.0, 1.0, 1 + p / 100.0}, "$P(\\bar{A})=1-P(A)$");
        },
        [](const Ctx& c) {
            const int n = c.rint(2, 5);
            return c.Q(c.L("Qual é a probabilidade de sair sempre cara em " + num(n) + " lançamentos de uma moeda equilibrada?",
                           "What is the probability of getting heads every time in " + num(n) + " tosses of a fair coin?",
                           "¿Cuál es la probabilidad de sacar cara siempre en " + num(n) + " lanzamientos de una moneda equilibrada?"),
                       over(1, 1 << n), {over(1, 2 * n), over(n, 2), over(1, n), over(1, 2)},
                       c.L("Os lançamentos são independentes: multiplica-se.", "Tosses are independent: multiply.", "Los lanzamientos son independientes: se multiplica."));
        }};

    bank["distribuicoes"] = {
        [](const Ctx& c) {
            const int n = c.rint(2, 10) * 10;
            const double p = c.pick({.2, .5, .1});
            const std::string x = "$X\\sim B(" + num(n) + ";\\," + c.T(p) + ")$";
            const double mean = std::round(n * p);
            return c.QN(c.L("Qual é o valor médio de " + x + "?", "What is the mean of " + x + "?", "¿Cuál es la media de " + x + "?"), mean,
                        {double(n), std::round(n * p * (1 - p)), std::round(n / p)}, "$\\mu=np=" + c.T(mean) + "$");
        },
        [](const Ctx& c) {
            return c.Q(c.L("Numa distribuição normal, que percentagem dos valores está aproximadamente a menos de um desvio-padrão da média?",
                           "In a normal distribution, roughly what percentage of values lies within one standard deviation of the mean?",
                           "En una distribución normal, ¿qué porcentaje aproximado de valores está a menos de una desviación típica de la media?"),
                       "68 %", {"50 %", "95 %", c.lang.fmt(99.7) + " %"}, c.L("Regra 68–95–99,7.", "The 68–95–99.7 rule.", "Regla 68–95–99,7."));
        },
        [](const Ctx& c) {
            const int n = c.rint(3, 6);
            return c.Q(c.L("Em " + num(n) + " lançamentos de uma moeda, qual é a probabilidade de exatamente uma cara?",
                           "In " + num(n) + " coin tosses, what is the probability of exactly one head?",
                           "En " + num(n) + " lanzamientos de una moneda, ¿cuál es la probabilidad de exactamente una cara?"),
                       over(n, 1 << n), {over(1, 1 << n), over(1, n), over(n, 2 * n), over(1, 2)},
                       "$\\dbinom{" + num(n) + "}{1}\\left(\\tfrac12\\right)^{" + num(n) + "}$");
        },
        [](const Ctx& c) {
            const int m = c.rint(10, 100), s = c.rint(2, 9), z = c.pick({-2, -1, 1, 2, 3});
            const std::string x = num(m + z * s);
            return c.QN(c.L("Com média " + num(m) + " e desvio-padrão " + num(s) + ", qual é o valor reduzido $z$ de " + x + "?",
                            "With mean " + num(m) + " and standard deviation " + num(s) + ", what is the z-score of " + x + "?",
                            "Con media " + num(m) + " y desviación típica " + num(s) + ", ¿cuál es el valor tipificado $z$ de " + x + "?"),
                        z, {double(z * s), double(-z), double(z + 1)}, "$z=\\dfrac{x-\\mu}{\\sigma}=" + num(z) + "$");
        }};

    bank["booleana"] = {
        [](const Ctx& c) {
            const int a = c.rint(0, 1), b = c.rint(0, 1), e = c.rint(0, 1), r = (a || b) && !e;
            const std::string v = "$A=" + num(a) + "$, $B=" + num(b) + "$, $C=" + num(e) + "$";
            const std::string f = "$(A\\lor B)\\land\\overline{C}$";
            return c.Q(c.L("Com " + v + ", quanto vale " + f + "?", "With " + v + ", what is " + f + "?", "Con " + v + ", ¿cuánto vale " + f + "?"),
                       "$" + num(r) + "$", {"$" + num(1 - r) + "$", c.L("indefinido", "undefined", "indefinido")},
                       c.L("Calcula primeiro dentro dos parênteses e a negação.", "Work out the brackets and the negation first.",
                           "Calcula primero los paréntesis y la negación."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("Pelas leis de De Morgan, $\\overline{A\\land B}$ é igual a", "By De Morgan's laws, $\\overline{A\\land B}$ equals",
                           "Por las leyes de De Morgan, $\\overline{A\\land B}$ es igual a"),
                       "$\\overline{A}\\lor\\overline{B}$", {"$\\overline{A}\\land\\overline{B}$", "$A\\lor B$", "$\\overline{A}\\land B$"},
                       c.L("A negação troca ∧ por ∨.", "Negation swaps ∧ and ∨.", "La negación intercambia ∧ y ∨."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("Quando é que $A\\rightarrow B$ é falsa?", "When is $A\\rightarrow B$ false?", "¿Cuándo es falsa $A\\rightarrow B$?"),
                       "$A=1,\\ B=0$", {"$A=0,\\ B=1$", "$A=0,\\ B=0$", "$A=1,\\ B=1$"},
                       c.L("Só quando o antecedente é verdadeiro e o consequente falso.", "Only when the antecedent is true and the consequent false.",
                           "Solo cuando el antecedente es verdadero y el consecuente falso."));
        },
        [](const Ctx& c) {
            const int n = c.rint(2, 6);
            return c.QN(c.L("Quantas linhas tem a tabela de verdade de uma expressão com " + num(n) + " variáveis?",
                            "How many rows does the truth table of an expression with " + num(n) + " variables have?",
                            "¿Cuántas filas tiene la tabla de verdad de una expresión con " + num(n) + " variables?"),
                        1 << n, {double(2 * n), double(n * n), double(n + 2)}, "$2^{" + num(n) + "}=" + num(1 << n) + "$");
        }};

    bank["karnaugh"] = {
        [](const Ctx& c) {
            return c.Q(c.L("A que é igual $A+A\\,B$?", "What does $A+A\\,B$ equal?", "¿A qué es igual $A+A\\,B$?"), "$A$", {"$B$", "$AB$", "$A+B$"},
                       c.L("Lei da absorção.", "Absorption law.", "Ley de absorción."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("A que é igual $A+\\overline{A}\\,B$?", "What does $A+\\overline{A}\\,B$ equal?", "¿A qué es igual $A+\\overline{A}\\,B$?"), "$A+B$",
                       {"$A$", "$B$", "$AB$"}, "$A+\\overline{A}B=(A+\\overline{A})(A+B)$");
        },
        [](const Ctx& c) {
            return c.Q(c.L("Qual destas portas é universal (permite construir todas as outras)?", "Which of these gates is universal (can build all the others)?",
                           "¿Cuál de estas puertas es universal (permite construir todas las demás)?"),
                       "NAND", {"AND", "OR", "XOR"},
                       c.L("NAND (tal como NOR) é funcionalmente completa.", "NAND (like NOR) is functionally complete.", "NAND (igual que NOR) es funcionalmente completa."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("Num mapa de Karnaugh, um bloco de 4 casas num mapa de 4 variáveis dá um termo com quantas variáveis?",
                           "In a 4-variable Karnaugh map, a block of 4 cells gives a term with how many variables?",
                           "En un mapa de Karnaugh de 4 variables, un bloque de 4 casillas da un término con cuántas variables?"),
                       "2", {"1", "3", "4"},
                       c.L("Cada duplicação do bloco elimina uma variável.", "Each doubling of the block removes one variable.", "Cada duplicación del bloque elimina una variable."));
        }};
}

}  // namespace ml::detail
