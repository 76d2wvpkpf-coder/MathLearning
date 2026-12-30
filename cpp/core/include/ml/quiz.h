#pragma once
#include <functional>
#include <optional>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "ml/lang.h"

namespace ml {

/// Um segmento solto: lados de um triângulo, vetores, assíntotas verticais, colunas de áreas.
struct Segment {
    double x0, y0, x1, y1;
    int colour = 0;      // 0 coral, 1 azul, 2 verde, 3 cinzento
    bool arrow = false;  // com ponta, para vetores e complexos
    bool dashed = false;
    double width = 0;    // se > 0, é uma coluna translúcida desta largura
    double pen = 0;      // espessura do traço; 0 = a normal
};

/// Um gráfico para acompanhar uma pergunta ou uma resolução.
struct Sketch {
    std::vector<std::function<double(double)>> functions;
    std::vector<std::pair<double, double>> points;
    double span = 14;  // largura visível
    double cx = 0, cy = 0;
    std::vector<std::function<double(double)>> dashed{};  // retas de apoio
    std::vector<Segment> segments{};
    double spanY = 0;  // altura visível; 0 = a mesma escala nos dois eixos
    bool marks = false;  // assinala onde a primeira curva toca nos eixos
    std::optional<std::pair<double, double>> vertex{};
    std::vector<std::pair<double, double>> holes{};      // pontos em branco (buracos)
    std::size_t dashFrom = static_cast<std::size_t>(-1);  // as curvas a partir desta vão tracejadas
    std::vector<std::string> labels{};                   // nomes dos primeiros pontos
    std::vector<std::pair<double, double>> area{};       // polígono preenchido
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
/// O teste geral: cada pergunta vem de um tema diferente, escolhido ao acaso.
std::vector<Question> makeGeneralTest(int count, std::vector<std::string> topics, std::mt19937& random, const Lang& lang);

}  // namespace ml
