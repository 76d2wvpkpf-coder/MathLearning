#include "ml/boolean.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <utility>

#include "ml/expr.h"

namespace ml {

struct BoolExpression::Node {
    char op = 'v';  // v variável, k constante, ! & | ^ > =
    char name = 0;
    bool value = false;
    std::shared_ptr<const Node> left, right;
};

namespace {

using Node = BoolExpression::Node;
using NodePtr = std::shared_ptr<const Node>;

/// Reduz todas as grafias aceites a um só carácter por operador.
std::string normalise(const std::string& text) {
    static const std::vector<std::pair<std::string, std::string>> spellings = {
        {"<->", "="}, {"↔", "="}, {"->", ">"}, {"→", ">"}, {"¬", "!"}, {"~", "!"}, {"∧", "&"}, {"&&", "&"},
        {"*", "&"}, {"·", "&"}, {"∨", "|"}, {"||", "|"}, {"+", "|"}, {"⊕", "^"}, {"’", "'"}, {" ", ""}};
    std::string out;
    for (std::size_t i = 0; i < text.size();) {
        const auto match = std::find_if(spellings.begin(), spellings.end(),
                                        [&](const auto& s) { return text.compare(i, s.first.size(), s.first) == 0; });
        if (match != spellings.end()) {
            out += match->second;
            i += match->first.size();
        } else {
            out += static_cast<char>(std::toupper(static_cast<unsigned char>(text[i++])));
        }
    }
    return out;
}

NodePtr make(char op, NodePtr left, NodePtr right = nullptr) {
    auto node = std::make_shared<Node>();
    node->op = op;
    node->left = std::move(left);
    node->right = std::move(right);
    return node;
}

class Parser {
public:
    explicit Parser(std::string text) : text_(std::move(text)) {}

    NodePtr run() {
        NodePtr node = level(0);
        if (at_ != text_.size()) fail();
        return node;
    }
    std::vector<char> variables() const { return {used_.begin(), used_.end()}; }

private:
    [[noreturn]] void fail() const { throw ParseError("expressão booleana inválida", at_); }
    char peek() const { return at_ < text_.size() ? text_[at_] : '\0'; }
    static bool startsAtom(char c) { return (c >= 'A' && c <= 'F') || c == '(' || c == '!' || c == '0' || c == '1'; }

    /// Da precedência mais baixa para a mais alta.
    NodePtr level(int depth) {
        static const char operators[] = {'=', '>', '|', '^'};
        if (depth == 4) return conjunction();
        NodePtr node = level(depth + 1);
        while (peek() == operators[depth]) {
            ++at_;
            node = make(operators[depth], node, level(depth + 1));
        }
        return node;
    }

    NodePtr conjunction() {
        NodePtr node = atom();
        while (peek() == '&' || startsAtom(peek())) {
            if (peek() == '&') ++at_;
            node = make('&', node, atom());
        }
        return node;
    }

    NodePtr atom() {
        NodePtr node;
        const char c = peek();
        if (c == '!') {
            ++at_;
            return make('!', atom());
        }
        if (c == '(') {
            ++at_;
            node = level(0);
            if (peek() != ')') fail();
            ++at_;
        } else if ((c >= 'A' && c <= 'F') || c == '0' || c == '1') {
            auto leaf = std::make_shared<Node>();
            if (c == '0' || c == '1') {
                leaf->op = 'k';
                leaf->value = c == '1';
            } else {
                leaf->name = c;
                used_.insert(c);
            }
            node = leaf;
            ++at_;
        } else {
            fail();
        }
        while (peek() == '\'') {
            ++at_;
            node = make('!', node);
        }
        return node;
    }

    std::string text_;
    std::size_t at_ = 0;
    std::set<char> used_;
};

bool eval(const Node& n, const std::vector<char>& variables, int row) {
    const auto left = [&] { return eval(*n.left, variables, row); };
    const auto right = [&] { return eval(*n.right, variables, row); };
    switch (n.op) {
    case 'k': return n.value;
    case 'v': {
        const auto index = std::find(variables.begin(), variables.end(), n.name) - variables.begin();
        return (row >> (variables.size() - 1 - index)) & 1;
    }
    case '!': return !left();
    case '&': return left() && right();
    case '|': return left() || right();
    case '^': return left() != right();
    case '>': return !left() || right();
    default: return left() == right();
    }
}

std::string tex(const Node& n, int up) {
    if (n.op == 'v') return std::string(1, n.name);
    if (n.op == 'k') return n.value ? "1" : "0";
    if (n.op == '!') return "\\overline{" + tex(*n.left, 0) + "}";
    const int level = n.op == '=' ? 1 : n.op == '>' ? 2 : n.op == '|' ? 3 : n.op == '^' ? 4 : 5;
    const char* symbol = level == 1 ? "\\leftrightarrow" : level == 2 ? "\\rightarrow" : level == 3 ? "\\lor" : level == 4 ? "\\oplus" : "\\land";
    const std::string text = tex(*n.left, level) + " " + symbol + " " + tex(*n.right, level + 1);
    return level < up ? "(" + text + ")" : text;
}

struct Implicant {
    int value = 0, mask = 0;  // mask: bits que já não importam
    bool covers(int minterm) const { return (minterm & ~mask) == value; }
    bool operator<(const Implicant& o) const { return std::pair(value, mask) < std::pair(o.value, o.mask); }
};

}  // namespace

BoolExpression BoolExpression::parse(const std::string& text) {
    Parser parser(normalise(text));
    BoolExpression expression;
    expression.root_ = parser.run();
    expression.variables_ = parser.variables();
    if (expression.variables_.size() > 4) throw ParseError("no máximo 4 variáveis", 0);
    return expression;
}

std::vector<bool> BoolExpression::truthTable() const {
    std::vector<bool> table;
    for (int row = 0; row < (1 << variables_.size()); ++row) table.push_back(eval(*root_, variables_, row));
    return table;
}

std::string BoolExpression::latex() const { return tex(*root_, 0); }

std::string minimise(const std::vector<char>& variables, const std::vector<int>& minterms) {
    const int bits = static_cast<int>(variables.size());
    if (minterms.empty()) return "0";
    if (static_cast<int>(minterms.size()) == 1 << bits) return "1";

    std::vector<Implicant> primes;
    std::set<Implicant> level;
    for (int m : minterms) level.insert({m, 0});
    while (!level.empty()) {
        std::set<Implicant> next, used;
        for (const auto& a : level)
            for (const auto& b : level) {
                const int difference = a.value ^ b.value;
                if (a.value < b.value && a.mask == b.mask && difference && !(difference & (difference - 1))) {
                    used.insert(a);
                    used.insert(b);
                    next.insert({a.value & ~difference, a.mask | difference});
                }
            }
        for (const auto& i : level)
            if (!used.count(i)) primes.push_back(i);
        level = std::move(next);
    }

    const auto literals = [bits](const Implicant& p) {
        int count = bits;
        for (int m = p.mask; m; m &= m - 1) --count;
        return count;
    };
    std::vector<Implicant> best, chosen;
    int bestCost = -1;
    // procura exaustiva da cobertura mais barata (há no máximo 16 mintermos)
    const auto search = [&](const auto& self, const std::vector<int>& left, int cost) -> void {
        if (bestCost >= 0 && cost >= bestCost) return;
        if (left.empty()) {
            best = chosen;
            bestCost = cost;
            return;
        }
        for (const auto& p : primes) {
            if (!p.covers(left.front())) continue;
            std::vector<int> rest;
            for (int m : left)
                if (!p.covers(m)) rest.push_back(m);
            chosen.push_back(p);
            self(self, rest, cost + 10 + literals(p));
            chosen.pop_back();
        }
    };
    search(search, minterms, 0);

    std::string out;
    for (const auto& p : best) {
        if (!out.empty()) out += " + ";
        for (int k = 0; k < bits; ++k) {
            const int bit = 1 << (bits - 1 - k);
            if (p.mask & bit) continue;
            if (!(p.value & bit)) out += "¬";
            out += variables[k];
        }
    }
    return out;
}

}  // namespace ml
