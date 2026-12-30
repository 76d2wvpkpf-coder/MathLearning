#include <cctype>
#include "ml/mathedit.h"

#include <algorithm>

namespace ml {
namespace {

using Kind = MathItem::Kind;

std::vector<std::string> characters(const std::string& s) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const std::size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        out.push_back(s.substr(i, n));
        i += n;
    }
    return out;
}

bool isDigit(const std::string& c) { return c.size() == 1 && ((c[0] >= '0' && c[0] <= '9') || c[0] == ',' || c[0] == '.'); }
bool isLetter(const std::string& c) {
    return (c.size() == 1 && ((c[0] >= 'a' && c[0] <= 'z') || (c[0] >= 'A' && c[0] <= 'Z'))) || c == "π" || c == "∞" || c == "₂" || c == "⁻" || c == "¹";
}
bool isOperator(const std::string& c) {
    return c == "+" || c == "-" || c == "−" || c == "=" || c == "<" || c == ">" || c == "≤" || c == "≥";
}

MathItem text(const std::string& c) { return {Kind::Text, c}; }
MathItem box(Kind kind, MathRow first = {}, MathRow second = {}) { return {kind, "", std::move(first), std::move(second)}; }

/// Parênteses só à volta de tudo: dentro de uma fração já não são precisos.
void unwrap(MathRow& r) {
    if (r.size() == 1 && r[0].kind == Kind::Group) r = MathRow(std::move(r[0].first));
}

/// Tira da linha, antes de `at`, o que fica por cima do traço quando se escreve «/».
MathRow takeNumerator(MathRow& r, std::size_t& at) {
    std::size_t from = at;
    while (from > 0) {
        const MathItem& item = r[from - 1];
        const bool part = item.kind == Kind::Text ? isDigit(item.text) || isLetter(item.text) || item.text == "!" || item.text == "°"
                                                  : item.kind != Kind::Fraction && item.kind != Kind::Mark;
        if (!part && item.kind != Kind::Mark) break;
        --from;
    }
    MathRow taken(r.begin() + static_cast<std::ptrdiff_t>(from), r.begin() + static_cast<std::ptrdiff_t>(at));
    r.erase(r.begin() + static_cast<std::ptrdiff_t>(from), r.begin() + static_cast<std::ptrdiff_t>(at));
    at = from;
    return taken;
}

/// «((a)/(b))» é uma fração: os parênteses só servem para a escrever em linha (menos em sin(…)).
void tidy(MathRow& r) {
    for (std::size_t i = 0; i < r.size(); ++i) {
        for (int s = 0; s < r[i].boxes(); ++s) tidy(r[i].slot(s));
        const bool argument = i > 0 && r[i - 1].kind == Kind::Text && isLetter(r[i - 1].text);
        if (!argument && r[i].kind == Kind::Group && r[i].first.size() == 1 && r[i].first[0].kind == Kind::Fraction) {
            MathItem fraction = std::move(r[i].first[0]);
            r[i] = std::move(fraction);
        }
    }
}

/// Lê texto em linha para as caixas.
class Reader {
public:
    explicit Reader(const std::string& source) : c_(characters(source)) {}

    MathRow row(const std::string& until = "") {
        MathRow out;
        while (i_ < c_.size()) {
            if (!until.empty() && c_[i_] == until) {
                ++i_;
                break;
            }
            next(out);
        }
        return out;
    }

private:
    bool at(const char* c) const { return i_ < c_.size() && c_[i_] == c; }
    void spaces() {
        while (at(" ")) ++i_;
    }

    void next(MathRow& out) {
        const std::string c = c_[i_++];
        if (c == " " || c == "\t" || c == "\n") return;
        if (c == "(") {
            MathRow inside = row(")");
            out.push_back(box(Kind::Group, std::move(inside)));
        } else if (c == "¦") {
            out.push_back(box(Kind::Mark));
        } else if (c == "/") {
            std::size_t end = out.size();
            MathRow top = takeNumerator(out, end);
            if (top.size() == 1 && top[0].kind == Kind::Text && top[0].text == "d") {  // d/dx não é uma fração
                out.push_back(top[0]);
                out.push_back(text("/"));
                return;
            }
            unwrap(top);
            MathRow bottom = factor();
            unwrap(bottom);
            out.push_back(box(Kind::Fraction, std::move(top), std::move(bottom)));
        } else if (c == "^") {
            MathRow exponent = factor();
            unwrap(exponent);
            out.push_back(box(Kind::Power, std::move(exponent)));
        } else if (c == "²" || c == "³") {
            out.push_back(box(Kind::Power, {text(c == "²" ? "2" : "3")}));
        } else if (const bool cube = c == "c"; (cube || c == "s") && word(cube ? "brt(" : "qrt(")) {
            i_ += 3;  // «sqrt(x)» que vem de texto também é uma raiz
            MathRow inside = factor();
            unwrap(inside);
            out.push_back(box(cube ? Kind::CubeRoot : Kind::Root, std::move(inside)));
        } else if (c == "√" || c == "∛") {
            spaces();
            MathRow inside = factor();
            unwrap(inside);
            out.push_back(box(c == "√" ? Kind::Root : Kind::CubeRoot, std::move(inside)));
        } else if (c == "|") {
            out.push_back(box(Kind::Abs, row("|")));
        } else if (c == "_") {
            MathRow base;
            while (i_ < c_.size() && (isDigit(c_[i_]) || at("¦"))) next(base);
            out.push_back(box(Kind::Sub, std::move(base)));
        } else {
            out.push_back(text(c));
        }
    }

    bool word(std::string_view rest) const {
        for (std::size_t k = 0; k < rest.size(); ++k)
            if (i_ + k >= c_.size() || c_[i_ + k] != std::string(1, rest[k])) return false;
        return true;
    }

    /// Um só fator, como o que a calculadora põe no denominador ou no expoente: x/2x é (x/2)·x.
    MathRow factor() {
        MathRow out;
        spaces();
        if (at("-") || at("−")) out.push_back(text(c_[i_++]));
        if (i_ >= c_.size()) return out;
        if (at("(") || at("|") || at("√") || at("∛") || at("¦") || (at("s") && c_.size() > i_ + 4 && c_[i_ + 1] == "q") ||
            (at("c") && c_.size() > i_ + 4 && c_[i_ + 1] == "b")) next(out);
        else if (isDigit(c_[i_])) {
            while (i_ < c_.size() && isDigit(c_[i_])) next(out);
        } else {
            std::size_t end = i_;
            while (end < c_.size() && isLetter(c_[end])) ++end;
            if (end < c_.size() && c_[end] == "(" && end > i_) {  // sin(x)
                while (i_ < end) next(out);
                next(out);
            } else {
                next(out);
            }
        }
        while (at("^") || at("²") || at("³")) next(out);
        return out;
    }

    std::vector<std::string> c_;
    std::size_t i_ = 0;
};

std::string write(const MathRow& r) {
    std::string out;
    for (std::size_t i = 0; i < r.size(); ++i) {
        const MathItem& item = r[i];
        switch (item.kind) {
            case Kind::Text: {
                // espaços à volta dos sinais, menos quando é o sinal de um número
                const bool binary = isOperator(item.text) && i > 0 && !(r[i - 1].kind == Kind::Text && (isOperator(r[i - 1].text) || r[i - 1].text == ";"));
                if (binary) out += " " + item.text + " ";
                else if (item.text == ";") out += "; ";
                else out += item.text;
                break;
            }
            case Kind::Fraction: {
                const std::string both = "(" + write(item.first) + ")/(" + write(item.second) + ")";
                out += r.size() > 1 ? "(" + both + ")" : both;
                break;
            }
            case Kind::Power: {
                const std::string exponent = write(item.first);
                out += exponent == "2" ? "²" : exponent == "3" ? "³" : "^(" + exponent + ")";
                break;
            }
            case Kind::Root: out += "√(" + write(item.first) + ")"; break;
            case Kind::CubeRoot: out += "∛(" + write(item.first) + ")"; break;
            case Kind::Abs: out += "|" + write(item.first) + "|"; break;
            case Kind::Group: out += "(" + write(item.first) + ")"; break;
            case Kind::Sub: out += "_" + write(item.first); break;
            case Kind::Mark: break;
        }
    }
    return out;
}

bool findMark(const MathRow& r, std::vector<MathStep>& path, std::size_t& position) {
    for (std::size_t i = 0; i < r.size(); ++i) {
        if (r[i].kind == Kind::Mark) {
            position = i;
            return true;
        }
        for (int s = 0; s < r[i].boxes(); ++s) {
            path.push_back({i, s});
            if (findMark(r[i].slot(s), path, position)) return true;
            path.pop_back();
        }
    }
    return false;
}

bool blank(const MathItem& item) {
    for (int s = 0; s < item.boxes(); ++s)
        if (!item.slot(s).empty()) return false;
    return true;
}

}  // namespace

MathRow& MathEditor::rowAt(std::size_t depth) {
    MathRow* r = &root_;
    for (std::size_t i = 0; i < depth; ++i) r = &(*r)[path_[i].item].slot(path_[i].slot);
    return *r;
}

MathRow& MathEditor::row() { return rowAt(path_.size()); }

void MathEditor::set(const std::string& source) {
    root_ = Reader(source).row();
    tidy(root_);
    path_.clear();
    pos_ = root_.size();
}

std::string MathEditor::text() const { return write(root_); }

void MathEditor::clear() { set(""); }

void MathEditor::open(MathItem item) {
    MathRow& r = row();
    r.insert(r.begin() + static_cast<std::ptrdiff_t>(pos_), std::move(item));
    path_.push_back({pos_, 0});
    pos_ = row().size();
}

/// Sai da caixa mais próxima deste tipo, para a direita dela.
bool MathEditor::leave(Kind kind) {
    for (std::size_t depth = path_.size(); depth > 0; --depth)
        if (rowAt(depth - 1)[path_[depth - 1].item].kind == kind) {
            pos_ = path_[depth - 1].item + 1;
            path_.resize(depth - 1);
            return true;
        }
    return false;
}

void MathEditor::type(const std::string& c) {
    MathRow& r = row();
    const auto offset = [this] { return static_cast<std::ptrdiff_t>(pos_); };
    if (c == " ") {
        if (!path_.empty()) {
            pos_ = path_.back().item + 1;
            path_.pop_back();
        }
    } else if (c == "/") {
        std::size_t at = pos_;
        MathRow top = takeNumerator(r, at);
        pos_ = at;
        if (top.size() == 1 && top[0].kind == Kind::Text && top[0].text == "d") {
            r.insert(r.begin() + offset(), {top[0], ml::text("/")});
            pos_ += 2;
            return;
        }
        unwrap(top);
        const bool filled = !top.empty();
        r.insert(r.begin() + offset(), box(Kind::Fraction, std::move(top)));
        path_.push_back({pos_, filled ? 1 : 0});
        pos_ = 0;
    } else if (c == "^") {
        open(box(Kind::Power));
    } else if (c == "²" || c == "³") {
        r.insert(r.begin() + offset(), box(Kind::Power, {ml::text(c == "²" ? "2" : "3")}));
        ++pos_;
    } else if (c == "(") {
        // «sqrt(» escrito à mão vira uma raiz
        static const char* const word[] = {"s", "q", "r", "t"};
        bool root = pos_ >= 4;
        for (std::size_t k = 0; root && k < 4; ++k) root = r[pos_ - 4 + k].kind == Kind::Text && r[pos_ - 4 + k].text == word[k];
        if (root) {
            r.erase(r.begin() + offset() - 4, r.begin() + offset());
            pos_ -= 4;
        }
        open(box(root ? Kind::Root : Kind::Group));
    } else if (c == ")") {
        if (!leave(Kind::Group)) leave(Kind::Root);
    } else if (c == "|") {
        if (!leave(Kind::Abs)) open(box(Kind::Abs));
    } else if (c == "√") {
        open(box(Kind::Root));
    } else if (c == "∛") {
        open(box(Kind::CubeRoot));
    } else if (c == "_") {
        open(box(Kind::Sub));
    } else if (!c.empty() && static_cast<unsigned char>(c[0]) >= 32) {
        r.insert(r.begin() + offset(), ml::text(c));
        ++pos_;
    }
}

void MathEditor::insert(const std::string& piece) {
    MathRow add = Reader(piece).row();
    tidy(add);
    MathRow& r = row();
    std::vector<MathStep> inner;
    std::size_t position = 0;
    const bool marked = findMark(add, inner, position);
    const std::size_t count = add.size(), start = pos_;
    r.insert(r.begin() + static_cast<std::ptrdiff_t>(pos_), add.begin(), add.end());
    if (!marked) {
        pos_ += count;
        return;
    }
    if (!inner.empty()) inner.front().item += start;
    else position += start;
    path_.insert(path_.end(), inner.begin(), inner.end());
    pos_ = position;
    MathRow& target = row();
    target.erase(target.begin() + static_cast<std::ptrdiff_t>(pos_));
}

void MathEditor::backspace() {
    MathRow& r = row();
    if (pos_ > 0) {
        MathItem& before = r[pos_ - 1];
        if (blank(before)) {
            r.erase(r.begin() + static_cast<std::ptrdiff_t>(--pos_));
        } else {  // entra na caixa, para se apagar o que lá está
            const int s = before.boxes() - 1;
            path_.push_back({pos_ - 1, s});
            pos_ = row().size();
        }
        return;
    }
    if (path_.empty()) return;
    const MathStep step = path_.back();
    path_.pop_back();
    MathRow& parent = row();
    MathItem& item = parent[step.item];
    if (step.slot == 1) {
        path_.push_back({step.item, 0});
        pos_ = row().size();
        if (!item.second.empty()) return;
        return;
    }
    // no princípio da caixa: desfaz a caixa e deixa o conteúdo
    MathRow content = item.first;
    content.insert(content.end(), item.second.begin(), item.second.end());
    parent.erase(parent.begin() + static_cast<std::ptrdiff_t>(step.item));
    parent.insert(parent.begin() + static_cast<std::ptrdiff_t>(step.item), content.begin(), content.end());
    pos_ = step.item;
}

void MathEditor::forwardDelete() {
    if (pos_ >= row().size()) return;
    MathItem& after = row()[pos_];
    if (blank(after)) row().erase(row().begin() + static_cast<std::ptrdiff_t>(pos_));
    else right();
}

void MathEditor::left() {
    if (pos_ > 0) {
        const MathItem& before = row()[pos_ - 1];
        if (!before.boxes()) {
            --pos_;
            return;
        }
        path_.push_back({pos_ - 1, before.boxes() - 1});
        pos_ = row().size();
    } else if (!path_.empty()) {
        const MathStep step = path_.back();
        path_.pop_back();
        if (step.slot == 1) {
            path_.push_back({step.item, 0});
            pos_ = row().size();
        } else {
            pos_ = step.item;
        }
    }
}

void MathEditor::right() {
    if (pos_ < row().size()) {
        if (!row()[pos_].boxes()) {
            ++pos_;
            return;
        }
        path_.push_back({pos_, 0});
        pos_ = 0;
    } else if (!path_.empty()) {
        const MathStep step = path_.back();
        path_.pop_back();
        if (step.slot == 0 && row()[step.item].boxes() == 2) {
            path_.push_back({step.item, 1});
            pos_ = 0;
        } else {
            pos_ = step.item + 1;
        }
    }
}

void MathEditor::up() {
    for (std::size_t depth = path_.size(); depth > 0; --depth)
        if (path_[depth - 1].slot == 1) {
            path_.resize(depth);
            path_.back().slot = 0;
            pos_ = std::min(pos_, row().size());
            return;
        }
}

void MathEditor::down() {
    for (std::size_t depth = path_.size(); depth > 0; --depth)
        if (path_[depth - 1].slot == 0 && rowAt(depth - 1)[path_[depth - 1].item].kind == Kind::Fraction) {
            path_.resize(depth);
            path_.back().slot = 1;
            pos_ = std::min(pos_, row().size());
            return;
        }
}

void MathEditor::home() {
    path_.clear();
    pos_ = 0;
}

void MathEditor::end() {
    path_.clear();
    pos_ = root_.size();
}

void MathEditor::place(const std::vector<MathStep>& path, std::size_t position) {
    path_ = path;
    pos_ = std::min(position, row().size());
}

std::string symbolName(const MathRow& row, std::size_t at, const Lang& lang) {
    if (at >= row.size()) return {};
    const auto L = [&lang](const char* pt, const char* en, const char* es) { return lang.L(pt, en, es); };
    const MathItem& item = row[at];
    using Kind = MathItem::Kind;
    switch (item.kind) {
        case Kind::Fraction: return L("fração (divisão)", "fraction (division)", "fracción (división)");
        case Kind::Power:
            if (item.first.size() == 1 && item.first[0].text == "2") return L("ao quadrado", "squared", "al cuadrado");
            if (item.first.size() == 1 && item.first[0].text == "3") return L("ao cubo", "cubed", "al cubo");
            return L("potência (expoente)", "power (exponent)", "potencia (exponente)");
        case Kind::Root: return L("raiz quadrada", "square root", "raíz cuadrada");
        case Kind::CubeRoot: return L("raiz cúbica", "cube root", "raíz cúbica");
        case Kind::Abs: return L("módulo (valor absoluto)", "modulus (absolute value)", "módulo (valor absoluto)");
        case Kind::Group: return L("parênteses", "brackets", "paréntesis");
        case Kind::Sub: return L("índice ou base", "index or base", "índice o base");
        case Kind::Mark: return {};
        case Kind::Text: break;
    }
    const auto letter = [&row](std::size_t i) {
        return row[i].kind == Kind::Text && row[i].text.size() == 1 && std::isalpha(static_cast<unsigned char>(row[i].text[0]));
    };
    const std::string& c = item.text;
    if (letter(at)) {
        std::size_t from = at, to = at + 1;
        while (from > 0 && letter(from - 1)) --from;
        while (to < row.size() && letter(to)) ++to;
        std::string word;
        for (std::size_t i = from; i < to; ++i) word += row[i].text;
        // os nomes compridos primeiro: «arcsin» antes de «sin»
        const struct {
            const char* name;
            std::string meaning;
        } functions[] = {
            {"arcsin", L("arco seno (inverso do seno)", "arcsine (inverse of sine)", "arcoseno (inversa del seno)")},
            {"arccos", L("arco cosseno (inverso do cosseno)", "arccosine (inverse of cosine)", "arcocoseno (inversa del coseno)")},
            {"arctan", L("arco tangente (inverso da tangente)", "arctangent (inverse of tangent)", "arcotangente (inversa de la tangente)")},
            {"sinh", L("seno hiperbólico", "hyperbolic sine", "seno hiperbólico")},
            {"cosh", L("cosseno hiperbólico", "hyperbolic cosine", "coseno hiperbólico")},
            {"tanh", L("tangente hiperbólica", "hyperbolic tangent", "tangente hiperbólica")},
            {"sin", L("seno", "sine", "seno")},
            {"sen", L("seno", "sine", "seno")},
            {"cos", L("cosseno", "cosine", "coseno")},
            {"tan", L("tangente", "tangent", "tangente")},
            {"cot", L("cotangente", "cotangent", "cotangente")},
            {"sec", L("secante", "secant", "secante")},
            {"csc", L("cossecante", "cosecant", "cosecante")},
            {"ln", L("logaritmo natural (base e)", "natural logarithm (base e)", "logaritmo natural (base e)")},
            {"log", L("logaritmo de base 10", "base-10 logarithm", "logaritmo en base 10")},
            {"lim", L("limite", "limit", "límite")},
            {"int", L("integral (primitiva ou definido)", "integral (indefinite or definite)", "integral (primitiva o definida)")},
            {"sum", L("somatório", "summation", "sumatorio")},
        };
        for (const auto& f : functions) {
            const std::size_t found = word.find(f.name);
            if (found != std::string::npos && at - from >= found && at - from < found + std::string(f.name).size()) return f.meaning;
        }
        if (c == "x") return L("variável x", "variable x", "variable x");
        if (c == "e") return L("número e ≈ 2,718", "number e ≈ 2.718", "número e ≈ 2,718");
        if (c == "i") return L("unidade imaginária: i² = −1", "imaginary unit: i² = −1", "unidad imaginaria: i² = −1");
        if (c == "C") return L("combinações", "combinations", "combinaciones");
        if (c == "d") return L("derivada", "derivative", "derivada");
        return L("letra (variável)", "letter (variable)", "letra (variable)");
    }
    if (c.size() == 1 && std::isdigit(static_cast<unsigned char>(c[0]))) return L("algarismo", "digit", "cifra");
    if (c == "π") return L("π: perímetro a dividir pelo diâmetro", "π: circumference divided by diameter", "π: perímetro dividido entre el diámetro");
    if (c == "°") return L("graus", "degrees", "grados");
    if (c == "+") return L("somar", "add", "sumar");
    if (c == "-" || c == "−") return L("subtrair (ou sinal negativo)", "subtract (or negative sign)", "restar (o signo negativo)");
    if (c == "*" || c == "×" || c == "·") return L("multiplicar", "multiply", "multiplicar");
    if (c == "÷" || c == "/" || c == ":") return L("dividir", "divide", "dividir");
    if (c == "=") return L("igual", "equals", "igual");
    if (c == "<") return L("menor que", "less than", "menor que");
    if (c == ">") return L("maior que", "greater than", "mayor que");
    if (c == "≤") return L("menor ou igual a", "less than or equal to", "menor o igual que");
    if (c == "≥") return L("maior ou igual a", "greater than or equal to", "mayor o igual que");
    if (c == "!") return L("fatorial", "factorial", "factorial");
    if (c == "," || c == ".") return L("vírgula decimal", "decimal point", "coma decimal");
    if (c == ";") return L("separa os argumentos", "separates the arguments", "separa los argumentos");
    return {};
}

}  // namespace ml
