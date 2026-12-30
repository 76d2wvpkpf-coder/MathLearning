#pragma once
#include <QWidget>
#include <functional>
#include <random>

#include "content.h"

namespace app {

/// Cria o separador «Teste» do tema, com perguntas geradas pelo core.
/// Com o tema "teste-geral", doze perguntas de temas diferentes. `recorded` avisa que há um novo melhor resultado.
QWidget* makeQuiz(const Content& content, const QString& topic, std::mt19937& random, std::function<void()> recorded = {});

/// O melhor resultado guardado, em percentagem; -1 se ainda não houve teste.
int bestScore(const QString& topic);

}  // namespace app
