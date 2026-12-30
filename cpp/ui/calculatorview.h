#pragma once
#include <QWidget>

#include "content.h"

namespace app {

/// «Calcular expressão»: escrever, ver como fica no caderno e a resolução passo a passo.
QWidget* makeCalculator(const Content& content);

}  // namespace app
