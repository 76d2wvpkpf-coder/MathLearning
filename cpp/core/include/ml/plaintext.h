// «Escrever em texto»: passa o que se escreve numa linha (x^3, raiz(x), integral(x; 0; 2)…)
// para a escrita que a caixa e a calculadora entendem (x^3, √(x), int(x; 0; 2)).
#pragma once
#include <array>
#include <string>
#include <vector>

namespace ml {

std::string fromPlainText(const std::string& text);

/// Uma fórmula em LaTeX escrita numa linha, para copiar: \frac{x+1}{2} → (x+1)/2.
std::string latexToPlain(const std::string& latex);

/// Um texto da aplicação (HTML com fórmulas entre $…$) tal como se copia.
std::string readableText(const std::string& html);

/// Uma sugestão enquanto se escreve: o que o botão mostra e como o texto fica.
struct Suggestion {
    std::string label, next;
};
/// Completa o nome que vai a meio, propõe o que costuma vir a seguir e vai buscar ao histórico.
std::vector<Suggestion> suggest(const std::string& written, const std::vector<std::string>& history = {});

/// Um exemplo do glossário: o que se escreve e o que é, em português, inglês e espanhol.
struct GlossaryEntry {
    const char* source;
    std::array<const char*, 3> what;
};
struct GlossaryGroup {
    std::array<const char*, 3> title;
    std::vector<GlossaryEntry> entries;
};
const std::vector<GlossaryGroup>& glossary();

}  // namespace ml
