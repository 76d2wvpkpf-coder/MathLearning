// Que parte do gráfico se reflete na reta y = x para desenhar a função inversa (web/inversa.js).
#pragma once
#include <functional>
#include <optional>
#include <string>
#include <utility>

namespace ml {

enum class Branch { None, Last, Centre };

/// O ramo que o tema inverte quando a função repete valores; None se o tema não mostra a inversa.
Branch inverseBranch(const std::string& topic);

/// Intervalo onde a função só cresce ou só decresce: o último (à direita) ou o que contém o zero.
/// Vazio se a função for constante. Os extremos podem ser infinitos.
std::optional<std::pair<double, double>> invertibleBranch(const std::function<double(double)>& f, Branch mode);

}  // namespace ml
