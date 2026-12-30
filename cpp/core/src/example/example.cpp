#include <locale>
#include <sstream>

#include "common.h"
#include "ml/material.h"

namespace ml {
namespace detail {
namespace {

std::string trim(std::string s) {
    const auto from = s.find_first_not_of(" \t");
    if (from == std::string::npos) return "";
    return s.substr(from, s.find_last_not_of(" \t") - from + 1);
}

/// Lê um número inteiro da cadeia (nada pode sobrar).
bool plain(std::string s, double& out) {
    if (s.empty() || s.find_first_not_of("0123456789.-") != std::string::npos) return false;
    std::istringstream stream(s);
    stream.imbue(std::locale::classic());  // o ponto é o separador, qualquer que seja o sistema
    stream >> out;
    return !stream.fail() && stream.peek() == std::char_traits<char>::eof();
}

bool parse(std::string s, double& out) {
    for (std::size_t at; (at = s.find("−")) != std::string::npos;) s.replace(at, std::string("−").size(), "-");
    for (char& ch : s)
        if (ch == ',') ch = '.';
    s = trim(s);
    const auto slash = s.find('/');
    if (slash == std::string::npos) return plain(s, out);
    double p = 0, q = 0;
    if (!plain(trim(s.substr(0, slash)), p) || !plain(trim(s.substr(slash + 1)), q) || q == 0) return false;
    out = p / q;
    return true;
}

}  // namespace

std::string Input::text(const std::string& key) const {
    const auto found = values.find(key);
    return found == values.end() ? "" : trim(found->second);
}

std::string Input::label(const std::string& key) const {
    for (const Field& f : fields)
        if (f.key == key) return f.label;
    return key;
}

double Input::number(const std::string& key) const {
    double v = 0;
    if (!parse(text(key), v) || !std::isfinite(v) || std::fabs(v) > 1e6)
        complain(c.tr("«⟨0⟩» precisa de um número (até um milhão).", {label(key)}));
    return v;
}

int Input::integer(const std::string& key, int lo, int hi) const {
    const double v = number(key);
    if (v != std::floor(v) || v < lo || v > hi)
        complain(c.L(label(key) + " tem de ser um número inteiro entre " + num(lo) + " e " + num(hi) + ".",
                     label(key) + " must be a whole number from " + num(lo) + " to " + num(hi) + ".",
                     label(key) + " tiene que ser un número entero entre " + num(lo) + " y " + num(hi) + "."));
    return static_cast<int>(v);
}

std::vector<double> Input::list(const std::string& key) const {
    std::string s = text(key);
    for (char& ch : s)
        if (ch == ';') ch = ' ';
    std::istringstream words(s);
    std::vector<double> out;
    for (std::string word; words >> word;) {
        double v = 0;
        if (!parse(word, v) || std::fabs(v) > 1e6) complain(c.tr("«⟨0⟩» precisa de um número (até um milhão).", {word}));
        out.push_back(v);
    }
    return out;
}

std::string table(const std::vector<std::string>& head, const std::vector<std::vector<std::string>>& rows) {
    std::string out = "<table><tr>";
    for (const auto& h : head) out += "<th>" + h + "</th>";
    out += "</tr>";
    for (const auto& row : rows) {
        out += "<tr>";
        for (const auto& cell : row) out += "<td>" + cell + "</td>";
        out += "</tr>";
    }
    return out + "</table>";
}

std::string codeBlock(const std::string& source) {
    std::string out;
    for (char ch : source) {
        if (ch == '<') out += "&lt;";
        else if (ch == '>') out += "&gt;";
        else if (ch == '&') out += "&amp;";
        else out += ch;
    }
    return "<pre><code>" + out + "</code></pre>";
}

}  // namespace detail

namespace {

const detail::Examples& examples() {
    static const detail::Examples all = [] {
        detail::Examples e;
        detail::addFunctionExamples(e);
        detail::addNumberExamples(e);
        detail::addAlgebraExamples(e);
        detail::addDiscreteExamples(e);
        detail::addProgrammingExamples(e);
        return e;
    }();
    return all;
}

const detail::Maker& maker(const std::string& topic) {
    const auto found = examples().find(topic);
    if (found == examples().end()) throw std::invalid_argument("tema sem exemplo: " + topic);
    return found->second;
}

}  // namespace

bool hasExample(const std::string& topic) { return material::find(topic) || examples().count(topic) > 0; }

ExampleForm exampleForm(const std::string& topic, const Lang& lang) {
    if (const auto* t = material::find(topic)) return material::exampleForm(*t);
    std::mt19937 unused;
    const detail::Ctx c{unused, lang};
    const detail::Maker& m = maker(topic);
    return {m.fields(c), m.presets ? m.presets(c) : std::vector<Preset>{}};
}

Values randomValues(const std::string& topic, std::mt19937& random, const Lang& lang) {
    if (const auto* t = material::find(topic)) return material::randomValues(*t, random, lang);
    return maker(topic).random(detail::Ctx{random, lang});
}

Resolution solve(const std::string& topic, const Values& values, const Lang& lang) {
    if (const auto* t = material::find(topic)) return material::solve(*t, values, lang);
    std::mt19937 unused;
    const detail::Ctx c{unused, lang};
    const detail::Maker& m = maker(topic);
    const std::vector<Field> fields = m.fields(c);
    return m.make(c, detail::Input{c, values, fields});
}

}  // namespace ml
