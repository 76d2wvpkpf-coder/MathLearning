// Testes do core, sem bibliotecas externas: cada CHECK que falha é impresso e o programa devolve 1.
#include "ml/analysis.h"
#include <clocale>
#include "ml/speech.h"
#include "ml/plaintext.h"
#include "ml/inverse.h"
#include "ml/mathedit.h"
#include "ml/example.h"
#include <cmath>
#include <iostream>
#include <random>
#include <set>

#include "ml/boolean.h"
#include "ml/cas.h"
#include "ml/combinatorics.h"
#include "ml/expr.h"
#include "ml/lab.h"
#include "ml/quiz.h"
#include "ml/statistics.h"
#include "ml/tools.h"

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

// «Calcular expressão»: respostas de cada tipo de entrada
static bool answers(const std::string& input, const std::string& part) {
    const std::string answer = ml::calculate({input}, ml::Lang{}).answer;
    if (answer.find(part) == std::string::npos) std::cerr << input << " -> " << answer << '\n';
    return answer.find(part) != std::string::npos;
}

static void testSpeech() {
    CHECK(ml::speakMath("x^2 - 5x + 6 = 0", "pt-PT") == "xis ao quadrado menos 5 xis mais 6 igual a 0");
    CHECK(ml::speakMath("\\lim_{x\\to 0}\\frac{\\sin x}{x}", "pt-PT") == "limite, quando xis tende para 0, da fração com numerador seno de xis, e denominador xis");
    CHECK(ml::speakMath("f: \\mathbb{R}\\to\\mathbb{R}", "en") == "f, from R to R");
    CHECK(ml::speakText("<p>Se $\\Delta&lt;0$, não há <b>zeros</b>.</p>", "pt-PT") == "Se delta menor que 0, não há zeros.");
}

static void testCalculator() {
    CHECK(answers("x² − 5x + 6 = 0", "2"));
    CHECK(answers("(2 + 3)² × 4 − √(81)", "91"));
    CHECK(answers("C(5; 2) + 4!", "34"));
    CHECK(answers("d/dx(x³ − 3x)", "3x^{2}"));
    CHECK(answers("sum(n; 1; 100)", "5050"));
    CHECK(answers("int(x²; 0; 2)", "8"));
    CHECK(answers("lim(sin(x)/x; 0)", "1"));
    CHECK(answers("(2 + 3i)·(1 − i)", "5"));
    const ml::Calculation parabola = ml::calculate({"x² − 2x − 3"}, ml::Lang{});
    CHECK(parabola.graph && parabola.graph->vertex && near(parabola.graph->vertex->second, -4));
    CHECK(!parabola.sections.empty());
    for (const char* wrong : {"", "2+", "x = = 2", "lim(x)", "C(5)"}) CHECK_THROWS(ml::calculate({wrong}, ml::Lang{}));
}

static void testGraphTools() {
    const ml::Lang pt;
    const ml::Calculation r = ml::calculate({"x² − 2x − 3"}, pt);
    CHECK(r.functions.size() == 1 && r.derivative && near(r.derivative(4), 6));
    ml::Sketch shaded;
    CHECK(ml::areaText(r, 0, 3, pt, &shaded).find("-9") != std::string::npos && !shaded.area.empty());
    CHECK(ml::areaText(ml::calculate({"1/x"}, pt), -1, 1, pt, nullptr).find("não está definida") != std::string::npos);

    const auto square = ml::invertibleBranch([](double x) { return x * x; }, ml::Branch::Last);
    CHECK(square && std::fabs(square->first) < .05 && std::isinf(square->second));
    const auto sine = ml::invertibleBranch([](double x) { return std::sin(x); }, ml::Branch::Centre);
    CHECK(sine && std::fabs(sine->first + 1.5708) < .05 && std::fabs(sine->second - 1.5708) < .05);
    CHECK(!ml::invertibleBranch([](double) { return 3.0; }, ml::Branch::Last));
    CHECK(ml::inverseBranch("pi") == ml::Branch::None && ml::inverseBranch("trigfun") == ml::Branch::Centre);
}

static void testMathEdit() {
    const auto typed = [](const char* keys) {
        ml::MathEditor e;
        for (const char* k = keys; *k; ++k) e.type(std::string(1, *k));
        return e.text();
    };
    CHECK(typed("1/2") == "(1)/(2)");
    CHECK(typed("x^2 + 1") == "x² + 1");
    CHECK(typed("(x+1)/x-2") == "(x + 1)/(x - 2)");
    CHECK(typed("sqrt(x+4") == "√(x + 4)");
    { ml::MathEditor loaded; loaded.set("sqrt(x^2 + 1)/cbrt(x)"); CHECK(loaded.text() == "(√(x² + 1))/(∛(x))"); }
    CHECK(typed("|2x-3|=5") == "|2x - 3| = 5");
    CHECK(typed("d/dx(x^3") == "d/dx(x³)");

    // o que se lê e se volta a escrever dá a mesma resposta
    const ml::Lang pt;
    for (const char* source : {"x² − 2x − 3", "x² − 2x + 5 = 0", "(x + 1)/(x − 2)", "|2x − 3| = 5", "3·2^(x) − 1 = 23",
                               "ln(x − 1) = 2", "√(x + 4)", "sin(x) = 1/2", "x² − 4 ≤ 0", "(2 + 3)² × 4 − √(81)", "d/dx(x³ − 3x)",
                               "int(x²; 0; 2)", "lim(sin(x)/x; 0)", "sum(n²; 1; 5)", "C(5; 2) + 4!", "x/2x", "2^x/3 = 1",
                               "-1/2 + 3/4", "log_2(x) = 3", "sin⁻¹(1/2)", "e^(2x)", "∛(27)", "(1/2)/(3/4)"}) {
        ml::MathEditor e;
        e.set(source);
        const std::string before = ml::calculate({source}, pt).answer;
        std::string after;
        try {
            after = ml::calculate({e.text()}, pt).answer;
        } catch (const std::exception& problem) {
            after = problem.what();
        }
        if (before != after) std::cerr << source << " -> " << e.text() << " : " << before << " / " << after << '\n';
        CHECK(before == after);
    }

    ml::MathEditor e;
    e.insert("(¦)/()");
    e.type("1");
    e.down();
    e.type("x");
    CHECK(e.text() == "(1)/(x)");
    e.backspace();
    e.backspace();  // volta ao numerador
    e.backspace();
    CHECK(e.text() == "()/()");
    e.backspace();  // e desfaz a fração vazia
    CHECK(e.empty());
    e.set("x²");
    e.backspace();
    e.backspace();
    e.type("3");
    CHECK(e.text() == "x³");
    for (int i = 0; i < 20; ++i) e.left();
    for (int i = 0; i < 20; ++i) e.right();
    CHECK(e.position() == e.root().size() && e.path().empty());
}

static void testTools() {
    const ml::Lang pt;
    const auto has = [](const ml::Calculation& r, const char* part) {
        if (r.answer.find(part) == std::string::npos) std::cerr << r.answer << '\n';
        return r.answer.find(part) != std::string::npos;
    };
    CHECK(has(ml::polynomialTool("roots", "x^3 - 2x^2 - 5x + 6", "", "", pt), "$3$"));
    CHECK(has(ml::polynomialTool("val", "x^2 + 1", "", "1/2", pt), "\\tfrac{5}{4}"));
    CHECK(has(ml::polynomialTool("div", "x^2 - 1", "x - 1", "", pt), "$x + 1$"));
    const ml::Cells a{{"2", "1", "-1"}, {"-3", "-1", "2"}, {"-2", "1", "2"}};
    CHECK(has(ml::matrixTool("det", a, a, {}, "", pt), "= -1$"));
    CHECK(has(ml::matrixTool("sys", a, a, {"8", "-11", "-3"}, "", pt), "$x = 2$, &nbsp; $y = 3$, &nbsp; $z = -1$"));
    CHECK(has(ml::vectorTool("dot", {"3", "1"}, {"1", "2"}, "", pt), "= 5$"));
    CHECK(has(ml::vectorTool("cross", {"1", "0", "0"}, {"0", "1", "0"}, "", pt), "(0;\\,0;\\,1)"));
    CHECK_THROWS(ml::matrixTool("det", {{"1", "2"}}, {}, {}, "", pt));
    CHECK_THROWS(ml::vectorTool("dot", {"a", "1"}, {"1", "1"}, "", pt));
    CHECK_THROWS(ml::polynomialTool("sum", "sin(x)", "x", "", pt));
}

static void testLabs() {
    const ml::Lang pt;
    std::mt19937 random(7);
    const auto start = [&](const char* topic) { return ml::labStart(*ml::labSpec(topic, pt)); };
    CHECK(!ml::labSpec("grau2", pt));  // esse usa a função com parâmetros
    auto asm_ = start("assembly");
    ml::labPress("assembly", "all", asm_, random);
    CHECK(ml::labView("assembly", asm_, pt).facts[0].second == "15");  // 1+2+3+4+5
    auto map = start("karnaugh");
    ml::labPress("karnaugh", "m0", map, random);
    CHECK(ml::labView("karnaugh", map, pt).captions["m0"] == "1");
    auto roll = start("probabilidade");
    ml::labPress("probabilidade", "100", roll, random);
    CHECK(ml::labView("probabilidade", roll, pt).facts[0].second == "$100$");
    auto steps = start("linguagemc");
    ml::labPress("linguagemc", "back", steps, random);  // antes do primeiro vem o último
    CHECK(ml::labView("linguagemc", steps, pt).head.find("11 / 11") != std::string::npos);
    CHECK(ml::labView("dizimas", start("dizimas"), pt).head.find("\\overline{142857}") != std::string::npos);
}

static void testSymbolsAndGeneral() {
    const ml::Lang lang;
    ml::MathEditor e;
    e.set("(x + 1)/sin(x) = √4");
    CHECK(ml::symbolName(e.root(), 0, lang) == "fração (divisão)");
    CHECK(ml::symbolName(e.root()[0].second, 1, lang) == "seno");
    CHECK(ml::symbolName(e.root(), 1, lang) == "igual");
    CHECK(ml::symbolName(e.root(), 2, lang) == "raiz quadrada");
    std::mt19937 random{3};
    const auto list = ml::makeGeneralTest(12, {"grau1", "grau2", "modulo", "exponencial", "logaritmo", "raiz", "racional", "trig", "pi", "e",
                                               "complexos", "derivadas", "integrais", "dizimas", "nada"},
                                          random, lang);
    CHECK(list.size() == 12);
}

static void testAnalysis() {
    const auto parabola = ml::analyse([](double x) { return x * x - 2 * x - 3; }, -6, 6);
    CHECK(parabola.zeros == (std::vector<double>{-1, 3}));
    CHECK(parabola.minima.size() == 1 && parabola.minima[0].first == 1 && parabola.minima[0].second == -4);
    CHECK(parabola.falling.size() == 1 && parabola.rising.size() == 1);
    const auto inverse = ml::analyse([](double x) { return 1 / x; }, -6, 6);
    CHECK(inverse.poles == std::vector<double>{0} && inverse.domain.size() == 2);
    CHECK(inverse.horizontal == std::vector<double>{0} && inverse.parity == "odd");
    const auto root = ml::analyse([](double x) { return std::sqrt(x); }, -6, 6);
    CHECK(root.poles.empty() && root.domain.size() == 1 && root.zeros == std::vector<double>{0});
}

int main() {
    testSymbolsAndGeneral();
    testLabs();
    testTools();
    testMathEdit();
    testGraphTools();
    testSpeech();
    testAnalysis();
    testCalculator();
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

    // o Qt põe o C no idioma do sistema: os números têm de continuar a ler-se e a escrever-se bem
    for (const char* name : {"pt_PT.UTF-8", "de_DE.UTF-8"}) {
        if (!std::setlocale(LC_ALL, name)) continue;
        CHECK(pt.fmt(2.5) == "2,5");
        CHECK(ml::Expression::parse("1.5 * 2").evaluate({}) == 3);
    }
    const auto solved = ml::solve("grau2", {{"a", "1"}, {"b", "-5"}, {"c", "6"}}, pt);
    CHECK(solved.steps.size() == 5);
    CHECK(solved.steps[2].find("x_1=2$ e $x_2=3") != std::string::npos);
    CHECK(ml::solve("grau1", {{"a", "0,5"}, {"b", "1/4"}}, pt).steps.size() == 5);
    for (const char* bad : {"", "abc", "1.2.3", "1e9"}) {
        bool refused = false;
        try {
            ml::solve("grau1", {{"a", bad}, {"b", "1"}}, pt);
        } catch (const std::invalid_argument&) {
            refused = true;
        }
        CHECK(refused);
    }
    // «escrever em texto»: palavras para sinais, e todos os exemplos do glossário se calculam
    CHECK(ml::fromPlainText("x ao cubo") == "x ³");
    CHECK(ml::fromPlainText("raiz(5; x)") == "(x)^(1/(5))");
    CHECK(ml::fromPlainText("abs(2x-3) <= 1") == "|2x-3| ≤ 1");
    CHECK(ml::fromPlainText("sen(2pi*x)") == "sen(2π×x)");
    CHECK(ml::fromPlainText("C(5; 2)") == "C(5; 2)");
    CHECK(ml::suggest("ra").front().next == "raiz(");
    CHECK(ml::suggest("2x+se").front().next == "2x+sen(");
    CHECK(ml::suggest("x").front().label == "x²");
    CHECK(ml::suggest("sen(x").front().next == "sen(x)");
    CHECK(ml::suggest("x^2", {"x² - 4 = 0"}).front().next == "x² - 4 = 0");
    CHECK(ml::latexToPlain("x=\\dfrac{-b\\pm\\sqrt{\\Delta}}{2a}") == "x=(-b±√(Δ))/(2a)" ||
          ml::latexToPlain("x=\\dfrac{-b\\pm\\sqrt{\\Delta}}{2a}") == "x=(-b±√(Δ))/2a");
    CHECK(ml::latexToPlain("f:\\mathbb{R}\\to\\mathbb{R},\\ x\\ne 0") == "f:ℝ→ℝ, x ≠ 0");
    CHECK(ml::latexToPlain("x^{2}-4=0") == "x²-4=0");
    CHECK(ml::readableText("<p>Seja $x^{2}$ &lt; 4.</p><p><b>Fim</b></p>") == "Seja x² < 4.\nFim");
    for (const auto& group : ml::glossary())
        for (const auto& entry : group.entries) {
            try {
                ml::calculate({ml::fromPlainText(entry.source)}, pt);
            } catch (const std::exception& problem) {
                std::cerr << entry.source << ": " << problem.what() << '\n';
                ++failures;
            }
        }
    std::setlocale(LC_ALL, "C");

    if (failures) std::cerr << failures << " falha(s)\n";
    else std::cout << "todos os testes passaram\n";
    return failures ? 1 : 0;
}
