// Testes do core, sem bibliotecas externas: cada CHECK que falha é impresso e o programa devolve 1.
#include <cmath>
#include <iostream>
#include <random>
#include <set>

#include "ml/boolean.h"
#include "ml/combinatorics.h"
#include "ml/expr.h"
#include "ml/quiz.h"
#include "ml/statistics.h"

static int failures = 0;
#define CHECK(condition)                                                             \
    do {                                                                             \
        if (!(condition)) {                                                          \
            std::cerr << __FILE__ << ':' << __LINE__ << ": " #condition << '\n';     \
            ++failures;                                                              \
        }                                                                            \
    } while (0)
#define CHECK_THROWS(expression)                        \
    do {                                                \
        bool thrown = false;                            \
        try {                                           \
            (void)(expression);                         \
        } catch (const std::exception&) {               \
            thrown = true;                              \
        }                                               \
        CHECK(thrown);                                  \
    } while (0)

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }
static double value(const char* text, double x = 0) { return ml::Expression::parse(text).evaluate({{"x", x}}); }

int main() {
    CHECK(near(value("2+3*4"), 14));
    CHECK(near(value("-x^2", 3), -9));
    CHECK(near(value("2x^2+7x+8", -2), 2));
    CHECK(near(value("3(x+1)", 2), 9));
    CHECK(near(value("|x-5|", 2), 3));
    CHECK(near(value("sin(pi/2)"), 1));
    CHECK(near(value("2^3^2"), 512));
    CHECK(std::isnan(value("sqrt(x)", -1)));
    CHECK(std::isnan(value("1/x", 0)));
    CHECK_THROWS(ml::Expression::parse("2+"));
    CHECK_THROWS(ml::Expression::parse("(x"));
    CHECK_THROWS(ml::Expression::parse("."));

    CHECK(ml::factorial(0) == 1);
    CHECK(ml::factorial(20) == 2432902008176640000ULL);
    CHECK_THROWS(ml::factorial(21));
    CHECK(ml::arrangements(5, 3) == 60);
    CHECK(ml::combinations(5, 3) == 10);
    CHECK(ml::combinations(60, 30) == 118264581564861424ULL);
    CHECK_THROWS(ml::combinations(3, 4));

    const auto s = ml::summarise({2, 3, 3, 4, 5, 5, 5, 6, 8, 9});
    CHECK(near(s.mean, 5));
    CHECK(near(s.median, 5));
    CHECK(s.modes == std::vector<double>{5});
    CHECK(ml::summarise({1, 2, 3}).modes.empty());
    CHECK_THROWS(ml::summarise({}));

    // a forma mínima tem de dar a mesma tabela que a expressão original
    for (const char* text : {"(A ∨ B) ∧ ¬C", "A -> B", "A <-> B", "AB + A'C + BC", "A ^ B ^ C", "A & !A", "ABCD + A'B'"}) {
        const auto e = ml::BoolExpression::parse(text);
        const auto table = e.truthTable();
        std::vector<int> ones;
        for (std::size_t i = 0; i < table.size(); ++i)
            if (table[i]) ones.push_back(static_cast<int>(i));
        std::string minimal = ml::minimise(e.variables(), ones);
        if (minimal == "0" || minimal == "1") continue;
        CHECK(ml::BoolExpression::parse(minimal).truthTable() == table);
    }
    CHECK_THROWS(ml::BoolExpression::parse("A +"));
    CHECK_THROWS(ml::BoolExpression::parse("ABCDE"));

    std::mt19937 random(1);
    const ml::Lang pt;
    for (const char* topic : {"funcao",       "grau1",         "grau2",     "grau3",         "polinomios",  "modulo",
                              "exponencial",  "logaritmo",     "raiz",      "racional",      "trigfun",     "trigonometria",
                              "dizimas",      "pi",            "e",         "complexos",     "limites",     "derivadas",
                              "integrais",    "vetores",       "matrizes",  "determinantes", "pa",          "pg",
                              "contagem",     "arranjos",      "newton",    "estatistica",   "probabilidade", "distribuicoes",
                              "booleana",     "karnaugh",      "assembly",  "linguagemc",    "cpp"}) {
        CHECK(ml::hasQuiz(topic));
        for (int kind = 0; kind < ml::questionKinds(topic); ++kind)
            for (int i = 0; i < 200; ++i) {
                const auto q = ml::makeQuestion(topic, kind, random, pt);
                CHECK(q.options.size() >= 3 && q.options.size() <= 4);
                CHECK(std::set<std::string>(q.options.begin(), q.options.end()).size() == q.options.size());
                CHECK(q.correct >= 0 && q.correct < static_cast<int>(q.options.size()));
                CHECK(q.text.find("⟨") == std::string::npos);
            }
        CHECK(ml::makeTest(topic, 6, random, pt).size() >= 3);
    }
    CHECK(pt.poly({1, -3, 2}) == "x^{2} - 3x + 2");
    CHECK(pt.fmt(-0.5) == "−0,5");

    if (failures) std::cerr << failures << " falha(s)\n";
    else std::cout << "todos os testes passaram\n";
    return failures ? 1 : 0;
}
