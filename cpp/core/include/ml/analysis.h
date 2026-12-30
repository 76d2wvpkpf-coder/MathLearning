// O que se pode dizer de uma função num intervalo, para a vista de detalhes do gráfico (web/analise.js).
#pragma once
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ml {

struct Analysis {
    using Pairs = std::vector<std::pair<double, double>>;
    struct Piece {
        double lo = 0, hi = 0;
        bool leftPole = false, rightPole = false;
    };
    std::vector<Piece> domain;  // troços contínuos
    std::vector<double> poles, zeros, horizontal;
    Pairs maxima, minima, inflections;                     // (x; y)
    Pairs rising, falling, flat, positive, negative;       // intervalos
    Pairs oblique;                                         // (m; b) de y = mx + b
    double low, high;                                      // imagem; low > high se não houver
    std::optional<double> intercept;                       // f(0)
    std::string parity;                                    // "even", "odd" ou ""
};

/// Contas numéricas sobre f em [a, b].
Analysis analyse(const std::function<double(double)>& f, double a, double b, int n = 2000);
double slope(const std::function<double(double)>& f, double x);

}  // namespace ml
