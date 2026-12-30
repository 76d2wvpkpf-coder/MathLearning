// «Calcular expressão»: lê o que foi escrito, resolve passo a passo e prepara o gráfico
// (o equivalente a web/cas.js, operacoes.js, complexos.js e calc.js).
#pragma once
#include <optional>
#include <string>
#include <vector>

#include "ml/lang.h"
#include "ml/quiz.h"

namespace ml {

struct Section {
    std::string title;
    std::vector<std::string> steps;  // com fórmulas entre $…$
    bool open = false;
};

struct Calculation {
    std::vector<Section> sections;
    std::string answer;           // vazio se não houver uma resposta curta
    std::optional<Sketch> graph;
    std::string note;             // legenda do gráfico
    std::optional<Sketch> plane;  // plano complexo
};

/// Até três expressões; as extra servem para comparar funções. Lança std::invalid_argument.
Calculation calculate(const std::vector<std::string>& expressions, const Lang& lang);

/// Como a expressão fica no caderno, em LaTeX. Lança std::invalid_argument.
std::string previewLatex(const std::string& expression, const Lang& lang);

}  // namespace ml
