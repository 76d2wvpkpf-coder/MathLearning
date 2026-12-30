#include <algorithm>
#include <utility>
#include <map>
#include "ml/plaintext.h"

#include <cctype>

namespace ml {
namespace {

bool letter(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }

/// Troca `from` por `to`. Uma palavra só conta se não estiver colada a outras letras.
void swapWord(std::string& s, const std::string& from, const std::string& to) {
    for (std::size_t i = 0; (i = s.find(from, i)) != std::string::npos;) {
        const std::size_t end = i + from.size();
        const bool glued = (letter(from.front()) && i > 0 && letter(s[i - 1])) ||
                           (letter(from.back()) && end < s.size() && letter(s[end]));
        if (glued) {
            i = end;
            continue;
        }
        s.replace(i, from.size(), to);
        i += to.size();
    }
}

/// Os argumentos de «nome(…)» a partir do parêntese em `open`; `end` fica depois do que fecha.
std::vector<std::string> arguments(const std::string& s, std::size_t open, std::size_t& end) {
    std::vector<std::string> list{""};
    int depth = 0;
    for (end = open + 1; end < s.size(); ++end) {
        const char c = s[end];
        if (c == '(') ++depth;
        if (c == ')' && depth-- == 0) {
            ++end;
            break;
        }
        if (c == ';' && depth == 0) list.emplace_back();
        else if (!(c == ' ' && list.back().empty())) list.back() += c;
    }
    return list;
}

/// Escreve de outra forma cada «nome(…)»: `how` recebe os argumentos.
template <class How>
void rewrite(std::string& s, const std::string& name, How how) {
    const std::string call = name + "(";
    for (std::size_t i = 0; (i = s.find(call, i)) != std::string::npos;) {
        if (i > 0 && letter(s[i - 1])) {
            i += call.size();
            continue;
        }
        std::size_t end = 0;
        const auto list = arguments(s, i + name.size(), end);
        const std::string made = how(list);
        s.replace(i, end - i, made);
    }
}

}  // namespace

std::string fromPlainText(const std::string& text) {
    std::string s = text;
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    static const std::pair<const char*, const char*> words[] = {
        {"**", "^"}, {"<=", "≤"}, {">=", "≥"}, {"->", "→"}, {"ao quadrado", "²"}, {"ao cubo", "³"},
        {"elevado a", "^"}, {"elevada a", "^"}, {"elevado à", "^"}, {"elevado ao", "^"},
        {"raiz quadrada de", "√"}, {"raiz cúbica de", "∛"}, {"raiz cubica de", "∛"}, {"raiz de", "√"},
        {"a dividir por", "/"}, {"dividir por", "/"}, {"dividido por", "/"}, {"sobre", "/"}, {"vezes", "×"},
        {"mais", "+"}, {"menos", "-"}, {"somatório", "sum"}, {"somatorio", "sum"}, {"módulo", "abs"},
        {"modulo", "abs"}, {"infinito", "∞"}, {"inf", "∞"}, {"graus", "°"}, {"grau", "°"}, {"pi", "π"},
        {"*", "×"}, {"derivada(", "d/dx("}, {"integral(", "int("}, {"primitiva(", "int("}, {"limite(", "lim("},
        {"sqrt(", "raiz("}, {"comb(", "c("}, {"log2(", "log_2("}};
    for (const auto& [from, to] : words) swapWord(s, from, to);
    using List = std::vector<std::string>;
    rewrite(s, "raiz", [](const List& a) {
        return a.size() > 1 ? "(" + a[1] + ")^(1/(" + a[0] + "))" : "√(" + a[0] + ")";
    });
    rewrite(s, "cbrt", [](const List& a) { return "∛(" + a[0] + ")"; });
    rewrite(s, "abs", [](const List& a) { return "|" + a[0] + "|"; });
    rewrite(s, "exp", [](const List& a) { return "e^(" + a[0] + ")"; });
    rewrite(s, "fatorial", [](const List& a) { return "(" + a[0] + ")!"; });
    // as combinações escrevem-se com maiúscula
    for (std::size_t i = 0; (i = s.find("c(", i)) != std::string::npos; i += 2)
        if (i == 0 || !letter(s[i - 1])) s[i] = 'C';
    return s;
}

const std::vector<GlossaryGroup>& glossary() {
    static const std::vector<GlossaryGroup> all{
        {{"Contas", "Arithmetic", "Operaciones"},
         {{"2 + 3 - 1", {"somar e subtrair", "add and subtract", "sumar y restar"}},
          {"2*x", {"multiplicar (também 2x ou «vezes»)", "multiply (also 2x)", "multiplicar (también 2x)"}},
          {"(x+1)/(x-2)", {"fração (também «sobre»)", "fraction", "fracción"}},
          {"(2+3)*4", {"parênteses", "brackets", "paréntesis"}},
          {"1,5 + 2.25", {"casas decimais", "decimals", "decimales"}}}},
        {{"Potências e raízes", "Powers and roots", "Potencias y raíces"},
         {{"x^3", {"x elevado ao cubo (também x**3 ou «x ao cubo»)", "x cubed (also x**3)", "x al cubo (también x**3)"}},
          {"x^2", {"ao quadrado", "squared", "al cuadrado"}},
          {"2^(x+1)", {"expoente com várias partes", "longer exponent", "exponente con varias partes"}},
          {"x^-1", {"inverso", "reciprocal", "inverso"}},
          {"raiz(x+4)", {"raiz quadrada (também sqrt)", "square root (also sqrt)", "raíz cuadrada (también sqrt)"}},
          {"cbrt(8)", {"raiz cúbica", "cube root", "raíz cúbica"}},
          {"raiz(5; x)", {"raiz de índice 5", "5th root", "raíz de índice 5"}},
          {"abs(2x-3)", {"módulo (também |2x-3|)", "absolute value (also |2x-3|)", "valor absoluto (también |2x-3|)"}}}},
        {{"Constantes", "Constants", "Constantes"},
         {{"2pi", {"π", "π", "π"}},
          {"exp(x)", {"exponencial de base e", "natural exponential", "exponencial de base e"}},
          {"3 + 2i", {"número complexo", "complex number", "número complejo"}},
          {"lim(1/x; inf)", {"infinito (também infinito ou ∞), por exemplo num limite", "infinity (also ∞), e.g. in a limit", "infinito (también ∞), por ejemplo en un límite"}}}},
        {{"Funções", "Functions", "Funciones"},
         {{"ln(x)", {"logaritmo natural", "natural logarithm", "logaritmo natural"}},
          {"log(x)", {"logaritmo de base 10", "base-10 logarithm", "logaritmo de base 10"}},
          {"log_2(x)", {"logaritmo de base 2 (também log2(x))", "base-2 logarithm", "logaritmo de base 2"}},
          {"sen(x)", {"seno (também sin); o mesmo para cos, tg, cot, sec, cosec", "sine; also cos, tan, cot, sec, csc", "seno; también cos, tg, cot, sec, csc"}},
          {"asin(x)", {"arco seno (também arcsen ou sin^-1)", "arcsine", "arcoseno"}},
          {"sinh(x)", {"seno hiperbólico; também cosh e tanh", "hyperbolic sine; also cosh, tanh", "seno hiperbólico; también cosh, tanh"}},
          {"sin(90 graus)", {"ângulo em graus (também 90°)", "angle in degrees (also 90°)", "ángulo en grados (también 90°)"}}}},
        {{"Equações e inequações", "Equations and inequalities", "Ecuaciones e inecuaciones"},
         {{"x^2 - 5x + 6 = 0", {"equação", "equation", "ecuación"}},
          {"x^2 - 4 <= 0", {"menor ou igual", "less than or equal", "menor o igual"}},
          {"2x + 1 >= 5", {"maior ou igual", "greater than or equal", "mayor o igual"}},
          {"ln(x) < 1", {"menor", "less than", "menor"}}}},
        {{"Cálculo", "Calculus", "Cálculo"},
         {{"d/dx(x^3 - 3x)", {"derivada (também «derivada(…)»)", "derivative", "derivada"}},
          {"int(x^2)", {"primitiva", "antiderivative", "primitiva"}},
          {"int(x^2; 0; 2)", {"integral de 0 a 2", "integral from 0 to 2", "integral de 0 a 2"}},
          {"lim(sen(x)/x; 0)", {"limite quando x tende para 0", "limit as x tends to 0", "límite cuando x tiende a 0"}},
          {"lim(1/x; 0+)", {"limite pela direita", "right-hand limit", "límite por la derecha"}},
          {"sum(n^2; 1; 5)", {"somatório de n = 1 a 5", "sum from n = 1 to 5", "sumatorio de n = 1 a 5"}}}},
        {{"Contagem", "Counting", "Conteo"},
         {{"5!", {"fatorial (também fatorial(5))", "factorial", "factorial"}},
          {"C(5; 2)", {"combinações de 5, 2 a 2", "5 choose 2", "combinaciones de 5 sobre 2"}}}}};
    return all;
}

namespace {

// O mesmo que web/copiar.js
class Unlatex {
public:
    explicit Unlatex(const std::string& s) {
        for (std::size_t i = 0; i < s.size();) {
            std::size_t n = 1;
            if (s[i] == '\\' && i + 1 < s.size()) {
                n = 2;
                if (std::isalpha(static_cast<unsigned char>(s[i + 1])))
                    while (i + n < s.size() && std::isalpha(static_cast<unsigned char>(s[i + n]))) ++n;
            } else {
                while (i + n < s.size() && (static_cast<unsigned char>(s[i + n]) & 0xC0) == 0x80) ++n;  // um carácter UTF-8 inteiro
            }
            tk_.push_back(s.substr(i, n));
            i += n;
        }
    }
    std::string run() { return list(""); }

private:
    std::vector<std::string> tk_;
    std::size_t i_ = 0;

    std::string peek() const { return i_ < tk_.size() ? tk_[i_] : std::string(); }
    static bool space(const std::string& t) { return t == " " || t == "\n" || t == "\t"; }
    std::string list(const std::string& end) {
        std::string out;
        while (i_ < tk_.size() && (end.empty() || tk_[i_] != end)) out += atom();
        return out;
    }
    std::string closed(const std::string& end) {
        std::string out = list(end);
        ++i_;
        return out;
    }
    std::string group() {
        while (space(peek())) ++i_;
        if (peek() != "{") return atom();
        ++i_;
        return closed("}");
    }
    static std::string wrap(const std::string& s) {
        bool simple = !s.empty();
        for (std::size_t i = 0; i < s.size(); ++i) {
            const unsigned char c = s[i];
            simple = simple && (std::isalnum(c) || c >= 0x80 || c == '.' || c == ',' || (c == '-' && i == 0));
        }
        return simple || (s.size() > 1 && s.front() == '(' && s.back() == ')') ? s : "(" + s + ")";
    }
    std::string atom() {
        if (i_ >= tk_.size()) return {};
        const std::string t = tk_[i_++];
        if (t == "{") return closed("}");
        if (t == "^") {
            const std::string e = group();
            return e == "°" ? "°" : e == "2" ? "²" : e == "3" ? "³" : "^" + wrap(e);
        }
        if (t == "_") return "_" + wrap(group());
        if (t == "&") return ", ";
        if (t == "~") return " ";
        if (t.size() < 2 || t[0] != '\\') return t;
        const std::string c = t.substr(1);
        static const std::map<std::string, std::string> signs = {
            {"cdot", "·"}, {"times", "×"}, {"div", "÷"}, {"pm", "±"}, {"mp", "∓"}, {"le", " ≤ "}, {"leq", " ≤ "}, {"ge", " ≥ "},
            {"geq", " ≥ "}, {"lt", "<"}, {"gt", ">"}, {"ne", " ≠ "}, {"neq", " ≠ "}, {"approx", " ≈ "}, {"equiv", "≡"}, {"to", "→"},
            {"rightarrow", "→"}, {"Rightarrow", "⇒"}, {"Leftrightarrow", "⇔"}, {"leftrightarrow", "↔"}, {"infty", "∞"}, {"pi", "π"},
            {"Delta", "Δ"}, {"delta", "δ"}, {"theta", "θ"}, {"alpha", "α"}, {"beta", "β"}, {"lambda", "λ"}, {"mu", "μ"},
            {"sigma", "σ"}, {"Sigma", "Σ"}, {"epsilon", "ε"}, {"varphi", "φ"}, {"phi", "φ"}, {"sum", "Σ"}, {"int", "∫"},
            {"prod", "∏"}, {"partial", "∂"}, {"circ", "°"}, {"degree", "°"}, {"in", "∈"}, {"notin", "∉"}, {"subset", "⊂"},
            {"cup", "∪"}, {"cap", "∩"}, {"emptyset", "∅"}, {"varnothing", "∅"}, {"setminus", " ∖ "}, {"forall", "∀"},
            {"exists", "∃"}, {"land", "∧"}, {"wedge", "∧"}, {"lor", "∨"}, {"vee", "∨"}, {"neg", "¬"}, {"lnot", "¬"},
            {"oplus", "⊕"}, {"ldots", "…"}, {"dots", "…"}, {"cdots", "…"}, {"angle", "∠"}, {"prime", "′"}, {"lvert", "|"},
            {"rvert", "|"}, {"vert", "|"}, {"mid", "|"}, {"langle", "⟨"}, {"rangle", "⟩"}, {"{", "{"}, {"}", "}"}, {"|", "‖"},
            {"%", "%"}, {"\\", "; "}, {"nearrow", "↗"}, {"searrow", "↘"}, {"sqcup", "⊔"}};
        if (c == "frac" || c == "dfrac" || c == "tfrac") {
            const std::string a = group(), b = group();
            return wrap(a) + "/" + wrap(b);
        }
        if (c == "binom") {
            const std::string a = group(), b = group();
            return "C(" + a + "; " + b + ")";
        }
        if (c == "sqrt") {
            std::string n;
            if (peek() == "[") {
                ++i_;
                n = closed("]");
            }
            const std::string a = group();
            return n.empty() ? "√(" + a + ")" : n == "3" ? "∛(" + a + ")" : "(" + a + ")^(1/" + wrap(n) + ")";
        }
        if (c == "mathbb") {
            const std::string a = group();
            return a == "R" ? "ℝ" : a == "N" ? "ℕ" : a == "Z" ? "ℤ" : a == "Q" ? "ℚ" : a == "C" ? "ℂ" : a;
        }
        if (c == "begin") {
            group();
            if (peek() == "{") group();
            return "[";
        }
        if (c == "end") {
            group();
            return "]";
        }
        if (c == "left" || c == "right" || c == "big" || c == "Big" || c == "bigl" || c == "bigr" || c == "displaystyle" ||
            c == "limits" || c == "nolimits" || c == "textstyle") {
            if (peek() == ".") ++i_;
            return {};
        }
        if (c == "mathrm" || c == "text" || c == "textbf" || c == "mathbf" || c == "mathit" || c == "operatorname" ||
            c == "boldsymbol" || c == "vec" || c == "overline" || c == "hat" || c == "bar" || c == "boxed" || c == "underline")
            return group();
        if (const auto it = signs.find(c); it != signs.end()) return it->second;
        if (c == "," || c == ";" || c == ":" || c == "!" || c == " " || c == "quad" || c == "qquad") return " ";
        std::string next = peek();
        return c + (next == "(" || next == "{" || next == "\\left" ? "" : " ");
    }
};

std::string tidy(const std::string& s) {  // um só espaço seguido, sem espaços nas pontas das linhas
    std::string out;
    bool space = false, line = false;
    for (const char c : s) {
        if (c == '\n') line = true;
        else if (c == ' ' || c == '\t') space = true;
        else {
            if (!out.empty() && (line || space)) out += line ? '\n' : ' ';
            space = line = false;
            out += c;
        }
    }
    return out;
}

}  // namespace

std::string latexToPlain(const std::string& latex) { return tidy(Unlatex(latex).run()); }

std::string readableText(const std::string& html) {
    std::string out;
    for (std::size_t i = 0; i < html.size();) {
        if (html[i] == '$') {
            const std::size_t end = html.find('$', i + 1);
            if (end != std::string::npos && end > i + 1) {
                std::string formula = html.substr(i + 1, end - i - 1);
                for (const auto& [from, to] : {std::pair{"&lt;", "<"}, {"&gt;", ">"}, {"&amp;", "&"}})
                    for (std::size_t at = formula.find(from); at != std::string::npos; at = formula.find(from, at + 1))
                        formula.replace(at, std::string(from).size(), to);
                out += Unlatex(formula).run();
                i = end + 1;
                continue;
            }
        }
        if (html[i] == '<' && i + 1 < html.size() && (std::isalpha(static_cast<unsigned char>(html[i + 1])) || html[i + 1] == '/')) {
            const std::size_t end = html.find('>', i);
            if (end != std::string::npos) {
                const std::string tag = html.substr(i + 1, end - i - 1);
                if (tag == "/p" || tag == "/li" || tag == "/h3" || tag == "/div" || tag == "/tr" || tag == "br" || tag == "br/") out += '\n';
                if (tag == "/td" || tag == "/th") out += ' ';
                i = end + 1;
                continue;
            }
        }
        bool entity = false;
        for (const auto& [from, to] : {std::pair{"&lt;", "<"}, {"&gt;", ">"}, {"&nbsp;", " "}, {"&amp;", "&"}})
            if (html.compare(i, std::string(from).size(), from) == 0) {
                out += to;
                i += std::string(from).size();
                entity = true;
                break;
            }
        if (!entity) out += html[i++];
    }
    return tidy(out);
}

std::vector<Suggestion> suggest(const std::string& src, const std::vector<std::string>& history) {  // o mesmo que web/sugestoes.js
    static const struct { std::vector<const char*> names; const char* text; const char* label; } words[] = {
        {{"raiz", "sqrt"}, "raiz(", "√"}, {{"cbrt"}, "cbrt(", "∛"}, {{"sen", "sin", "seno"}, "sen(", "sen"}, {{"cos", "cosseno"}, "cos(", "cos"},
        {{"tan", "tg", "tangente"}, "tan(", "tan"}, {{"ln"}, "ln(", "ln"}, {{"log", "logaritmo"}, "log(", "log"}, {{"asin", "arcsen", "arcsin"}, "asin(", "arcsen"},
        {{"acos", "arccos"}, "acos(", "arccos"}, {{"atan", "arctan", "arctg"}, "atan(", "arctg"}, {{"abs", "modulo", "módulo"}, "abs(", "|x|"},
        {{"exp"}, "exp(", "eˣ"}, {{"derivada"}, "derivada(", "d⁄dx"}, {{"int", "integral", "primitiva"}, "int(", "∫"}, {{"lim", "limite"}, "lim(", "lim"},
        {{"sum", "somatorio", "somatório"}, "sum(", "Σ"}, {{"pi"}, "pi", "π"}, {{"infinito", "inf"}, "inf", "∞"}, {{"fatorial"}, "fatorial(", "n!"}};
    std::vector<Suggestion> out;
    const auto add = [&](const std::string& label, const std::string& next) {
        if (next == src) return;
        for (const Suggestion& s : out)
            if (s.next == next) return;
        out.push_back({label, next});
    };
    std::size_t from = src.size();
    while (from > 0 && (std::isalpha(static_cast<unsigned char>(src[from - 1])) || static_cast<unsigned char>(src[from - 1]) == 0xC3 ||
                        (from > 1 && static_cast<unsigned char>(src[from - 2]) == 0xC3)))
        --from;
    std::string word = src.substr(from), head = src.substr(0, from);
    for (char& c : word) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (!word.empty())
        for (const auto& w : words)
            for (const char* name : w.names)
                if (std::string(name).rfind(word, 0) == 0) {
                    add(w.label, head + w.text);
                    break;
                }
    const bool completing = !out.empty();
    const auto ends = [&](const char* tail) {
        const std::string t = tail;
        return src.size() >= t.size() && src.compare(src.size() - t.size(), t.size(), t) == 0;
    };
    const auto then = [&](const char* label, const char* text) { add(label, src + text); };
    if (!completing) {
        const auto open = std::count(src.begin(), src.end(), '(') - std::count(src.begin(), src.end(), ')');
        bool operand = !src.empty() && std::isdigit(static_cast<unsigned char>(src.back()));
        for (const char* t : {"x", "π", ")", "²", "³", "|", "!", "∞", "e"}) operand = operand || ends(t);
        if (src.empty()) {
            then("x", "x"), then("x²", "x^2"), then("√", "raiz("), then("(", "("), then("sen", "sen(");
            then("ln", "ln("), then("∫", "int("), then("lim", "lim("), then("d⁄dx", "derivada(");
        } else if (operand) {
            if (open > 0) then(")", ")");
            if (open > 0 && (src.find("int(") != std::string::npos || src.find("lim(") != std::string::npos ||
                             src.find("sum(") != std::string::npos || src.find("C(") != std::string::npos))
                then(";", "; ");
            std::string bare = src;
            while (!bare.empty() && bare.back() == ')') bare.pop_back();
            if (!bare.empty() && bare.back() == 'x') then("x²", "²"), then("x³", "³");
            then("xⁿ", "^"), then("a⁄b", "/"), then("+", "+"), then("−", "-");
            bool relation = false;
            for (const char* r : {"=", "<", ">", "≤", "≥"}) relation = relation || src.find(r) != std::string::npos;
            if (open == 0 && !relation) then("= 0", "=0");
        } else {
            then("x", "x"), then("(", "("), then("√", "raiz("), then("π", "pi"), then("sen", "sen("), then("cos", "cos("), then("ln", "ln(");
        }
    }
    std::vector<Suggestion> result;
    if (!src.empty()) {
        // «x^2», «x^(2)» e «x²» são o mesmo começo, com ou sem espaços
        const auto same = [](const std::string& text) {
            std::string t = fromPlainText(text);
            t.erase(std::remove(t.begin(), t.end(), ' '), t.end());
            for (const auto& [from, to] : {std::pair{"^(2)", "²"}, {"^(3)", "³"}, {"^2", "²"}, {"^3", "³"}})
                for (std::size_t at = t.find(from); at != std::string::npos; at = t.find(from)) t.replace(at, std::string(from).size(), to);
            return t;
        };
        const std::string start = same(src);
        for (const std::string& past : history) {
            const std::string other = same(past);
            if (result.size() < 2 && other.size() > start.size() && other.rfind(start, 0) == 0) result.push_back({"↺ " + past, past});
        }
    }
    result.insert(result.end(), out.begin(), out.end());
    if (result.size() > 8) result.resize(8);
    return result;
}

}  // namespace ml
