#pragma once
#include <QWidget>

#include "content.h"
#include "ml/cas.h"

class QVBoxLayout;

namespace app {

/// Os resultados de uma resolução: resposta, gráfico e passos.
void showCalculation(QVBoxLayout* out, const ml::Calculation& result, const ml::Lang& lang);
void showError(QVBoxLayout* out, const char* message);

/// «Calcular expressão»: a expressão passo a passo, mais os separadores de polinómios, matrizes e vetores.
QWidget* makeCalculator(const Content& content);

}  // namespace app
