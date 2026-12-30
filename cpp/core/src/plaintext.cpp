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

}  // namespace ml
