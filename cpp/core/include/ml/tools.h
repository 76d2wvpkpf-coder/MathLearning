// Os separadores de «Calcular expressão»: polinómios, matrizes e vetores, com frações exatas
// (o equivalente a web/ferramentas.js).
#pragma once
#include <string>
#include <vector>

#include "ml/cas.h"

namespace ml {

using Cells = std::vector<std::vector<std::string>>;  // o que está escrito em cada célula

/// Operações: sum, dif, mul, div, roots, val, der. Lançam std::invalid_argument.
Calculation polynomialTool(const std::string& op, const std::string& p, const std::string& q, const std::string& a, const Lang& lang);
/// Operações: sum, dif, mul, k, t, det, inv, rank, sys.
Calculation matrixTool(const std::string& op, const Cells& a, const Cells& b, const std::vector<std::string>& column,
                       const std::string& k, const Lang& lang);
/// Operações: sum, dif, k, dot, cross, norm, ang, proj.
Calculation vectorTool(const std::string& op, const std::vector<std::string>& u, const std::vector<std::string>& v,
                       const std::string& k, const Lang& lang);

}  // namespace ml
