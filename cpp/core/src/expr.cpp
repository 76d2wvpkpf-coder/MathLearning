#include "ml/expr.h"

#include <cctype>
#include <cmath>
#include <limits>

namespace ml {

struct Expression::Node {
    enum class Kind { Number, Variable, Negate, Add, Subtract, Multiply, Divide, Power, Function };
    Kind kind = Kind::Number;
    double number = 0;
    std::string name;
    std::shared_ptr<const Node> left, right;
};

namespace {

using Node = Expression::Node;
using NodePtr = std::shared_ptr<const Node>;

NodePtr make(Node::Kind kind, NodePtr left = nullptr, NodePtr right = nullptr) {
    auto node = std::make_shared<Node>();
    node->kind = kind;
    node->left = std::move(left);
    node->right = std::move(right);
    return node;
}

/// Analisador descendente recursivo: soma → produto → sinal → potência → átomo.
class Parser {
public:
    explicit Parser(const std::string& text) : text_(text) {}

    NodePtr run() {
        NodePtr node = sum();
        if (peek() != '\0') fail("carácter inesperado");
        return node;
    }

private:
    [[noreturn]] void fail(const std::string& what) const { throw ParseError(what, at_); }

    char peek() {
        while (at_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[at_]))) ++at_;
        return at_ < text_.size() ? text_[at_] : '\0';
    }

    bool accept(char c) {
        if (peek() != c) return false;
        ++at_;
        return true;
    }

    NodePtr sum() {
        NodePtr node = product();
        for (;;) {
            if (accept('+')) node = make(Node::Kind::Add, node, product());
            else if (accept('-')) node = make(Node::Kind::Subtract, node, product());
            else return node;
        }
    }

    NodePtr product() {
        NodePtr node = signedPower();
        for (;;) {
            const char c = peek();
            if (accept('*')) node = make(Node::Kind::Multiply, node, signedPower());
            else if (accept('/')) node = make(Node::Kind::Divide, node, signedPower());
            else if (std::isalnum(static_cast<unsigned char>(c)) || c == '(')  // 2x, 3(x+1)
                node = make(Node::Kind::Multiply, node, signedPower());
            else return node;
        }
    }

    NodePtr signedPower() {  // -x^2 é -(x^2)
        if (accept('-')) return make(Node::Kind::Negate, signedPower());
        if (accept('+')) return signedPower();
        NodePtr base = atom();
        if (accept('^')) return make(Node::Kind::Power, base, signedPower());
        return base;
    }

    NodePtr atom() {
        const char c = peek();
        if (accept('(')) {
            NodePtr node = sum();
            if (!accept(')')) fail("falta fechar um parêntese");
            return node;
        }
        if (accept('|')) {
            NodePtr node = sum();
            if (!accept('|')) fail("falta fechar o módulo");
            return function("abs", node);
        }
        if (std::isdigit(static_cast<unsigned char>(c)) || c == '.') return number();
        if (std::isalpha(static_cast<unsigned char>(c))) return name();
        fail("falta um número ou uma variável");
    }

    NodePtr number() {
        double value = 0, scale = 1;
        bool point = false, digits = false;
        for (; at_ < text_.size(); ++at_) {
            const char c = text_[at_];
            if (std::isdigit(static_cast<unsigned char>(c))) {
                digits = true;
                value = value * 10 + (c - '0');
                if (point) scale *= 10;
            } else if (c == '.' && !point) {
                point = true;
            } else {
                break;
            }
        }
        if (!digits) fail("número inválido");
        auto node = std::make_shared<Node>();
        node->number = value / scale;
        return node;
    }

    NodePtr name() {
        for (const char* f : {"sqrt", "sin", "cos", "tan", "abs", "log", "exp", "ln"}) {
            const std::string fn = f;
            if (text_.compare(at_, fn.size(), fn) == 0) {
                at_ += fn.size();
                if (peek() != '(' && peek() != '|') fail("a função precisa de parênteses");
                return function(fn, atom());
            }
        }
        auto node = std::make_shared<Node>();
        if (text_.compare(at_, 2, "pi") == 0) {
            at_ += 2;
            node->number = std::acos(-1.0);
        } else if (text_[at_] == 'e') {
            ++at_;
            node->number = std::exp(1.0);
        } else {
            node->kind = Node::Kind::Variable;
            node->name = std::string(1, text_[at_++]);
        }
        return node;
    }

    static NodePtr function(const std::string& name, NodePtr argument) {
        auto node = std::make_shared<Node>();
        node->kind = Node::Kind::Function;
        node->name = name;
        node->left = std::move(argument);
        return node;
    }

    const std::string& text_;
    std::size_t at_ = 0;
};

double eval(const Node& node, const Variables& variables) {
    constexpr double undefined = std::numeric_limits<double>::quiet_NaN();
    const auto left = [&] { return eval(*node.left, variables); };
    const auto right = [&] { return eval(*node.right, variables); };
    switch (node.kind) {
    case Node::Kind::Number: return node.number;
    case Node::Kind::Variable: {
        const auto found = variables.find(node.name);
        return found == variables.end() ? undefined : found->second;
    }
    case Node::Kind::Negate: return -left();
    case Node::Kind::Add: return left() + right();
    case Node::Kind::Subtract: return left() - right();
    case Node::Kind::Multiply: return left() * right();
    case Node::Kind::Divide: {
        const double divisor = right();
        return divisor == 0 ? undefined : left() / divisor;
    }
    case Node::Kind::Power: return std::pow(left(), right());
    case Node::Kind::Function: {
        const double x = left();
        if (node.name == "sin") return std::sin(x);
        if (node.name == "cos") return std::cos(x);
        if (node.name == "tan") return std::tan(x);
        if (node.name == "abs") return std::fabs(x);
        if (node.name == "exp") return std::exp(x);
        if (node.name == "sqrt") return x < 0 ? undefined : std::sqrt(x);
        if (node.name == "ln") return x <= 0 ? undefined : std::log(x);
        return x <= 0 ? undefined : std::log10(x);
    }
    }
    return undefined;
}

}  // namespace

Expression Expression::parse(const std::string& text) { return Expression(Parser(text).run()); }

double Expression::evaluate(const Variables& variables) const { return eval(*root_, variables); }

}  // namespace ml
