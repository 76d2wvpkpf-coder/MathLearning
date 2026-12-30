// A leitura em voz alta: as mesmas regras de web/falar.js (as palavras vêm de lá, em speech_words.h).
#include "ml/speech.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <vector>

#include "speech_words.h"

namespace ml {
namespace {

using speech::Table;
using Strings = std::vector<std::string>;

const Table& table(const std::string& lang) { return lang == "en" ? speech::words_en : lang == "es" ? speech::words_es : speech::words_pt; }
std::string shortCode(const std::string& code) {
    const std::string two = code.substr(0, 2);
    return two == "en" || two == "es" ? two : "pt";
}

bool space(char c) { return c == ' ' || c == '\n' || c == '\t' || c == '\r'; }
bool digit(char c) { return c >= '0' && c <= '9'; }
bool letter(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }
bool one(const std::string& s) { return s.size() == 1 && letter(s[0]); }
bool among(const std::string& s, const Strings& list) { return std::find(list.begin(), list.end(), s) != list.end(); }

void replaceAll(std::string& s, const std::string& from, const std::string& to) {
    for (std::size_t at = 0; (at = s.find(from, at)) != std::string::npos; at += to.size()) s.replace(at, from.size(), to);
}

/// Junta os espaços e tira a pontuação repetida ou pendurada.
std::string tidy(const std::string& text) {
    std::string out;
    for (const char c : text) {
        if (space(c)) {
            if (!out.empty() && out.back() != ' ') out += ' ';
            continue;
        }
        if (std::string(",.;:?").find(c) != std::string::npos) {
            if (!out.empty() && out.back() == ' ') out.pop_back();
            if ((c == ',' || c == ';') && !out.empty() && (out.back() == ',' || out.back() == ';' || out.back() == ':')) continue;
            if (c == '.' && !out.empty() && out.back() == ',') out.pop_back();
        }
        out += c;
    }
    const auto loose = [](char c) { return c == ' ' || c == ',' || c == ';'; };
    while (!out.empty() && loose(out.back())) out.pop_back();
    std::size_t from = 0;
    while (from < out.size() && loose(out[from])) ++from;
    return out.substr(from);
}

Strings split(const std::string& latex) {
    Strings out;
    const std::size_t n = latex.size();
    for (std::size_t i = 0; i < n;) {
        std::size_t j = i + 1;
        const char c = latex[i];
        if (c == '\\' && j < n) {
            if (letter(latex[j]))
                while (j < n && letter(latex[j])) ++j;
            else
                ++j;
        } else if (digit(c)) {
            while (j < n && digit(latex[j])) ++j;
            for (;;) {  // 2,5 · 2{,}5 · 3.14
                const std::size_t skip = latex.compare(j, 3, "{,}") == 0 ? 3 : j < n && (latex[j] == ',' || latex[j] == '.') ? 1 : 0;
                if (!skip || j + skip >= n || !digit(latex[j + skip])) break;
                j += skip;
                while (j < n && digit(latex[j])) ++j;
            }
        } else if (latex.compare(i, 3, "{,}") == 0) {
            j = i + 3;
        } else if (space(c)) {
            while (j < n && space(latex[j])) ++j;
        } else {
            while (j < n && (static_cast<unsigned char>(latex[j]) & 0xC0) == 0x80) ++j;  // um carácter UTF-8 inteiro
        }
        out.push_back(latex.substr(i, j - i));
        i = j;
    }
    return out;
}

class Reader {
public:
    Reader(const std::string& latex, const std::string& code) : code_(code), lang_(shortCode(code)), words_(table(lang_)), tk_(split(latex)) {}

    std::string all() {
        std::string out;
        while (i_ < tk_.size()) {
            out += " " + list({});
            ++i_;
        }
        return tidy(out);
    }

private:
    std::string code_, lang_;
    const Table& words_;
    Strings tk_;
    std::size_t i_ = 0;
    bool integral_ = false;
    int depth_ = 0;

    const std::string& w(const std::string& key) const {
        static const std::string none;
        const auto found = words_.find(key);
        return found == words_.end() ? none : found->second;
    }
    std::string peek() const { return i_ < tk_.size() ? tk_[i_] : std::string(); }
    std::string spelled(const std::string& t) const {
        if (lang_ != "pt" || !one(t)) return t;
        const auto found = speech::letters.find(std::string(1, static_cast<char>(std::tolower(static_cast<unsigned char>(t[0])))));
        return found == speech::letters.end() ? t : found->second;
    }
    void skip() {
        if (i_ < tk_.size()) ++i_;
    }
    void blank() {
        while (i_ < tk_.size() && (space(tk_[i_][0]) || tk_[i_] == "\\," || tk_[i_] == "\\;" || tk_[i_] == "\\!")) ++i_;
    }
    bool simple(const std::string& s) const {
        const auto at = s.find(' ');
        return at == std::string::npos || s.substr(at + 1) == w("square") || s.substr(at + 1) == w("cube");
    }
    static bool few(const std::string& s) { return std::count(s.begin(), s.end(), ' ') <= 2; }
    std::string bracketed(const std::string& inner) const { return w("open") + ", " + inner + ", " + w("close") + ","; }

    std::string group() {
        blank();
        if (peek() != "{") return atom("");
        skip();
        const std::string out = list({"}"});
        skip();
        return out;
    }
    std::string raw() {
        blank();
        if (peek() != "{") {
            const std::string t = peek();
            skip();
            return t;
        }
        skip();
        std::string out;
        for (int depth = 0; i_ < tk_.size() && (depth || tk_[i_] != "}"); ++i_) {
            depth += tk_[i_] == "{" ? 1 : tk_[i_] == "}" ? -1 : 0;
            out += tk_[i_];
        }
        skip();
        return out;
    }
    std::pair<std::string, std::string> bounds() {
        std::pair<std::string, std::string> out;
        for (;;) {
            blank();
            if (peek() == "_") skip(), out.first = group();
            else if (peek() == "^") skip(), out.second = group();
            else return out;
        }
    }
    std::string power(const std::string& e) const {
        if (e == w("deg")) return w("deg");
        if (e == "2") return w("square");
        if (e == "3") return w("cube");
        if (e == w("prime")) return w("prime");
        return w("power") + " " + e + (simple(e) ? "" : ",");
    }
    std::string argument() {
        blank();
        if (peek() == "\\left" || peek() == "\\mleft") skip();
        if (peek() != "(") return "";
        skip();
        const std::string inner = list({")"});
        skip();
        return few(inner) ? inner : bracketed(inner);
    }
    std::string call(const std::string& name) {
        bool arc = false;
        std::string extra;
        for (;;) {
            blank();
            if (peek() == "_") {
                skip();
                extra += " " + w("base") + " " + group();
            } else if (peek() == "^") {
                skip();
                const std::string e = group();
                if (e == w("-") + " 1") arc = true;
                else extra += " " + power(e);
            } else
                break;
        }
        const std::string said = (arc ? w("arc") + " " : "") + w(name) + extra;
        const std::string inner = argument();
        return said + " " + w("of") + (inner.empty() ? "" : " " + inner);
    }

    std::string list(const Strings& ends) {
        std::string out, last;
        while (i_ < tk_.size() && !among(tk_[i_], ends)) {
            const std::string said = atom(last);
            if (said.empty()) continue;
            out += (out.empty() ? "" : " ") + said;
            last = said;
        }
        return tidy(out);
    }

    std::string atom(const std::string& previous) {
        if (i_ >= tk_.size() || depth_ > 40) {
            skip();
            return "";
        }
        ++depth_;
        std::string said = token(previous);
        --depth_;
        return said;
    }

    std::string token(const std::string& previous) {
        std::string t = tk_[i_++];
        if (space(t[0])) return "";
        if (digit(t[0])) {
            replaceAll(t, "{,}", ",");
            return t;
        }
        if (t == "{") {
            const std::string out = list({"}"});
            skip();
            return out;
        }
        if (t == "^") return power(group());
        if (t == "_") {
            const std::string e = group();
            return w("index") + " " + e;
        }
        if (t == "&") return ",";
        if (t == "{,}") return w("comma");
        if (t == "~") return "";
        if (t == "-" || t == "−") return w("-");
        if (t == "'" || t == "′") return w("prime");
        if (t == ";") return ";";
        if (t == ":") return ",";
        if (t == "(") {
            const std::string inner = list({")"});
            skip();
            const bool named = among(previous, {"f", "g", "h", "p", "q", "P", "Q", "éfe", "gê", "agá", "pê", "quê"}) ||
                               (previous.size() > w("prime").size() && previous.compare(previous.size() - w("prime").size() - 1, std::string::npos, " " + w("prime")) == 0);
            if (named) return w("of") + " " + (few(inner) ? inner : bracketed(inner));
            return ", " + bracketed(inner);
        }
        if (t == "[") return ", " + w("sopen") + ",";
        if (t == "]") return ", " + w("sclose") + ",";
        if (t == "|") {
            const std::string inner = list({"|"});
            skip();
            return w("abs") + " " + inner + ",";
        }
        if (integral_ && t == "d" && one(peek())) {
            const std::string x = peek();
            skip();
            return ", " + w("wrt") + " " + spelled(x);
        }
        if (!w(t).empty()) return w(t);
        if (t[0] != '\\') return spelled(t);
        return command(t.substr(1));
    }

    std::string command(const std::string& c) {
        if (c == "frac" || c == "dfrac" || c == "tfrac" || c == "cfrac") {
            const std::string top = raw(), bottom = raw();
            static const std::regex d(R"(^\s*(d|\\differentialD)\s*$)"), dx(R"(^\s*(?:d|\\differentialD)\s*([a-zA-Z])\s*$)");
            std::smatch variable;
            if (std::regex_match(top, d) && std::regex_match(bottom, variable, dx)) {
                const std::string inner = argument();
                return w("deriv") + " " + spelled(variable[1].str()) + ", " + w("of") + (inner.empty() ? "" : " " + inner);
            }
            const std::string a = speakMath(top, code_), b = speakMath(bottom, code_);
            if (simple(a) && simple(b)) return a + " " + w("over") + " " + b;
            return w("frac") + " " + a + ", " + w("den") + " " + b + ",";
        }
        if (c == "sqrt") {
            blank();
            std::string n;
            if (peek() == "[") {
                skip();
                n = list({"]"});
                skip();
            }
            const std::string a = group();
            const std::string name = n.empty() ? w("sqrt") : n == "3" ? w("cbrt") : w("root") + " " + n + " " + w("of");
            return name + " " + a + (simple(a) ? "" : ",");
        }
        if (c == "binom") {
            const std::string a = group(), b = group();
            return w("choose") + " " + a + ", " + w("taken") + " " + b + ",";
        }
        if (c == "overline") {
            const std::string a = group();
            const bool number = !a.empty() && std::all_of(a.begin(), a.end(), digit);
            return number ? w("period") + " " + a : a + " " + w("bar");
        }
        if (c == "bar") return group() + " " + w("bar");
        if (c == "vec" || c == "overrightarrow") return w("vec") + " " + group();
        if (c == "hat" || c == "widehat") return group() + " " + w("hat");
        if (c == "text" || c == "textrm") return raw();
        static const Strings functions{"sin", "cos", "tan", "cot", "sec", "csc", "sinh", "cosh", "tanh", "ln", "log", "exp", "max", "min", "gcd"};
        if (c == "operatorname") {
            const std::string name = raw();
            static const Table alias{{"sen", "sin"}, {"tg", "tan"}, {"cotg", "cot"}, {"cosec", "csc"}, {"arcsin", "arc sin"}, {"arccos", "arc cos"}, {"arctan", "arc tan"}};
            const std::string known = alias.count(name) ? alias.at(name) : name;
            if (known.rfind("arc ", 0) == 0) return w("arc") + " " + call(known.substr(4));
            return among(known, functions) ? call(known) : known;
        }
        if (among(c, functions)) return call(c);
        if (c == "arcsin" || c == "arccos" || c == "arctan") return w("arc") + " " + call(c.substr(3));
        if (c == "lim") {
            const auto [low, high] = bounds();
            return w("lim") + (low.empty() ? "" : ", " + w("when") + " " + low + ",") + " " + w("of");
        }
        if (c == "int" || c == "sum" || c == "prod") {
            if (c == "int") integral_ = true;
            const auto [low, high] = bounds();
            return w(c) + (low.empty() ? "" : " " + w("from") + " " + low) + (high.empty() ? "" : " " + w("until") + " " + high) + " " + w("of");
        }
        if (c == "mathbb") return group();
        if (c == "begin") {
            const std::string kind = raw();
            if (peek() == "{") raw();
            Strings rows{list({"\\\\", "\\end"})};
            while (peek() == "\\\\") {
                skip();
                rows.push_back(list({"\\\\", "\\end"}));
            }
            skip();
            raw();
            rows.erase(std::remove(rows.begin(), rows.end(), std::string()), rows.end());
            const bool matrix = kind.find("matrix") != std::string::npos || kind.find("array") != std::string::npos;
            std::string out = matrix ? w("matrix") + ", " : "";
            for (std::size_t k = 0; k < rows.size(); ++k)
                out += (k ? "; " : "") + (matrix ? w("row") + " " + std::to_string(k + 1) + ": " : std::string()) + rows[k];
            return out + ".";
        }
        if (c == "placeholder") {
            blank();
            if (peek() == "{") raw();
            return "";
        }
        if (c == "exponentialE") return spelled("e");
        if (c == "imaginaryI") return "i";
        if (c == "differentialD") {
            if (!integral_ || !one(peek())) return spelled("d");
            const std::string x = peek();
            skip();
            return ", " + w("wrt") + " " + spelled(x);
        }
        if (c == "lvert") {
            const std::string inner = list({"\\rvert"});
            skip();
            return w("abs") + " " + inner + ",";
        }
        if (c == "{") return ", " + w("bopen") + ",";
        if (c == "}") return ", " + w("bclose") + ",";
        if (c == "%") return w("%");
        if (c == "\\") return ";";
        static const Strings wrap{"mathrm", "textbf", "mathbf", "mathit", "boldsymbol", "boxed", "underline"};
        static const Strings ignored{"mleft", "mright", "big", "Big", "bigl", "bigr", "displaystyle", "limits", "nolimits", "textstyle", "left", "right"};
        if (among(c, wrap)) return group();
        if (among(c, ignored)) {
            if (peek() == ".") skip();
            return "";
        }
        if (speech::names.count(c)) return w(speech::names.at(c));
        if (speech::greek.count(c)) {
            const std::string name = speech::greek.at(c);
            return lang_ == "en" && speech::greekEn.count(name) ? speech::greekEn.at(name) : name;
        }
        if (c == "quad" || c == "qquad") return ",";
        return std::all_of(c.begin(), c.end(), letter) ? c : "";
    }
};

/// Concordâncias: «a, b pertencem», «igual à fração».
std::string agree(std::string s, const std::string& lang) {
    static const std::regex pt(R"((\S+, \S+) pertence a)"), es(R"((\S, \S) pertenece a)"), en(R"((\S, \S) belongs to)");
    if (lang == "es") return std::regex_replace(s, es, "$1 pertenecen a");
    if (lang == "en") return std::regex_replace(s, en, "$1 belong to");
    replaceAll(s, " de a fração", " da fração");
    replaceAll(s, "igual a a fração", "igual à fração");
    replaceAll(s, "igual a á ", "igual a, á ");
    return std::regex_replace(s, pt, "$1 pertencem a");
}

/// Os sinais e as letras gregas que aparecem no meio do texto.
std::string prose(std::string s, const std::string& lang) {
    const Table& w = table(lang);
    replaceAll(s, "n.º", "número");
    replaceAll(s, "π", " pi ");
    replaceAll(s, "Δ", " delta ");
    for (const auto& [sign, plain] : {std::pair{"ℝ", "R"}, {"ℕ", "N"}, {"ℤ", "Z"}, {"ℚ", "Q"}, {"ℂ", "C"}, {".º", "º"}}) replaceAll(s, sign, plain);
    for (const auto& [sign, name] : speech::signs) replaceAll(s, sign, " " + w.at(name) + " ");
    replaceAll(s, "^", " " + w.at("power") + " ");
    for (const char* mark : {"«", "»", "✓", "✗", "▸", "▾", "→", "←", "↑", "↓", "⌫"}) replaceAll(s, mark, " ");
    return tidy(s);
}

}  // namespace

std::string speakMath(const std::string& latex, const std::string& code) {
    const std::string lang = shortCode(code);
    // f: A → B lê-se «f, de A para B»
    static const std::regex arrow(R"(^\s*([a-zA-Z])\s*(?::|\\colon)([^:]+?)\\(?:to|rightarrow)(?![a-zA-Z])([\s\S]+)$)");
    std::smatch m;
    if (std::regex_match(latex, m, arrow))
        return speakMath(m[1].str(), code) + ", " + table(lang).at("from") + " " + speakMath(m[2].str(), code) + " " + table(lang).at("map") + " " + speakMath(m[3].str(), code);
    return agree(Reader(latex, code).all(), lang);
}

std::string speakText(const std::string& html, const std::string& code) {
    // as fórmulas saem primeiro, para os sinais delas não se confundirem com os do HTML
    std::vector<std::string> said;
    std::string text;
    for (std::size_t i = 0; i < html.size();) {
        const std::size_t open = html.find('$', i), close = open == std::string::npos ? open : html.find('$', open + 1);
        if (close == std::string::npos) {
            text += html.substr(i);
            break;
        }
        std::string formula = html.substr(open + 1, close - open - 1);
        replaceAll(formula, "&lt;", "<");
        replaceAll(formula, "&gt;", ">");
        replaceAll(formula, "&amp;", "&");
        text += html.substr(i, open - i) + '\x01' + std::to_string(said.size()) + '\x01';
        said.push_back(speakMath(formula, code));
        i = close + 1;
    }
    static const std::regex ends(R"(</(p|li|h1|h2|h3|div|tr|table)>|<br\s*/?>)"), cells(R"(</t[dh]>)"), tags(R"(<[^>]*>)");
    text = std::regex_replace(text, ends, ". ");
    text = std::regex_replace(text, cells, ", ");
    text = std::regex_replace(text, tags, "");
    for (const auto& [entity, plain] : {std::pair{"&lt;", "<"}, {"&gt;", ">"}, {"&nbsp;", " "}, {"&amp;", "&"}}) replaceAll(text, entity, plain);
    text = prose(text, shortCode(code));
    for (std::size_t k = 0; k < said.size(); ++k) replaceAll(text, '\x01' + std::to_string(k) + '\x01', " " + said[k] + " ");
    // pontos repetidos
    static const std::regex dots(R"(([.,;:!?])(\s*\.)+)");
    text = std::regex_replace(tidy(text), dots, "$1");
    static const std::regex with(R"((\bcom \S{1,4}(?:, \S{1,4})*) pertencem a)");
    text = std::regex_replace(text, with, "$1 pertencentes a");
    while (text.size() > 1 && (text[0] == '.' || text[0] == ' ')) text.erase(0, 1);
    return text;
}

}  // namespace ml
