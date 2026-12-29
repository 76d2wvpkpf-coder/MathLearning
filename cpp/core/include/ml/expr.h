#pragma once
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

namespace ml {

/// Erro de leitura de uma expressão; `position` é o índice do carácter onde falhou.
class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& what, std::size_t position) : std::runtime_error(what), position(position) {}
    std::size_t position;
};

using Variables = std::map<std::string, double>;

/// Uma expressão já analisada (árvore), pronta a ser avaliada muitas vezes.
///
/// Aceita + - * / ^, parênteses, |x|, multiplicação implícita (2x, 3(x+1)),
/// as constantes pi e e, e as funções sin, cos, tan, sqrt, abs, ln, log e exp.
class Expression {
public:
    static Expression parse(const std::string& text);
    /// Devolve NaN onde a função não está definida (por exemplo, sqrt(-1)).
    double evaluate(const Variables& variables) const;

    struct Node;

private:
    explicit Expression(std::shared_ptr<const Node> root) : root_(std::move(root)) {}
    std::shared_ptr<const Node> root_;
};

}  // namespace ml
