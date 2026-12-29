#pragma once
#include <memory>
#include <string>
#include <vector>

namespace ml {

/// Expressão booleana: ¬ ! ~ ' (não), ∧ & * (e), ∨ | + (ou), ⊕ ^ (xor), -> →, <-> ↔.
/// Variáveis A–F (no máximo 4); letras coladas significam "e": AB = A∧B.
class BoolExpression {
public:
    static BoolExpression parse(const std::string& text);  // lança ParseError

    const std::vector<char>& variables() const { return variables_; }
    /// Uma linha por combinação; a primeira variável é o bit mais significativo.
    std::vector<bool> truthTable() const;
    /// A expressão escrita em LaTeX, só com os parênteses necessários.
    std::string latex() const;

    struct Node;

private:
    std::shared_ptr<const Node> root_;
    std::vector<char> variables_;
};

/// Soma de produtos mínima (Quine–McCluskey). Ex.: "AB + ¬C"; "0" ou "1" se for constante.
std::string minimise(const std::vector<char>& variables, const std::vector<int>& minterms);

}  // namespace ml
