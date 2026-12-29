#pragma once
#include <functional>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "ml/lang.h"

namespace ml {

/// Um gráfico para acompanhar uma pergunta ou uma resolução.
struct Sketch {
    std::vector<std::function<double(double)>> functions;
    std::vector<std::pair<double, double>> points;
    double span = 14;  // largura visível
};

/// Uma pergunta já escrita no idioma pedido; as fórmulas vêm entre $…$.
struct Question {
    std::string text;
    std::vector<std::string> options;  // baralhadas, sem repetições
    int correct = 0;
    std::string why;
    std::optional<Sketch> graph;
};

bool hasQuiz(const std::string& topic);
/// Quantos tipos de pergunta o tema tem.
int questionKinds(const std::string& topic);
/// Uma pergunta do tipo `kind` (0 … questionKinds-1), com números ao acaso.
Question makeQuestion(const std::string& topic, int kind, std::mt19937& random, const Lang& lang);
/// Um teste: percorre os tipos de pergunta, sem repetir enunciados.
std::vector<Question> makeTest(const std::string& topic, int count, std::mt19937& random, const Lang& lang);

}  // namespace ml
