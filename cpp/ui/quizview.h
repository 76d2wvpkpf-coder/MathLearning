#pragma once
#include <QWidget>
#include <random>

#include "content.h"

namespace app {

/// Cria o separador «Teste» do tema, com perguntas geradas pelo core.
QWidget* makeQuiz(const Content& content, const QString& topic, std::mt19937& random);

}  // namespace app
