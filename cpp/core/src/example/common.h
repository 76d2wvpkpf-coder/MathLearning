// Peças comuns aos exemplos resolvidos (o equivalente a example() em web/app.js).
#pragma once
#include <cmath>
#include <functional>
#include <limits>
#include <stdexcept>

#include "../quiz/common.h"
#include "ml/example.h"

namespace ml::detail {

inline constexpr double pi = 3.14159265358979323846;

/// Os valores escritos pelo utilizador, com a leitura e as queixas num só sítio.
struct Input {
    const Ctx& c;
    const Values& values;
    const std::vector<Field>& fields;

    std::string text(const std::string& key) const;
    std::string label(const std::string& key) const;
    /// Número com vírgula ou ponto, ou fração «1/2».
    double number(const std::string& key) const;
    int integer(const std::string& key, int lo, int hi) const;
    /// Lista de números separados por espaços ou ponto e vírgula.
    std::vector<double> list(const std::string& key) const;
};

struct Maker {
    std::function<std::vector<Field>(const Ctx&)> fields;
    std::function<Values(const Ctx&)> random;
    std::function<Resolution(const Ctx&, const Input&)> make;
    std::function<std::vector<Preset>(const Ctx&)> presets{};
};
using Examples = std::map<std::string, Maker>;

void addFunctionExamples(Examples& examples);
void addNumberExamples(Examples& examples);
void addAlgebraExamples(Examples& examples);
void addDiscreteExamples(Examples& examples);
void addProgrammingExamples(Examples& examples);

[[noreturn]] inline void complain(const std::string& message) { throw std::invalid_argument(message); }

/// Um número como se escreve numa caixa.
inline std::string box(const Ctx& c, double v) {
    std::string s = c.lang.fmt(v, 4);
    for (std::size_t at; (at = s.find("−")) != std::string::npos;) s.replace(at, std::string("−").size(), "-");
    return s;
}

/// Vista que abrange os pontos dados, com folga.
inline void fit(Sketch& g, double x0, double x1, double y0, double y1) {
    g.cx = (x0 + x1) / 2;
    g.cy = (y0 + y1) / 2;
    g.span = std::max({(x1 - x0) * 1.4, (y1 - y0) * 2.2, 6.0});
}

/// Como `fit`, mas com os dois eixos em escalas independentes (valores de ordens diferentes).
inline void fitFree(Sketch& g, double x0, double x1, double y0, double y1) {
    g.cx = (x0 + x1) / 2;
    g.cy = (y0 + y1) / 2;
    g.span = std::max((x1 - x0) * 1.25, 1.0);
    g.spanY = std::max((y1 - y0) * 1.3, 1.0);
}

/// Tabela HTML simples.
std::string table(const std::vector<std::string>& head, const std::vector<std::vector<std::string>>& rows);
/// Bloco de código com os sinais do HTML protegidos.
std::string codeBlock(const std::string& source);

}  // namespace ml::detail
