#pragma once
#include "ml/lang.h"

namespace app {

class Graph;

/// O gráfico sozinho, a ocupar a janela toda, com tudo o que ajuda a lê-lo (web/analise.js).
void showDetails(Graph* source, const ml::Lang& lang);

}  // namespace app
