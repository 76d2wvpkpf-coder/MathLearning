#include "ml/lang.h"

#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>
#include <numeric>

namespace ml {
namespace {

void replaceAll(std::string& text, const std::string& from, const std::string& to) {
    for (std::size_t at = 0; (at = text.find(from, at)) != std::string::npos; at += to.size()) text.replace(at, from.size(), to);
}

bool isLetter(const std::string& s, std::size_t i) {  // ASCII ou um carácter acentuado em UTF-8
    if (i >= s.size()) return false;
    const auto c = static_cast<unsigned char>(s[i]);
    return std::isalpha(c) || c >= 0x80;
}

std::string brazilian(std::string text) {
    static const std::pair<const char*, const char*> words[] = {
        {"Binómio", "Binômio"}, {"binómio", "binômio"}, {"binómios", "binômios"}, {"polinómio", "polinômio"},
        {"facto", "fato"}, {"acontecimentos", "eventos"}, {"acontecimento", "evento"}, {"ficheiro", "arquivo"},
        {"ficheiros", "arquivos"}, {"ecrã", "tela"}, {"utilizador", "usuário"}, {"registos", "registradores"},
        {"registo", "registrador"}, {"Apontadores", "Ponteiros"}, {"apontadores", "ponteiros"}, {"Apontador", "Ponteiro"},
        {"apontador", "ponteiro"}, {"percentagem", "porcentagem"}, {"equipa", "equipe"}, {"equipas", "equipes"},
        {"tabela de verdade", "tabela verdade"}, {"guarda", "armazena"}, {"sucessão", "sequência"}};
    for (const auto& [pt, br] : words) {
        const std::string from = pt, to = br;
        for (std::size_t at = 0; (at = text.find(from, at)) != std::string::npos; at += 1) {
            if ((at > 0 && isLetter(text, at - 1)) || isLetter(text, at + from.size())) continue;  // só palavras inteiras
            text.replace(at, from.size(), to);
        }
    }
    return text;
}

}  // namespace

std::string Lang::tr(const std::string& key, std::initializer_list<std::string> values) const {
    std::string out = key;
    if (code != "pt-PT") {
        const auto found = dictionary.find(key);
        if (found != dictionary.end()) out = found->second;
        else if (code != "pt-BR") missing.insert(key);  // o Brasil só guarda o que difere
    }
    int i = 0;
    for (const std::string& value : values) replaceAll(out, "⟨" + std::to_string(i++) + "⟩", value);
    return out;
}

std::string Lang::L(const std::string& pt, const std::string& en, const std::string& es) const {
    return code == "en" ? en : code == "es" ? es : code == "pt-BR" ? brazilian(pt) : pt;
}

std::string Lang::fmt(double n, int decimals) const {
    if (std::isnan(n)) return tr("indefinido");
    if (std::isinf(n)) return n > 0 ? "+∞" : "−∞";
    // sempre com ponto: o Qt põe o C no idioma do sistema, e o printf passaria a escrever vírgulas
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::fixed << std::setprecision(decimals) << n;
    std::string out = stream.str();
    if (out.find('.') != std::string::npos) {
        out.erase(out.find_last_not_of('0') + 1);
        if (out.back() == '.') out.pop_back();
    }
    if (out == "-0") out = "0";
    if (code != "en") replaceAll(out, ".", ",");
    replaceAll(out, "-", "−");
    return out;
}

std::string Lang::T(double n, int decimals) const {
    std::string out = fmt(n, decimals);
    replaceAll(out, "−", "-");
    replaceAll(out, ",", "{,}");
    replaceAll(out, "+∞", "+\\infty");
    replaceAll(out, "-∞", "-\\infty");
    return out;
}

std::string Lang::P(double n) const { return n < 0 ? "(" + T(n) + ")" : T(n); }
std::string Lang::S(double n) const { return n < 0 ? "- " + T(-n) : "+ " + T(n); }

std::string Lang::frac(int p, int q) const {
    if (q < 0) p = -p, q = -q;
    const int g = std::max(std::gcd(p, q), 1);
    p /= g;
    q /= g;
    if (q == 1) return T(p);
    return std::string(p < 0 ? "-" : "") + "\\frac{" + std::to_string(std::abs(p)) + "}{" + std::to_string(q) + "}";
}

std::string Lang::poly(const std::vector<double>& cs, const std::string& x) const {
    const int n = static_cast<int>(cs.size()) - 1;
    std::string out;
    for (int i = 0; i <= n; ++i) {
        const double c = cs[i];
        if (c == 0) continue;
        const int g = n - i;
        const double a = std::fabs(c);
        out += !out.empty() ? (c < 0 ? " - " : " + ") : (c < 0 ? "-" : "");
        if (!(a == 1 && g > 0)) out += T(a);
        if (g == 1) out += x;
        else if (g > 1) out += x + "^{" + std::to_string(g) + "}";
    }
    return out.empty() ? "0" : out;
}

std::string Lang::complex(double a, double b) const {
    if (b == 0) return T(a);
    std::string out = a != 0 ? T(a) + (b < 0 ? " - " : " + ") : (b < 0 ? "-" : "");
    if (std::fabs(b) != 1) out += T(std::fabs(b));
    return out + "i";
}

std::string Lang::matrix(const std::vector<std::vector<double>>& rows) const {
    std::string out = "\\begin{pmatrix}";
    for (std::size_t r = 0; r < rows.size(); ++r) {
        if (r) out += "\\\\";
        for (std::size_t c = 0; c < rows[r].size(); ++c) out += (c ? "&" : "") + T(rows[r][c]);
    }
    return out + "\\end{pmatrix}";
}

}  // namespace ml
