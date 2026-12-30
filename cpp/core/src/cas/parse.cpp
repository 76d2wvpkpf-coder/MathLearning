// Ler o que foi escrito: «x² − 4», «d/dx(x^3)», «int(x^2; 0; 2)», «lim(sin(x)/x; 0)», «sum(n^2; 1; 5)».
#include <algorithm>
#include <cmath>
#include <limits>

#include "engine.h"

namespace ml::cas {
namespace {

// marcas de um só byte para os sinais que ocupam vários
constexpr char degree = '\x01', lessEqual = '\x02', greaterEqual = '\x03', infinity = '\x04';

void replaceAll(std::string& text, const std::string& from, const std::string& to) {
    for (std::size_t at = 0; (at = text.find(from, at)) != std::string::npos; at += to.size()) text.replace(at, from.size(), to);
}

bool digit(const std::string& s, std::size_t i) { return i < s.size() && s[i] >= '0' && s[i] <= '9'; }

std::string normalize(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    // «C(5; 2)» é uma combinação (o «c(» de «sec(» fica como está)
    for (std::size_t i = 0; (i = s.find("c(", i)) != std::string::npos; i += 2)
        if (i == 0 || !std::isalpha(static_cast<unsigned char>(s[i - 1]))) s.insert(i + 1, "omb");
    static const std::pair<const char*, const char*> words[] = {
        {"sin⁻¹", "asin"}, {"sen⁻¹", "asin"}, {"cos⁻¹", "acos"}, {"tan⁻¹", "atan"}, {"tg⁻¹", "atan"},
        {"−", "-"},        {"–", "-"},        {"π", "pi"},       {"·", "*"},        {"×", "*"},
        {"∙", "*"},        {"÷", "/"},        {":", "/"},        {"√", "sqrt"},     {"∛", "cbrt"},
        {"<=", "≤"},       {">=", "≥"},       {"->", "→"},       {"∫", "int"},      {"Σ", "sum"}, {"σ", "sum"}};
    for (const auto& [from, to] : words) replaceAll(s, from, to);
    replaceAll(s, "°", std::string(1, degree));
    replaceAll(s, "≤", std::string(1, lessEqual));
    replaceAll(s, "≥", std::string(1, greaterEqual));
    replaceAll(s, "∞", std::string(1, infinity));
    for (std::size_t i = 1; i + 1 < s.size(); ++i)  // vírgula decimal
        if (s[i] == ',' && digit(s, i - 1) && digit(s, i + 1)) s[i] = '.';
    // índices (base do logaritmo) e expoentes escritos em pequeno
    static const char* sub[] = {"₀", "₁", "₂", "₃", "₄", "₅", "₆", "₇", "₈", "₉"};
    static const char* sup[] = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹", "⁻", "ⁿ", "ˣ"};
    static const char* plain[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "-", "n", "x"};
    std::string out;
    bool inSub = false, inSup = false;
    for (std::size_t i = 0; i < s.size();) {
        int found = -1;
        bool isSub = false;
        std::size_t length = 1;
        for (int k = 0; k < 10 && found < 0; ++k)
            if (s.compare(i, std::string(sub[k]).size(), sub[k]) == 0) found = k, isSub = true, length = std::string(sub[k]).size();
        for (int k = 0; k < 13 && found < 0; ++k)
            if (s.compare(i, std::string(sup[k]).size(), sup[k]) == 0) found = k, length = std::string(sup[k]).size();
        if (inSup && (found < 0 || isSub)) out += ')', inSup = false;
        if (found < 0) {
            out += s[i];
            inSub = false;
        } else if (isSub) {
            if (!inSub) out += '_';
            inSub = true;
            out += plain[found];
        } else {
            if (!inSup) out += "^(";
            inSup = true;
            inSub = false;
            out += plain[found];
        }
        i += length;
    }
    if (inSup) out += ')';
    const auto first = out.find_first_not_of(" \t\n"), last = out.find_last_not_of(" \t\n");
    return first == std::string::npos ? "" : out.substr(first, last - first + 1);
}

struct Token {
    char kind;  // 'n' número, 'x', 'c' constante, 'f' função, ou o próprio sinal
    double v = 0;
    std::string name;
};

const char* const names[] = {"comb", "sinh", "senh", "cosh", "tanh", "tgh", "cosec", "cotg", "cot", "sec", "csc",
                             "arcsin", "arccos", "arctan", "arcsen", "arctg", "asin", "acos", "atan", "sqrt", "cbrt",
                             "raiz", "sin", "sen", "cos", "tan", "tg", "log", "ln", "abs", "exp", "pi"};
const std::pair<const char*, const char*> aliases[] = {
    {"arcsin", "asin"}, {"arcsen", "asin"}, {"arccos", "acos"}, {"arctan", "atan"}, {"arctg", "atan"}, {"raiz", "sqrt"},
    {"sen", "sin"},     {"tg", "tan"},      {"senh", "sinh"},   {"tgh", "tanh"},    {"cosec", "csc"},  {"cotg", "cot"}};

std::size_t utf8Length(unsigned char c) { return c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }

/// Os argumentos de «nome(a; b; c)», se o texto for exatamente isso.
std::optional<std::vector<std::string>> call(const std::string& s, const std::string& name) {
    if (s.compare(0, name.size(), name) != 0) return std::nullopt;
    std::size_t i = name.size();
    while (i < s.size() && s[i] == ' ') ++i;
    if (i >= s.size() || s[i] != '(') return std::nullopt;
    std::vector<std::string> args{""};
    int depth = 0;
    for (; i < s.size(); ++i) {
        const char c = s[i];
        if (c == '(' && depth++ == 0) continue;
        if (c == ')' && --depth == 0) break;
        if (c == ';' && depth == 1) args.emplace_back();
        else args.back() += c;
    }
    if (depth != 0 || i + 1 != s.size()) return std::nullopt;
    return args;
}

}  // namespace

Expr Engine::parseExpression(const std::string& source, const std::string& variables) const {
    std::vector<Token> tk;
    for (std::size_t i = 0; i < source.size();) {
        const char c = source[i];
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
            continue;
        }
        if (digit(source, i) || (c == '.' && digit(source, i + 1))) {
            double value = 0, scale = 1;
            bool point = false;
            for (; digit(source, i) || (i < source.size() && source[i] == '.' && !point); ++i) {
                if (source[i] == '.') {
                    point = true;
                    continue;
                }
                value = value * 10 + (source[i] - '0');
                if (point) scale *= 10;
            }
            tk.push_back({'n', value / scale});
            continue;
        }
        const auto name = std::find_if(std::begin(names), std::end(names),
                                       [&](const char* w) { return source.compare(i, std::string(w).size(), w) == 0; });
        if (name != std::end(names)) {
            std::string word = *name;
            i += word.size();
            for (const auto& [from, to] : aliases)
                if (word == from) {
                    word = to;
                    break;
                }
            tk.push_back({word == "pi" ? 'c' : 'f', 0, word});
            continue;
        }
        if (variables.find(c) != std::string::npos) tk.push_back({'x'});
        else if (c == 'e' || c == 'i') tk.push_back({'c', 0, std::string(1, c)});
        else if (std::string("+-*/^()|_!;").find(c) != std::string::npos || c == degree) tk.push_back({c});
        else if (c == 'y' || c == 't' || c == 'x') fail(tr("Usa x como variável."));
        else {
            std::size_t end = i;
            for (int k = 0; k < 6 && end < source.size(); ++k) end += utf8Length(static_cast<unsigned char>(source[end]));
            fail(tr("Não reconheço «⟨0⟩».", {source.substr(i, end - i)}));
        }
        ++i;
    }
    if (tk.empty()) fail(tr("Escreve uma expressão, por exemplo x² − 4."));

    std::size_t i = 0;
    int bars = 0, depth = 0;
    const auto peek = [&]() -> char { return i < tk.size() ? tk[i].kind : '\0'; };
    const auto close = [&](char k) {
        if (peek() == k) ++i;
        else if (i < tk.size() || k == '|') fail(tr("Falta «⟨0⟩».", {std::string(1, k)}));
    };
    const auto starts = [&] {
        const char k = peek();
        return k == 'n' || k == 'x' || k == 'c' || k == 'f' || k == '(' || (k == '|' && !bars);
    };
    const auto deeper = [&] {
        if (++depth > 200) fail(tr("A expressão é demasiado complicada."));
    };
    std::function<Expr()> sum, product, unary, power, primary;
    sum = [&] {
        Expr a = product();
        while (peek() == '+' || peek() == '-') {
            const char op = tk[i++].kind;
            a = bin(op == '+' ? Kind::Add : Kind::Sub, a, product());
        }
        return a;
    };
    product = [&] {
        Expr a = unary();
        for (;;) {
            if (peek() == '*') ++i, a = bin(Kind::Mul, a, unary());
            else if (peek() == '/') ++i, a = bin(Kind::Div, a, unary());
            else if (starts()) a = bin(Kind::Mul, a, power());
            else return a;
        }
    };
    unary = [&]() -> Expr {
        if (peek() == '-' || peek() == '+') {
            deeper();
            const bool minus = tk[i++].kind == '-';
            Expr inner = unary();
            --depth;
            return minus ? neg(inner) : inner;
        }
        return power();
    };
    power = [&] {
        Expr b = primary();
        while (peek() == degree || peek() == '!')
            b = tk[i++].kind == '!' ? fn("fact", b) : bin(Kind::Div, bin(Kind::Mul, b, constant("pi")), num(180));
        if (peek() == '^') {
            ++i;
            deeper();
            Expr result = bin(Kind::Pow, b, unary());
            --depth;
            return result;
        }
        return b;
    };
    primary = [&]() -> Expr {
        if (i >= tk.size()) fail(tr("A expressão está incompleta."));
        const Token t = tk[i++];
        deeper();
        Expr r;
        if (t.kind == 'n') r = num(t.v);
        else if (t.kind == 'x') r = variable();
        else if (t.kind == 'c') r = constant(t.name);
        else if (t.kind == '(') r = sum(), close(')');
        else if (t.kind == '|') ++bars, r = fn("abs", sum()), close('|'), --bars;
        else if (t.kind == 'f' && t.name == "comb") {
            const auto missing = [&] { fail(tr("Falta um dos números da combinação.")); };
            if (peek() != '(') missing();
            ++i;
            const Expr a = sum();
            if (peek() == ';') ++i;
            else {
                close(')');
                if (peek() != '(') missing();
                ++i;
            }
            const Expr b = sum();
            close(')');
            r = bin(Kind::Comb, a, b);
        } else if (t.kind == 'f') {
            std::string name = t.name;
            double base = 0;
            Expr exponent;
            if (name == "log" && peek() == '_') {
                ++i;
                if (peek() != 'n' || tk[i].v <= 0 || tk[i].v == 1)
                    fail(tr("A base do logaritmo tem de ser um número positivo diferente de 1."));
                name = "logb";
                base = tk[i++].v;
            }
            if (peek() == '^') ++i, exponent = primary();
            Expr arg;
            if (peek() == '(') ++i, arg = sum(), close(')');
            else if (starts()) arg = power();
            else fail(tr("Falta o que vai dentro da função."));
            r = name == "exp" ? bin(Kind::Pow, constant("e"), arg) : fn(name, arg, base);
            if (exponent) r = bin(Kind::Pow, r, exponent);
        } else fail(tr("«⟨0⟩» está num sítio inesperado.", {std::string(1, t.kind)}));
        --depth;
        return r;
    };
    const Expr f = sum();
    if (i < tk.size()) {
        const Token& t = tk[i];
        fail(tr("Sobra «⟨0⟩» no fim.", {t.kind == 'n' ? lang.fmt(t.v) : !t.name.empty() ? t.name : t.kind == 'x' ? "x" : std::string(1, t.kind)}));
    }
    return f;
}

Input Engine::parse(const std::string& text) const {
    if (text.size() > 400) fail(tr("A expressão é demasiado complicada."));
    const std::string s = normalize(text);
    Input in;

    // um limite de integração ou de somatório: número ou ±∞
    const auto bound = [&](std::string part, const std::string& what) {
        part.erase(std::remove(part.begin(), part.end(), ' '), part.end());
        const std::string inf(1, infinity);
        if (part == inf || part == "+" + inf) return std::numeric_limits<double>::infinity();
        if (part == "-" + inf) return -std::numeric_limits<double>::infinity();
        if (part.empty()) fail(tr("Falta ⟨0⟩.", {what}));
        const Expr n = parseExpression(part, "x");
        if (hasX(n)) {
            std::string capital = what;
            capital[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(capital[0])));
            fail(tr("⟨0⟩ tem de ser um número.", {capital}));
        }
        const double v = eval(n, 0);
        if (!std::isfinite(v)) fail(tr("Não consigo calcular ⟨0⟩.", {what}));
        return v;
    };
    const auto body = [&](const std::string& part, const std::string& what, const std::string& variables = "x") {
        if (part.find_first_not_of(' ') == std::string::npos) fail(tr("Falta ⟨0⟩.", {what}));
        return parseExpression(part, variables);
    };

    if (auto args = call(s, "d/dx")) {
        in.type = Input::Type::Derivative;
        in.lhs = body((*args)[0], tr("a função a derivar"));
        return in;
    }
    if (auto args = call(s, "int")) {
        if (args->size() != 1 && args->size() != 3) fail(tr("Escreve o integral como int(f) ou int(f; a; b)."));
        in.lhs = body((*args)[0], tr("a função a integrar"));
        in.type = args->size() == 1 ? Input::Type::Integral : Input::Type::DefiniteIntegral;
        if (args->size() == 3) in.a = bound((*args)[1], tr("o limite inferior")), in.b = bound((*args)[2], tr("o limite superior"));
        return in;
    }
    if (auto args = call(s, "lim")) {
        if (args->size() != 2) fail(tr("Escreve o limite como lim(f; a)."));
        in.type = Input::Type::Limit;
        in.lhs = body((*args)[0], tr("a função do limite"));
        std::string to = (*args)[1];
        to.erase(std::remove(to.begin(), to.end(), ' '), to.end());
        const std::string arrow = "x→";
        if (to.compare(0, arrow.size(), arrow) == 0) to = to.substr(arrow.size());
        if (to.size() > 1 && (to.back() == '+' || to.back() == '-')) {
            in.side = to.back() == '+' ? 1 : -1;
            to.pop_back();
            if (!to.empty() && to.back() == '^') to.pop_back();
        }
        in.a = bound(to, tr("o valor para onde x tende"));
        return in;
    }
    if (auto args = call(s, "sum")) {
        if (args->size() != 3) fail(tr("Escreve o somatório como sum(termo; primeiro; último)."));
        std::string term = (*args)[0];
        // a letra do somatório: n, k ou j (a primeira que não faça parte do nome de uma função)
        std::string bare = term;
        for (const char* word : names) replaceAll(bare, word, " ");
        for (const char letter : {'n', 'k', 'j'})
            if (bare.find(letter) != std::string::npos) {
                in.var = std::string(1, letter);
                break;
            }
        in.type = Input::Type::Sum;
        in.lhs = body(term, tr("o termo do somatório"), in.var);
        in.a = bound((*args)[1], tr("o primeiro índice"));
        in.b = bound((*args)[2], tr("o último índice"));
        const auto whole = [](double v) { return v == std::floor(v); };
        if (!std::isfinite(in.a) || !whole(in.a) || (std::isfinite(in.b) && !whole(in.b)) || in.b == -std::numeric_limits<double>::infinity())
            fail(tr("Os índices do somatório têm de ser inteiros."));
        return in;
    }
    if (s.find("d/dx") != std::string::npos || s.find("int(") != std::string::npos || s.find("lim(") != std::string::npos ||
        s.find("sum(") != std::string::npos)
        fail(tr("A derivada, o integral, o limite e o somatório têm de ser escritos sozinhos, no início."));

    // «y =» e «f(x) =» não fazem parte da expressão
    std::string rest = s;
    for (const char* head : {"f", "g", "h", "y"}) {
        std::string compact;
        std::size_t i = 0;
        const std::size_t wanted = *head == 'y' ? 2 : 5;
        for (; i < rest.size() && compact.size() < wanted; ++i)
            if (rest[i] != ' ') compact += rest[i];
        if (compact == (*head == 'y' ? std::string("y=") : std::string(head) + "(x)=")) {
            rest = rest.substr(i);
            break;
        }
    }
    const std::string relations = {'=', '<', '>', lessEqual, greaterEqual};
    const auto at = rest.find_first_of(relations);
    if (at != std::string::npos) {
        if (rest.find_first_of(relations, at + 1) != std::string::npos) fail(tr("Usa apenas um sinal =, <, >, ≤ ou ≥."));
        const std::string left = rest.substr(0, at), right = rest.substr(at + 1);
        if (left.find_first_not_of(' ') == std::string::npos || right.find_first_not_of(' ') == std::string::npos)
            fail(tr("Falta um dos lados."));
        in.lhs = parseExpression(left, "x");
        in.rhs = parseExpression(right, "x");
        const char op = rest[at];
        in.relation = op == lessEqual ? "≤" : op == greaterEqual ? "≥" : std::string(1, op);
        in.type = op == '=' ? Input::Type::Equation : Input::Type::Inequation;
        return in;
    }
    in.lhs = parseExpression(rest, "x");
    in.type = hasX(in.lhs) ? Input::Type::Function : Input::Type::Expression;
    return in;
}

}  // namespace ml::cas
