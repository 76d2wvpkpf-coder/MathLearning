// O motor simbólico por dentro. Cada ficheiro desta pasta trata de uma parte.
#pragma once
#include <complex>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "ml/cas.h"

namespace ml::cas {

struct Node;
using Expr = std::shared_ptr<const Node>;

enum class Kind { Num, X, Const, Neg, Add, Sub, Mul, Div, Pow, Fn, Comb, Complex };

struct Node {
    Kind kind = Kind::Num;
    double v = 0;               // Num: o valor; Fn "logb": a base
    std::string name;           // Fn: a função; Const: "e", "pi" ou "i"
    std::complex<double> z{};   // Complex: um resultado já calculado
    Expr a{}, b{};
};

Expr num(double v);
Expr variable();
Expr constant(const std::string& name);
Expr bin(Kind kind, Expr a, Expr b);
Expr neg(Expr a);
Expr fn(const std::string& name, Expr a, double base = 0);
Expr value(std::complex<double> z);

bool hasX(const Expr& n);
int countX(const Expr& n);
bool some(const Expr& n, const std::function<bool(const Node&)>& test);
bool same(const Expr& a, const Expr& b);
double eval(const Expr& n, double x);
std::optional<std::pair<double, double>> ratio(double v, int maxQ = 1000);  // p/q
double clean(double v);
std::vector<double> uniq(std::vector<double> values);
std::vector<double> scan(const std::function<double(double)>& f, double lo = -60, double hi = 60, int n = 24000);
Expr simplify(const Expr& n);
Expr tidy(const Expr& n);

/// Um polinómio: coeficientes do grau maior para o menor.
using Poly = std::vector<double>;
struct Rational {
    Poly p, q;
};
std::optional<Poly> toPoly(const Expr& n);
std::optional<Rational> toRat(const Expr& n);
double polyValue(const Poly& p, double x);

struct Condition {
    Expr arg;
    int op;  // 0: ≠ 0;  1: > 0;  2: ≥ 0
    std::string tex;
};
struct Interval {
    double a, b;
    bool closedA = false, closedB = false;
};
struct Domain {
    std::vector<Condition> conditions;
    std::vector<Interval> list;
    std::vector<double> breaks;
    bool periodic = false;
    std::string tex;
};
struct Roots {
    std::vector<double> sols;
    std::optional<std::pair<double, double>> complex;  // parte real e imaginária
    bool all = false, numeric = false;
};
struct Periodic {
    double period = 0;
    std::vector<double> bases;
};
struct Solution {
    std::vector<std::string> steps;
    std::vector<double> sols;
    std::string answer;
    std::optional<Periodic> periodic;
    bool numeric = false, all = false;
    std::vector<Interval> list{};  // nas inequações
};
struct RuleUse {
    std::string name, rule, from, to;
};

/// O que foi escrito, já lido.
struct Input {
    enum class Type { Expression, Function, Equation, Inequation, Derivative, Integral, DefiniteIntegral, Limit, Sum };
    Type type = Type::Expression;
    Expr lhs, rhs;
    std::string relation;  // "=", "<", ">", "≤" ou "≥"
    double a = 0, b = 0;   // limites do integral ou do somatório; ponto do limite
    int side = 0;          // limite lateral
    std::string var = "x";
};

/// As operações que precisam do idioma: erros, fórmulas escritas e explicações.
class Engine {
public:
    explicit Engine(const Lang& lang) : lang(lang) {}
    const Lang& lang;
    std::string varName = "x";  // o somatório escreve n ou k

    std::string tr(const std::string& key, std::initializer_list<std::string> values = {}) const { return lang.tr(key, values); }
    std::string T(double v, int decimals = 3) const { return lang.T(v, decimals); }
    [[noreturn]] void fail(const std::string& message) const { throw std::invalid_argument(message); }

    // parse.cpp
    Input parse(const std::string& text) const;

    // write.cpp
    std::string nice(double v) const;
    std::string equals(double v, const std::string& name = "x") const;
    bool isExact(double v) const;
    std::string tex(const Expr& n) const;
    std::string polyTex(const Poly& p) const;
    std::string intervalTex(const std::vector<Interval>& list) const;
    std::string preview(const Input& input);

    // derive.cpp
    Expr derive(const Expr& n, std::vector<RuleUse>* log = nullptr) const;

    // solve.cpp
    Roots solvePoly(Poly p, std::vector<std::string>& steps) const;
    Solution solve(const Expr& lhs, const Expr& rhs) const;
    Solution solveInequation(const Expr& lhs, const Expr& rhs, const std::string& op) const;
    std::vector<Condition> conditions(const Expr& n) const;
    Domain domain(const Expr& n) const;

    // ops.cpp
    struct Primitive {
        Expr F;
        std::vector<std::string> rules;
    };
    std::optional<Primitive> antiderivative(const Expr& f) const;
    struct Value {
        std::vector<std::string> steps;
        std::string answer;
        std::optional<double> value;
    };
    Value limit(const Expr& f, double a, int side) const;
    Value sum(const Expr& f, double a, double b);

    // complex.cpp
    void solveComplex(const Input& input, Calculation& out) const;
    std::complex<double> evalComplex(const Expr& n, std::complex<double> x = {}) const;

private:
    Expr parseExpression(const std::string& text, const std::string& variables) const;
    std::optional<std::vector<double>> isolate(const Expr& u, double v, std::vector<std::string>& steps,
                                               std::optional<Periodic>& periodic, int depth) const;
    std::string surdRoot(double a, double b, double d, double v, const std::string& name) const;
};

}  // namespace ml::cas
