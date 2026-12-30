// Temas descritos como dados (web/m-*.js, exportados para content/*.json): o exemplo, o «Explorar»
// e o teste saem da mesma descrição. É o equivalente de web/materia.js.
#pragma once
#include <array>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "ml/example.h"
#include "ml/lab.h"
#include "ml/lang.h"
#include "ml/quiz.h"

namespace ml::material {

using Pairs = std::vector<std::pair<std::string, std::string>>;

struct Input {
    std::string key, label;
    double value = 0, min = 0, max = 0, step = 1;
};

struct Draw {
    std::vector<std::array<std::string, 5>> segments;  // x0, y0, x1, y1, cor
    std::vector<std::string> functions;                // expressões em x
    std::vector<std::array<std::string, 3>> points;    // x, y, nome
    std::array<std::string, 4> view;                   // x0, x1, y0, y1
    bool square = false;                               // figura: a mesma escala nos dois eixos
    bool any = false;
};

struct Range {
    std::string name;
    int low = 0, high = 0;
};

struct Quiz {
    std::vector<Range> ranges;
    Pairs definitions;
    std::string condition, question, answer, why;
    std::vector<std::string> wrong;
};

struct Topic {
    std::string id, eq;
    std::vector<Input> inputs;
    Pairs definitions, checks, facts;  // checks: (condição, mensagem)
    std::vector<std::string> steps;
    Draw draw;
    std::vector<Quiz> quiz;
};

/// Substitui os temas conhecidos (chama-se sempre que se muda de idioma).
void set(std::vector<Topic> topics);
const Topic* find(const std::string& id);

/// Um valor de uma expressão: número ou texto.
struct Value {
    double number = 0;
    std::string text;
    bool isText = false;
};
using Env = std::map<std::string, Value>;

/// Lança std::logic_error se a expressão estiver mal escrita.
Value evaluate(const std::string& expression, const Env& env);
/// O texto com cada ⟨expressão⟩ trocada pelo valor; dentro de $…$ os números escrevem-se para LaTeX.
std::string fill(const std::string& text, const Env& env, bool comma);
Env environment(const Env& start, const Pairs& definitions);

/* o que os separadores pedem (o mesmo contrato de quiz.h, example.h e lab.h) */
Question question(const Topic& topic, int kind, std::mt19937& random, const Lang& lang);
ExampleForm exampleForm(const Topic& topic);
Values randomValues(const Topic& topic, std::mt19937& random, const Lang& lang);
Resolution solve(const Topic& topic, const Values& values, const Lang& lang);
LabSpec labSpec(const Topic& topic);
LabView labView(const Topic& topic, const LabValues& values, const Lang& lang);

}  // namespace ml::material
