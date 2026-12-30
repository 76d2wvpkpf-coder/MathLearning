#pragma once
#include <string>

namespace ml {

/// Uma fórmula em LaTeX dita por extenso, no idioma `code` (pt-PT, pt-BR, en, es).
std::string speakMath(const std::string& latex, const std::string& code);

/// Um texto da aplicação (HTML com fórmulas entre $…$) tal como se lê em voz alta.
std::string speakText(const std::string& html, const std::string& code);

}  // namespace ml
