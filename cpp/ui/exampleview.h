#pragma once
#include <QWidget>
#include <random>

#include "content.h"

namespace app {

/// Cria o separador «Exemplo»: escrevem-se os valores e vê-se a resolução passo a passo.
QWidget* makeExample(const Content& content, const QString& topic, std::mt19937& random);

}  // namespace app
