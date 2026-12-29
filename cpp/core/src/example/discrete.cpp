// Exemplos de combinatória, estatística, probabilidade e álgebra booleana
// (os de web/combinatoria.js, web/estatistica.js e web/logica.js).
#include <set>
#include <sstream>

#include "common.h"
#include "ml/boolean.h"
#include "ml/combinatorics.h"

namespace ml::detail {
namespace {

std::string big(const Ctx& c, double v) {
    if (std::fabs(v) < 1e15) return c.T(v);
    int e = static_cast<int>(std::floor(std::log10(std::fabs(v))));
    return c.lang.T(v / std::pow(10, e), 4) + "\\cdot 10^{" + num(e) + "}";
}

double fact(int n) {
    double f = 1;
    for (int i = 2; i <= n; ++i) f *= i;
    return f;
}
double comb(int n, int k) {
    double r = 1;
    for (int i = 1; i <= k; ++i) r = r * (n - k + i) / i;
    return std::round(r);
}

std::string joined(const Ctx& c, const std::vector<double>& values, const std::string& separator) {
    std::string out;
    for (std::size_t i = 0; i < values.size(); ++i) out += (i ? separator : "") + c.T(values[i]);
    return out;
}

double median(const std::vector<double>& v) {
    const std::size_t n = v.size();
    return n % 2 ? v[(n - 1) / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
}

/// Uma soma de produtos vinda do core («¬AC + B») escrita em LaTeX.
std::string overlined(const std::string& sum) {
    std::string out;
    for (std::size_t i = 0; i < sum.size(); ++i) {
        if (sum.compare(i, 2, "¬") == 0) {
            out += std::string("\\overline{") + sum[i + 2] + "}";
            i += 2;
        } else {
            out += sum[i];
        }
    }
    return out;
}

/// Letras (também as acentuadas) de uma palavra em UTF-8, em maiúsculas; vazio se houver outra coisa.
std::vector<std::string> letters(const std::string& word) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < word.size();) {
        const auto b = static_cast<unsigned char>(word[i]);
        if (b == ' ') {
            ++i;
        } else if (b < 0x80) {
            if (!std::isalpha(b)) return {};
            out.emplace_back(1, static_cast<char>(std::toupper(b)));
            ++i;
        } else if (b == 0xC3 && i + 1 < word.size()) {  // á é í ó ú ç ã õ ñ…
            auto second = static_cast<unsigned char>(word[i + 1]);
            if (second >= 0xA0 && second != 0xB7) second -= 0x20;
            out.push_back({static_cast<char>(b), static_cast<char>(second)});
            i += 2;
        } else {
            return {};
        }
    }
    return out;
}

}  // namespace

void addDiscreteExamples(Examples& examples) {
    examples["contagem"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"p", c.L("Palavra (até 12 letras)", "Word (up to 12 letters)", "Palabra (hasta 12 letras)"), "BANANA", true}};
        },
        [](const Ctx& c) {
            return Values{{"p", c.pick<const char*>({"MATEMATICA", "ARARA", "BANANA", "LISBOA", "CASA", "PORTO", "OSSO", "ABACAXI"})}};
        },
        [](const Ctx& c, const Input& in) {
            const std::vector<std::string> w = letters(in.text("p"));
            const int n = static_cast<int>(w.size());
            if (n < 2 || n > 12)
                complain(c.L("Escreve uma palavra com 2 a 12 letras.", "Type a word with 2 to 12 letters.", "Escribe una palabra de 2 a 12 letras."));
            std::string word;
            std::vector<std::pair<std::string, int>> count;
            for (const auto& letter : w) {
                word += letter;
                const auto found = std::find_if(count.begin(), count.end(), [&](const auto& x) { return x.first == letter; });
                if (found == count.end()) count.push_back({letter, 1});
                else ++found->second;
            }
            double divisor = 1;
            std::string repeated, below, numbers;
            for (const auto& [letter, k] : count) {
                if (k < 2) continue;
                divisor *= fact(k);
                repeated += (repeated.empty() ? "" : ", ") + letter + " (" + num(k) + "×)";
                below += (below.empty() ? "" : "\\,") + num(k) + "!";
                numbers += (numbers.empty() ? "" : "\\cdot ") + c.T(fact(k));
            }
            const std::string total = c.T(fact(n) / divisor), N = num(n);
            Resolution r{{c.L("A palavra <strong>" + word + "</strong> tem $n=" + N + "$ letras.", "The word <strong>" + word + "</strong> has $n=" + N + "$ letters.",
                              "La palabra <strong>" + word + "</strong> tiene $n=" + N + "$ letras.")}};
            if (!repeated.empty()) {
                r.steps.push_back(c.L("Letras repetidas: ", "Repeated letters: ", "Letras repetidas: ") + repeated + ".");
                r.steps.push_back(c.L("Trocar letras iguais entre si não cria um anagrama novo, por isso divide-se:",
                                      "Swapping equal letters creates no new anagram, so we divide:",
                                      "Intercambiar letras iguales no crea un anagrama nuevo, así que se divide:") +
                                  " $\\dfrac{" + N + "!}{" + below + "}=\\dfrac{" + c.T(fact(n)) + "}{" + numbers + "}=" + total + "$.");
            } else {
                r.steps.push_back(c.L("Não há letras repetidas:", "No letter is repeated:", "No hay letras repetidas:") + " $P_{" + N + "}=" + N + "!=" + total + "$.");
            }
            r.steps.push_back(c.L("Há <strong>" + total + "</strong> anagramas.", "There are <strong>" + total + "</strong> anagrams.",
                                  "Hay <strong>" + total + "</strong> anagramas."));
            return r;
        }};

    examples["arranjos"] = {
        [](const Ctx&) { return std::vector<Field>{{"n", "n", "10"}, {"k", "k", "3"}}; },
        [](const Ctx& c) {
            const int n = c.rint(5, 15);
            return Values{{"n", num(n)}, {"k", num(c.rint(2, std::min(5, n)))}};
        },
        [](const Ctx& c, const Input& in) {
            const int n = in.integer("n", 1, 50), k = in.integer("k", 0, n);
            double a = 1;
            std::string factors;
            for (int i = 0; i < k; ++i) {
                a *= n - i;
                factors += (i ? "\\cdot " : "") + num(n - i);
            }
            const std::string N = num(n), K = num(k);
            return Resolution{{c.L("Se a ordem conta (por exemplo, presidente, secretário, tesoureiro), são arranjos:",
                                   "If order matters (say president, secretary, treasurer), they are arrangements:",
                                   "Si el orden importa (por ejemplo, presidente, secretario, tesorero), son variaciones:") +
                                   " $A^{" + N + "}_{" + K + "}=" + (k ? factors : "1") + "=" + big(c, a) + "$.",
                               c.L("Se a ordem não conta (uma comissão), cada grupo foi contado $k!$ vezes:",
                                   "If order does not matter (a committee), each group was counted $k!$ times:",
                                   "Si el orden no importa (una comisión), cada grupo se ha contado $k!$ veces:") +
                                   " $C^{" + N + "}_{" + K + "}=\\dfrac{" + big(c, a) + "}{" + K + "!}=\\dfrac{" + big(c, a) + "}{" + big(c, fact(k)) + "}=" + big(c, comb(n, k)) + "$.",
                               c.L("Com repetição e com ordem:", "With repetition, ordered:", "Con repetición y con orden:") + " $" + N + "^{" + K + "}=" +
                                   big(c, std::pow(n, k)) + "$."}};
        }};

    examples["newton"] = {
        [](const Ctx&) { return std::vector<Field>{{"a", "a", "1"}, {"b", "b", "2"}, {"n", "n", "5"}}; },
        [](const Ctx& c) { return Values{{"a", num(c.rint(1, 3))}, {"b", num(c.rnz(-3, 3))}, {"n", num(c.rint(3, 7))}}; },
        [](const Ctx& c, const Input& in) {
            const int a = in.integer("a", -20, 20), b = in.integer("b", -20, 20), n = in.integer("n", 1, 10);
            std::vector<double> coefficients, row;
            for (int k = 0; k <= n; ++k) {
                row.push_back(comb(n, k));
                coefficients.push_back(comb(n, k) * std::pow(a, n - k) * std::pow(b, k));
            }
            const std::string x = a == 1 ? "" : a == -1 ? "-" : num(a);
            return Resolution{{c.L("Desenvolvemos", "We expand", "Desarrollamos") + " $(" + x + "x " + c.S(b) + ")^{" + num(n) + "}$.",
                               c.L("Linha do triângulo de Pascal:", "Row of Pascal's triangle:", "Fila del triángulo de Pascal:") + " $" + joined(c, row, ",\\;") + "$.",
                               c.L("Termo geral:", "General term:", "Término general:") + " $T_{k+1}=\\dbinom{" + num(n) + "}{k}(" + num(a) + "x)^{" + num(n) +
                                   "-k}(" + num(b) + ")^{k}$.",
                               c.L("Resultado:", "Result:", "Resultado:") + " $" + c.poly(coefficients) + "$."}};
        }};

    examples["estatistica"] = {
        [](const Ctx& c) { return std::vector<Field>{{"d", c.L("Dados", "Data", "Datos"), "12 15 11 18 15 14", true}}; },
        [](const Ctx& c) {
            std::string d;
            for (int i = 0, n = c.rint(5, 9); i < n; ++i) d += (i ? " " : "") + num(c.rint(1, 20));
            return Values{{"d", d}};
        },
        [](const Ctx& c, const Input& in) {
            std::vector<double> s = in.list("d");
            const int n = static_cast<int>(s.size());
            if (n < 2 || n > 60)
                complain(c.L("Escreve entre 2 e 60 números separados por espaços ou ponto e vírgula.", "Type 2 to 60 numbers separated by spaces or semicolons.",
                             "Escribe entre 2 y 60 números separados por espacios o punto y coma."));
            std::sort(s.begin(), s.end());
            double total = 0, variance = 0;
            for (double v : s) total += v;
            const double mean = total / n;
            for (double v : s) variance += (v - mean) * (v - mean) / n;
            std::map<double, int> count;
            int top = 0;
            for (double v : s) top = std::max(top, ++count[v]);
            std::string modes;
            if (top > 1)
                for (const auto& [v, k] : count)
                    if (k == top) modes += (modes.empty() ? "$" : ", $") + c.T(v) + "$";
            const std::vector<double> low(s.begin(), s.begin() + n / 2), high(s.begin() + (n + 1) / 2, s.end());
            return Resolution{{c.L("Ordenamos os dados:", "Sort the data:", "Ordenamos los datos:") + " $" + joined(c, s, ",\\; ") + "$ ($n=" + num(n) + "$).",
                               c.L("Média:", "Mean:", "Media:") + " $\\bar{x}=\\dfrac{\\sum x_i}{n}=\\dfrac{" + c.T(total) + "}{" + num(n) + "}=" + c.T(mean) + "$.",
                               c.L("Mediana (valor central):", "Median (middle value):", "Mediana (valor central):") + " $" + c.T(median(s)) + "$.",
                               c.L("Moda (mais frequente):", "Mode (most frequent):", "Moda (más frecuente):") + " " +
                                   (modes.empty() ? c.L("não há", "none", "no hay") : modes) + ".",
                               c.L("Quartis:", "Quartiles:", "Cuartiles:") + " $Q_1=" + c.T(median(low)) + "$, $Q_3=" + c.T(median(high)) + "$.",
                               c.L("Variância:", "Variance:", "Varianza:") + " $\\sigma^2=\\dfrac{\\sum (x_i-\\bar{x})^2}{n}=" + c.T(variance) + "$.",
                               c.L("Desvio-padrão:", "Standard deviation:", "Desviación típica:") + " $\\sigma=\\sqrt{\\sigma^2}=" + c.T(std::sqrt(variance)) + "$."}};
        }};

    examples["probabilidade"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"p", c.L("Prevalência (%)", "Prevalence (%)", "Prevalencia (%)"), "1"},
                                      {"s", c.L("Sensibilidade (%)", "Sensitivity (%)", "Sensibilidad (%)"), "99"},
                                      {"e", c.L("Especificidade (%)", "Specificity (%)", "Especificidad (%)"), "95"}};
        },
        [](const Ctx& c) { return Values{{"p", num(c.pick({1, 2, 5, 10, 20}))}, {"s", num(c.rint(85, 99))}, {"e", num(c.rint(85, 99))}}; },
        [](const Ctx& c, const Input& in) {
            const double p = in.number("p"), s = in.number("s"), e = in.number("e");
            for (double v : {p, s, e})
                if (v < 0 || v > 100) complain(c.L("Usa valores entre 0 e 100.", "Use values from 0 to 100.", "Usa valores entre 0 y 100."));
            const double a = p / 100 * s / 100, b = (1 - p / 100) * (1 - e / 100), t = a + b;
            if (t == 0)
                complain(c.L("Com estes valores nenhum teste dá positivo.", "With these values no test is positive.", "Con estos valores ninguna prueba da positivo."));
            const auto f = [&](double v) { return c.lang.T(v, 4); };
            const std::string share = c.lang.fmt(100 * a / t, 1);
            return Resolution{{c.L("Exemplo do teorema de Bayes com um teste de rastreio inventado. $D$: tem a característica; $+$: o teste é positivo.",
                                   "Bayes' theorem with an invented screening test. $D$: has the trait; $+$: the test is positive.",
                                   "Teorema de Bayes con una prueba de cribado inventada. $D$: tiene la característica; $+$: la prueba es positiva."),
                               c.L("Probabilidade total de um positivo:", "Total probability of a positive:", "Probabilidad total de un positivo:") + " $P(+)=" +
                                   f(p / 100) + "\\cdot " + c.T(s / 100) + "+" + f(1 - p / 100) + "\\cdot " + f(1 - e / 100) + "=" + f(t) + "$.",
                               "Bayes: $P(D\\mid +)=\\dfrac{" + f(a) + "}{" + f(t) + "}=" + f(a / t) + "$.",
                               c.L("Ou seja, cerca de <strong>" + share + " %</strong> dos positivos têm a característica.",
                                   "So about <strong>" + share + "%</strong> of positives have the trait.",
                                   "Es decir, cerca del <strong>" + share + " %</strong> de los positivos tienen la característica.")}};
        }};

    examples["distribuicoes"] = {
        [](const Ctx& c) { return std::vector<Field>{{"n", "n", "10"}, {"p", "p", box(c, .5)}, {"k", "k", "3"}}; },
        [](const Ctx& c) {
            const int n = c.rint(5, 15);
            return Values{{"n", num(n)}, {"p", box(c, c.pick({.2, .3, .5, .7}))}, {"k", num(c.rint(0, n))}};
        },
        [](const Ctx& c, const Input& in) {
            const int n = in.integer("n", 1, 40), k = in.integer("k", 0, n);
            const double p = in.number("p");
            if (p < 0 || p > 1) complain(c.L("p tem de estar entre 0 e 1.", "p must be between 0 and 1.", "p debe estar entre 0 y 1."));
            std::vector<double> d;
            for (int i = 0; i <= n; ++i) d.push_back(comb(n, i) * std::pow(p, i) * std::pow(1 - p, n - i));
            double upTo = 0, top = 1e-9;
            for (int i = 0; i <= n; ++i) {
                if (i <= k) upTo += d[i];
                top = std::max(top, d[i]);
            }
            Sketch s{{}, {}};
            for (int i = 0; i <= n; ++i) s.segments.push_back({double(i), 0, double(i), d[i], i == k ? 0 : 1, false, false, .72});
            fitFree(s, -.5, n + .5, 0, top);
            return Resolution{{c.L("Fórmula:", "Formula:", "Fórmula:") + " $P(X=k)=\\dbinom{n}{k}p^k(1-p)^{n-k}$.",
                               "$P(X=" + num(k) + ")=" + c.T(comb(n, k)) + "\\cdot " + c.T(p) + "^{" + num(k) + "}\\cdot " + c.T(1 - p) + "^{" + num(n - k) + "}=" +
                                   c.lang.T(d[k], 5) + "$.",
                               c.L("Probabilidade acumulada:", "Cumulative probability:", "Probabilidad acumulada:") + " $P(X\\le " + num(k) + ")=" + c.lang.T(upTo, 5) + "$.",
                               c.L("Valor médio e variância:", "Mean and variance:", "Media y varianza:") + " $\\mu=" + c.T(n * p) + "$, $\\sigma^2=" + c.T(n * p * (1 - p)) + "$."},
                              s};
        }};

    examples["booleana"] = {
        [](const Ctx& c) { return std::vector<Field>{{"x", c.L("Expressão", "Expression", "Expresión"), "A → (B ∨ C)", true}}; },
        [](const Ctx& c) {
            return Values{{"x", c.pick<const char*>({"¬(A ∧ B)", "A ∨ (A ∧ B)", "(A → B) ↔ (¬B → ¬A)", "A ⊕ B ⊕ C", "AB + A'C + BC", "¬A ∨ (B ∧ C)", "A ∧ ¬A"})}};
        },
        [](const Ctx& c, const Input& in) {
            std::optional<BoolExpression> expression;
            try {
                expression = BoolExpression::parse(in.text("x"));
            } catch (const std::exception&) {
                complain(c.L("Não consigo ler a expressão. Usa no máximo quatro variáveis de A a F.", "I cannot read the expression. Use at most four variables from A to F.",
                             "No consigo leer la expresión. Usa como máximo cuatro variables de la A a la F."));
            }
            const auto& vars = expression->variables();
            const std::vector<bool> out = expression->truthTable();
            const int bits = static_cast<int>(vars.size()), rows = static_cast<int>(out.size());
            std::vector<std::string> head;
            for (char v : vars) head.push_back(std::string("$") + v + "$");
            head.push_back("$" + expression->latex() + "$");
            std::vector<std::vector<std::string>> body;
            std::vector<int> ones;
            std::string minterms;
            for (int m = 0; m < rows; ++m) {
                std::vector<std::string> row;
                std::string term;
                for (int k = 0; k < bits; ++k) {
                    const bool on = (m >> (bits - 1 - k)) & 1;
                    row.push_back(on ? "1" : "0");
                    term += on ? std::string(1, vars[k]) : std::string("\\overline{") + vars[k] + "}";
                }
                row.push_back(out[m] ? "<strong>1</strong>" : "0");
                body.push_back(row);
                if (out[m]) {
                    ones.push_back(m);
                    minterms += (minterms.empty() ? "" : " + ") + term;
                }
            }
            const std::string kind = static_cast<int>(ones.size()) == rows
                                         ? c.L("tautologia (sempre verdadeira)", "tautology (always true)", "tautología (siempre verdadera)")
                                     : ones.empty() ? c.L("contradição (sempre falsa)", "contradiction (always false)", "contradicción (siempre falsa)")
                                                    : c.L("contingência", "contingency", "contingencia");
            const std::string V = num(bits), R = num(rows);
            return Resolution{{c.L("Expressão:", "Expression:", "Expresión:") + " $" + expression->latex() + "$.",
                               c.L("Com " + V + " variáveis há $2^{" + V + "}=" + R + "$ linhas.", "With " + V + " variables there are $2^{" + V + "}=" + R + "$ rows.",
                                   "Con " + V + " variables hay $2^{" + V + "}=" + R + "$ filas.") + table(head, body),
                               c.L("Classificação:", "Classification:", "Clasificación:") + " " + kind + ".",
                               c.L("Forma canónica (soma de mintermos):", "Canonical form (sum of minterms):", "Forma canónica (suma de minitérminos):") + " $" +
                                   (minterms.empty() ? "0" : minterms) + "$.",
                               c.L("Forma simplificada:", "Simplified form:", "Forma simplificada:") + " $" + overlined(minimise(vars, ones)) + "$."}};
        }};

    examples["karnaugh"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"m", c.L("Mintermos (0 a 15)", "Minterms (0 to 15)", "Minitérminos (0 a 15)"), "0 2 8 10", true}};
        },
        [](const Ctx& c) {
            std::vector<int> all(16);
            for (int i = 0; i < 16; ++i) all[i] = i;
            std::shuffle(all.begin(), all.end(), c.random);
            all.resize(c.rint(3, 8));
            std::sort(all.begin(), all.end());
            std::string m;
            for (int v : all) m += (m.empty() ? "" : " ") + num(v);
            return Values{{"m", m}};
        },
        [](const Ctx& c, const Input& in) {
            std::string text = in.text("m");
            for (char& ch : text)
                if (ch == ',' || ch == ';') ch = ' ';  // aqui a vírgula separa
            const Values values{{"m", text}};
            std::set<int> set;
            bool bad = false;
            for (double v : Input{c, values, in.fields}.list("m")) {
                if (v != std::floor(v) || v < 0 || v > 15) bad = true;
                else set.insert(static_cast<int>(v));
            }
            if (bad || set.empty()) complain(c.L("Escreve números inteiros de 0 a 15.", "Type whole numbers from 0 to 15.", "Escribe números enteros de 0 a 15."));
            const std::vector<int> ones(set.begin(), set.end());
            std::string listed;
            for (int v : ones) {
                std::string binary;
                for (int k = 3; k >= 0; --k) binary += (v >> k) & 1 ? '1' : '0';
                listed += (listed.empty() ? "" : ", ") + num(v) + " = " + binary;
            }
            return Resolution{{c.L("Cada mintermo é uma linha da tabela em binário (ABCD):", "Each minterm is a table row in binary (ABCD):",
                                   "Cada minitérmino es una fila de la tabla en binario (ABCD):") + " " + listed + ".",
                               c.L("Agrupam-se casas vizinhas do mapa em blocos de 1, 2, 4 ou 8; em cada bloco desaparecem as variáveis que mudam.",
                                   "Adjacent cells of the map are grouped in blocks of 1, 2, 4 or 8; in each block the changing variables disappear.",
                                   "Se agrupan casillas vecinas del mapa en bloques de 1, 2, 4 u 8; en cada bloque desaparecen las variables que cambian."),
                               c.L("Função mínima:", "Minimal function:", "Función mínima:") + " $F=" + overlined(minimise({'A', 'B', 'C', 'D'}, ones)) + "$."}};
        }};
}

}  // namespace ml::detail
