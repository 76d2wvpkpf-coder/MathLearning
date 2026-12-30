#include "ml/material.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <numeric>
#include <stdexcept>

namespace ml::material {
namespace {

std::vector<Topic>& topics() {
    static std::vector<Topic> all;
    return all;
}

using Node = std::function<Value(const Env&)>;

Value number(double n) { return {n, {}, false}; }
Value text(std::string s) { return {0, std::move(s), true}; }
bool truthy(const Value& v) { return v.isText ? !v.text.empty() : v.number != 0 && !std::isnan(v.number); }

/// Como o String() do JavaScript para os números que aqui aparecem (no máximo 4 casas).
std::string plain(double v) {
    if (!std::isfinite(v)) return "?";
    double r = std::floor(v * 10000 + .5) / 10000;
    if (r == 0) r = 0;
    char buffer[64];
    std::snprintf(buffer, sizeof buffer, "%.4f", r);
    std::string s = buffer;
    s.erase(s.find_last_not_of('0') + 1);
    if (!s.empty() && (s.back() == '.' || s.back() == ',')) s.pop_back();
    std::replace(s.begin(), s.end(), ',', '.');
    return s == "-0" ? "0" : s;
}

double gcd(double a, double b) {
    long long x = std::llabs(std::llround(a)), y = std::llabs(std::llround(b));
    while (y) x = std::exchange(y, x % y);
    return static_cast<double>(x);
}

bool isPrime(double n) {
    if (n < 2 || n != std::floor(n)) return false;
    for (double d = 2; d * d <= n; ++d)
        if (std::fmod(n, d) == 0) return false;
    return true;
}

Value call(const std::string& name, const std::vector<Value>& args) {
    const auto at = [&](std::size_t i) { return i < args.size() ? args[i].number : 0.0; };
    const double a = at(0), b = at(1), degrees = std::acos(-1.0) / 180;
    if (name == "abs") return number(std::fabs(a));
    if (name == "sqrt") return number(std::sqrt(a));
    if (name == "floor") return number(std::floor(a));
    if (name == "ceil") return number(std::ceil(a));
    if (name == "round") return number(std::floor(a + .5));
    if (name == "min") return number(std::min(a, b));
    if (name == "max") return number(std::max(a, b));
    if (name == "sin") return number(std::sin(a * degrees));
    if (name == "cos") return number(std::cos(a * degrees));
    if (name == "gcd") return number(gcd(a, b));
    if (name == "lcm") return number(a && b ? std::fabs(a * b) / gcd(a, b) : 0);
    if (name == "isprime") return number(isPrime(a));
    if (name == "fr") {
        if (!b) return text("?");
        const double g = gcd(a, b) ? gcd(a, b) : 1, s = b < 0 ? -1 : 1, p = s * a / g, q = s * b / g;
        if (q == 1) return text(plain(p));
        return text(std::string(p < 0 ? "-" : "") + "\\frac{" + plain(std::fabs(p)) + "}{" + plain(q) + "}");
    }
    std::string out;
    if (name == "primes") {
        double n = a;
        for (double d = 2; n > 1 && d <= n; ++d) {
            int k = 0;
            while (std::fmod(n, d) == 0) n /= d, ++k;
            if (!k) continue;
            if (!out.empty()) out += " \\cdot ";
            out += plain(d);
            if (k > 1) out += "^{" + plain(k) + "}";
        }
        return text(out.empty() ? "1" : out);
    }
    if (name == "divs") {
        int count = 0;
        for (double d = 1; d <= a && count < 40; ++d)
            if (std::fmod(a, d) == 0) out += (count++ ? ",\\ " : "") + plain(d);
        return text(out);
    }
    if (name == "mults") {
        for (int i = 1; i <= std::min(12.0, b); ++i) out += (i > 1 ? ",\\ " : "") + plain(a * i);
        return text(out);
    }
    throw std::logic_error("expressão: função " + name);
}

/// Parte o texto em números, nomes, textos entre plicas e sinais.
std::vector<std::string> tokens(const std::string& s) {
    std::vector<std::string> out;
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    const auto letter = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; };
    for (std::size_t i = 0; i < s.size();) {
        const char c = s[i];
        std::size_t j = i + 1;
        if (c == ' ' || c == '\n' || c == '\t') {
            i = j;
            continue;
        }
        if (digit(c)) {
            while (j < s.size() && (digit(s[j]) || (s[j] == '.' && j + 1 < s.size() && digit(s[j + 1])))) ++j;
        } else if (letter(c)) {
            while (j < s.size() && (letter(s[j]) || digit(s[j]))) ++j;
        } else if (c == '\'') {
            const std::size_t end = s.find('\'', j);
            if (end != std::string::npos) j = end + 1;
        } else {
            const std::string two = s.substr(i, 2);
            if (two == "==" || two == "!=" || two == "<=" || two == ">=" || two == "||" || two == "&&") j = i + 2;
        }
        out.push_back(s.substr(i, j - i));
        i = j;
    }
    return out;
}

class Parser {
public:
    explicit Parser(const std::string& source) : source_(source), t_(tokens(source)) {}
    Node whole() {
        Node n = ternary();
        if (i_ < t_.size()) fail("sobra «" + t_[i_] + "»");
        return n;
    }

private:
    [[noreturn]] void fail(const std::string& why) const { throw std::logic_error("expressão: " + why + " em «" + source_ + "»"); }
    bool eat(const char* token) {
        if (i_ >= t_.size() || t_[i_] != token) return false;
        ++i_;
        return true;
    }
    void need(const char* token) {
        if (!eat(token)) fail(std::string("falta ") + token);
    }
    static Node binary(std::string op, Node left, Node right) {
        return [op, left, right](const Env& e) {
            const Value x = left(e), y = right(e);
            const double a = x.number, b = y.number;
            const bool texts = x.isText && y.isText;
            if (op == "+") return number(a + b);
            if (op == "-") return number(a - b);
            if (op == "*") return number(a * b);
            if (op == "/") return number(a / b);
            if (op == "%") return number(std::fmod(a, b));
            if (op == "==") return number(texts ? x.text == y.text : a == b);
            if (op == "!=") return number(texts ? x.text != y.text : a != b);
            if (op == "<") return number(a < b);
            if (op == ">") return number(a > b);
            if (op == "<=") return number(a <= b);
            if (op == ">=") return number(a >= b);
            if (op == "&&") return number(truthy(x) && truthy(y));
            return number(truthy(x) || truthy(y));
        };
    }
    Node level(std::initializer_list<const char*> ops, Node (Parser::*next)()) {
        Node a = (this->*next)();
        for (bool more = true; more;) {
            more = false;
            for (const char* op : ops)
                if (eat(op)) {
                    a = binary(op, a, (this->*next)());
                    more = true;
                    break;
                }
        }
        return a;
    }
    Node product() { return level({"*", "/", "%"}, &Parser::unary); }
    Node sum() { return level({"+", "-"}, &Parser::product); }
    Node compare() { return level({"==", "!=", "<=", ">=", "<", ">"}, &Parser::sum); }
    Node conjunction() { return level({"&&"}, &Parser::compare); }
    Node disjunction() { return level({"||"}, &Parser::conjunction); }
    Node ternary() {
        Node c = disjunction();
        if (!eat("?")) return c;
        Node a = ternary();
        need(":");
        Node b = ternary();
        return [c, a, b](const Env& e) { return truthy(c(e)) ? a(e) : b(e); };
    }
    Node unary() {
        if (eat("!")) {
            Node a = unary();
            return [a](const Env& e) { return number(!truthy(a(e))); };
        }
        if (eat("-")) {
            Node a = unary();
            return [a](const Env& e) { return number(-a(e).number); };
        }
        return power();
    }
    Node power() {
        Node a = primary();
        if (!eat("^")) return a;
        Node b = unary();
        return [a, b](const Env& e) { return number(std::pow(a(e).number, b(e).number)); };
    }
    Node primary() {
        if (i_ >= t_.size()) fail("acaba a meio");
        const std::string t = t_[i_++];
        if (t == "(") {
            Node a = ternary();
            need(")");
            return a;
        }
        if (t[0] >= '0' && t[0] <= '9') {
            // sem std::stod, que depende do idioma do sistema
            double v = 0, scale = 0;
            for (const char c : t) {
                if (c == '.') scale = 1;
                else v = v * 10 + (c - '0'), scale *= 10;
            }
            if (scale) v /= scale;
            return [v](const Env&) { return number(v); };
        }
        if (t[0] == '\'' && t.size() >= 2) {
            const std::string s = t.substr(1, t.size() - 2);
            return [s](const Env&) { return text(s); };
        }
        if (t == "pi") return [](const Env&) { return number(std::acos(-1.0)); };
        if (eat("(")) {
            std::vector<Node> args;
            if (!eat(")")) {
                do args.push_back(ternary());
                while (eat(","));
                need(")");
            }
            return [t, args](const Env& e) {
                std::vector<Value> values;
                for (const Node& a : args) values.push_back(a(e));
                return call(t, values);
            };
        }
        return [t](const Env& e) {
            const auto found = e.find(t);
            if (found == e.end()) throw std::logic_error("expressão: falta o valor de " + t);
            return found->second;
        };
    }

    std::string source_;
    std::vector<std::string> t_;
    std::size_t i_ = 0;
};

const Node& compiled(const std::string& expression) {
    static std::map<std::string, Node> cache;
    auto found = cache.find(expression);
    if (found == cache.end()) found = cache.emplace(expression, Parser(expression).whole()).first;
    return found->second;
}

}  // namespace

void set(std::vector<Topic> list) { topics() = std::move(list); }

const Topic* find(const std::string& id) {
    for (const Topic& t : topics())
        if (t.id == id) return &t;
    return nullptr;
}

Value evaluate(const std::string& expression, const Env& env) { return compiled(expression)(env); }

std::string fill(const std::string& source, const Env& env, bool comma) {
    static const std::string open = "⟨", close = "⟩";
    std::string out;
    bool math = false;
    for (std::size_t i = 0; i < source.size();) {
        if (source[i] == '$') {
            math = !math;
            out += source[i++];
            continue;
        }
        const std::size_t end = source.compare(i, open.size(), open) == 0 ? source.find(close, i + open.size()) : std::string::npos;
        if (end == std::string::npos) {
            out += source[i++];
            continue;
        }
        const Value v = evaluate(source.substr(i + open.size(), end - i - open.size()), env);
        std::string s = v.isText ? v.text : plain(v.number);
        if (!v.isText) {
            const std::size_t dot = s.find('.');
            if (comma && dot != std::string::npos) s.replace(dot, 1, math ? "{,}" : ",");
            if (!math && s[0] == '-') s.replace(0, 1, "−");
        }
        out += s;
        i = end + close.size();
    }
    return out;
}

Env environment(const Env& start, const Pairs& definitions) {
    Env env = start;
    for (const auto& [name, expression] : definitions) env[name] = evaluate(expression, env);
    return env;
}

}  // namespace ml::material
