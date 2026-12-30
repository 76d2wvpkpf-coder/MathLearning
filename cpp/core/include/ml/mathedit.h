// A expressão como se escreve no caderno: frações, potências e raízes com «caixas» por onde o
// cursor anda. Não sabe nada de ecrãs; o desenho está em ui/mathedit.cpp.
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "ml/lang.h"

namespace ml {

struct MathItem {
    enum class Kind { Text, Fraction, Power, Root, CubeRoot, Abs, Group, Sub, Mark };
    Kind kind = Kind::Text;
    std::string text{};              // um só carácter (UTF-8), quando kind == Text
    std::vector<MathItem> first{};   // o conteúdo; na fração, o numerador
    std::vector<MathItem> second{};  // o denominador
    int boxes() const { return kind == Kind::Text || kind == Kind::Mark ? 0 : kind == Kind::Fraction ? 2 : 1; }
    std::vector<MathItem>& slot(int n) { return n ? second : first; }
    const std::vector<MathItem>& slot(int n) const { return n ? second : first; }
};

using MathRow = std::vector<MathItem>;

/// O que quer dizer o símbolo na posição `at` da linha (para as legendas), no idioma pedido.
std::string symbolName(const MathRow& row, std::size_t at, const Lang& lang);

/// Um passo para dentro de uma caixa: o elemento da linha e qual das suas caixas.
struct MathStep {
    std::size_t item;
    int slot;
    bool operator==(const MathStep& o) const { return item == o.item && slot == o.slot; }
};

class MathEditor {
public:
    /// Lê texto escrito em linha, como "(x + 1)/(x − 2)" ou "√(x² + 1)".
    void set(const std::string& text);
    /// O texto em linha que a calculadora entende.
    std::string text() const;
    bool empty() const { return root_.empty(); }
    void clear();

    /// Escreve um carácter: «/» faz uma fração, «^» uma potência, o espaço sai da caixa.
    void type(const std::string& character);
    /// Mete um pedaço já feito (uma tecla do teclado matemático ou o que se cola); «¦» marca onde fica o cursor.
    void insert(const std::string& piece);
    void backspace();
    void forwardDelete();
    void left();
    void right();
    void up();    // para o numerador
    void down();  // para o denominador
    void home();
    void end();
    void place(const std::vector<MathStep>& path, std::size_t position);

    const MathRow& root() const { return root_; }
    const std::vector<MathStep>& path() const { return path_; }
    std::size_t position() const { return pos_; }

private:
    MathRow& row();
    MathRow& rowAt(std::size_t depth);
    void open(MathItem item);  // mete uma caixa e põe o cursor dentro
    bool leave(MathItem::Kind kind);

    MathRow root_;
    std::vector<MathStep> path_;
    std::size_t pos_ = 0;
};

}  // namespace ml
