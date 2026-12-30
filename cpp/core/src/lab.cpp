#include "ml/lab.h"
#include "ml/material.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <functional>
#include <limits>
#include <numeric>
#include <set>
#include <sstream>

#include "ml/boolean.h"
#include "ml/combinatorics.h"
#include "ml/statistics.h"

namespace ml {
namespace {

constexpr double pi = 3.14159265358979323846;
constexpr double nan_ = std::numeric_limits<double>::quiet_NaN();
constexpr int coral = 0, blue = 1, green = 2, grey = 3;

using Function1 = std::function<double(double)>;

std::string join(const std::vector<std::string>& parts, const std::string& by) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i ? by : "") + parts[i];
    return out;
}
std::string num(long long n) { return std::to_string(n); }
std::string dollars(const std::string& tex) { return "$" + tex + "$"; }

std::string escape(const std::string& s) {
    std::string out;
    for (const char c : s) out += c == '&' ? "&amp;" : c == '<' ? "&lt;" : c == '>' ? "&gt;" : std::string(1, c);
    return out;
}
std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out{""};
    for (const char c : s)
        if (c == '\n') out.emplace_back();
        else out.back() += c;
    return out;
}
/// Código com a linha atual marcada.
std::string listing(const std::string& code, int current) {
    std::vector<std::string> lines = splitLines(code);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        lines[i] = escape(lines[i]);
        if (static_cast<int>(i) == current)
            lines[i] = "<span style=\"background-color:#ffe066; color:#1f2a44\">" + (lines[i].empty() ? " " : lines[i]) + "</span>";
    }
    return "<pre>" + join(lines, "\n") + "</pre>";
}

double get(const LabValues& v, const std::string& key, double fallback = 0) {
    const auto it = v.numbers.find(key);
    return it == v.numbers.end() ? fallback : it->second;
}
std::string text(const LabValues& v, const std::string& key) {
    const auto it = v.texts.find(key);
    return it == v.texts.end() ? "" : it->second;
}

Control slider(const std::string& key, const std::string& label, double min, double max, double step, double value) {
    Control c;
    c.key = key, c.label = label, c.min = min, c.max = max, c.step = step, c.value = value;
    return c;
}
Control buttons(const std::string& key, std::vector<Button> list, int columns) {
    Control c;
    c.kind = Control::Kind::Buttons;
    c.key = key, c.buttons = std::move(list), c.columns = columns;
    return c;
}

// ---------- desenhos ----------

Sketch plain(double cx, double cy, double span, double spanY = 0) {
    Sketch s;
    s.cx = cx, s.cy = cy, s.span = span, s.spanY = spanY;
    return s;
}
void line(Sketch& s, double x0, double y0, double x1, double y1, int colour, double pen = 0, bool dashed = false) {
    Segment segment{x0, y0, x1, y1, colour, false, dashed};
    segment.pen = pen;
    s.segments.push_back(segment);
}
void arrow(Sketch& s, double x, double y, int colour, const std::string& name = "") {
    s.segments.push_back({0, 0, x, y, colour, true});
    if (name.empty()) return;
    s.points.push_back({x, y});
    s.labels.push_back(name);
}
void circle(Sketch& s, double r, int colour, int sides = 120, double pen = 0) {
    for (int i = 0; i < sides; ++i) {
        const double a = 2 * pi * i / sides, b = 2 * pi * (i + 1) / sides;
        line(s, r * std::cos(a), r * std::sin(a), r * std::cos(b), r * std::sin(b), colour, pen);
    }
}
/// Barras de largura 0,72, uma por valor, a partir de `first`; os pontos de `dots` vão por cima.
Sketch bars(const std::vector<double>& values, double first, const std::vector<double>& dots = {}) {
    double top = 1e-9;
    for (const double v : values) top = std::max(top, v);
    for (const double v : dots) top = std::max(top, v);
    const double n = static_cast<double>(values.size());
    Sketch s = plain(first + (n - 1) / 2, top * .5, n + 1.6, top * 1.25);
    for (std::size_t i = 0; i < values.size(); ++i) {
        const double x = first + static_cast<double>(i);
        s.segments.push_back({x, 0, x, values[i], blue, false, false, .72});
    }
    for (std::size_t i = 0; i < dots.size(); ++i) s.points.push_back({first + static_cast<double>(i), dots[i]});
    return s;
}

// ---------- sucessões ----------

LabView sequence(const LabValues& v, const Lang& lang, bool geometric) {
    const double u = get(v, "u"), r = geometric ? std::round(get(v, "r") * 10) / 10 : get(v, "r");
    const int n = static_cast<int>(get(v, "n"));
    std::vector<double> terms;
    for (int i = 0; i < n; ++i) terms.push_back(geometric ? u * std::pow(r, i) : u + i * r);
    std::vector<std::string> list;
    for (int i = 0; i < std::min(n, 6); ++i) list.push_back(lang.T(terms[static_cast<std::size_t>(i)]));
    const std::string listed = join(list, ",\\; ") + (n > 6 ? ",\\; \\dots" : "");
    const double last = terms.back();

    LabView view;
    double lo = 0, hi = 0;
    for (const double t : terms) lo = std::min(lo, t), hi = std::max(hi, t);
    const double high = std::max(1.0, hi - lo);
    Sketch s = plain((n + 1) / 2.0, (lo + hi) / 2, n + 2.0, high * 1.3);
    for (int i = 0; i < n; ++i) s.points.push_back({i + 1.0, terms[static_cast<std::size_t>(i)]});
    if (!geometric) s.dashed.push_back([u, r](double x) { return x >= 1 ? u + (x - 1) * r : nan_; });
    else if (r > 0) s.dashed.push_back([u, r](double x) { return x >= 1 ? u * std::pow(r, x - 1) : nan_; });
    view.graphs.push_back(std::move(s));

    const std::string index = "u_{" + num(n) + "}=";
    view.facts.push_back({lang.tr("Termos"), dollars(listed)});
    view.facts.push_back({lang.tr("Último termo"), dollars(index + lang.T(last))});
    if (!geometric) {
        view.head = dollars("u_n=" + lang.T(u) + "+(n-1)\\cdot " + lang.P(r));
        view.facts.push_back({lang.tr("Soma"), dollars("S_{" + num(n) + "}=" + lang.T((u + last) * n / 2))});
        view.facts.push_back({lang.tr("Monotonia"), lang.tr(r > 0 ? "crescente" : r < 0 ? "decrescente" : "constante")});
    } else {
        const double sum = r == 1 ? n * u : u * (1 - std::pow(r, n)) / (1 - r);
        view.head = dollars("u_n=" + lang.T(u) + "\\cdot " + (r < 0 ? "(" + lang.T(r) + ")" : lang.T(r)) + "^{\\,n-1}");
        view.facts.push_back({lang.tr("Soma"), dollars("S_{" + num(n) + "}=" + lang.T(sum))});
        view.facts.push_back({lang.tr("Soma de todos os termos"),
                              std::fabs(r) < 1 ? dollars(lang.T(u / (1 - r))) : u != 0 ? lang.tr("a série diverge") : "$0$"});
    }
    return view;
}

// ---------- álgebra linear ----------

LabView algebra(const std::string& topic, const LabValues& v, const Lang& lang) {
    const double a = get(v, "a"), b = get(v, "b"), c = get(v, "c"), d = get(v, "d");
    LabView view;
    Sketch s = plain(0, 0, 18);
    if (topic == "vetores") {
        arrow(s, a, b, coral, "u");
        arrow(s, c, d, green, "v");
        arrow(s, a + c, b + d, blue, "u+v");
        view.head = dollars("\\vec u\\cdot\\vec v=" + lang.T(a * c + b * d)) + "<br>" +
                    dollars("\\|\\vec u\\|\\approx " + lang.T(std::hypot(a, b), 2) + "\\quad \\|\\vec v\\|\\approx " + lang.T(std::hypot(c, d), 2)) +
                    "<br>" + dollars("\\vec u+\\vec v=(" + lang.T(a + c) + ";\\,"  + lang.T(b + d) + ")");
    } else {
        // as colunas da matriz são os lados do paralelogramo
        s.area = {{0, 0}, {a, c}, {a + b, c + d}, {b, d}};
        line(s, a, c, a + b, c + d, grey);
        line(s, b, d, a + b, c + d, grey);
        arrow(s, a, c, coral);
        arrow(s, b, d, green);
        const double det = a * d - b * c;
        const std::string matrix = lang.matrix({{a, b}, {c, d}});
        if (topic == "matrizes")
            view.head = lang.tr("$A=⟨0⟩$<br>O quadrado de área 1 passa a ter área ⟨1⟩.", {matrix, lang.fmt(std::fabs(det), 2)});
        else
            view.head = lang.tr("$\\det⟨0⟩=⟨1⟩$<br>Área do paralelogramo: ⟨2⟩.", {matrix, lang.T(det), lang.fmt(std::fabs(det), 2)});
    }
    view.graphs.push_back(std::move(s));
    return view;
}

// ---------- trigonometria e números ----------

LabView trigonometry(const LabValues& v, const Lang& lang) {
    const double degrees = get(v, "g"), t = degrees * pi / 180, c = std::cos(t), s = std::sin(t);
    const bool undefined = std::fabs(c) < 1e-9;
    LabView view;
    view.head = lang.tr("$\\theta=⟨0⟩^\\circ\\approx ⟨1⟩\\text{ rad}\\quad \\cos\\theta=⟨2⟩\\quad \\sin\\theta=⟨3⟩\\quad \\tan\\theta=⟨4⟩$",
                        {lang.T(degrees), lang.T(t), lang.T(c), lang.T(s), undefined ? lang.tr("\\text{não existe}") : lang.T(s / c)});
    Sketch round = plain(0, 0, 4.4);
    circle(round, 1, blue);
    for (int i = 0; i < 40 && t > 0; ++i) {  // o arco do ângulo
        const double p = t * i / 40, q = t * (i + 1) / 40;
        line(round, .22 * std::cos(p), .22 * std::sin(p), .22 * std::cos(q), .22 * std::sin(q), blue);
    }
    line(round, 0, 0, c, s, grey);
    line(round, 0, 0, c, 0, green, 5);
    line(round, c, 0, c, s, coral, 5);
    round.points = {{c, s}};
    round.labels = {"P"};
    Sketch waves = plain(pi, 0, 7.4, 2.8);
    waves.functions = {[](double x) { return std::sin(x); }, [](double) { return nan_; }, [](double x) { return std::cos(x); }};
    line(waves, t, -1.4, t, 1.4, grey, 0, true);
    waves.points = {{t, s}, {t, c}};
    view.graphs = {std::move(round), std::move(waves)};
    view.foot = "<p>" + lang.tr("Segmento <strong style=\"color:var(--green)\">verde = cosseno</strong>, <strong style=\"color:var(--coral)\">coral = seno</strong>. Em baixo vês os mesmos valores desenhados ao longo do ângulo.") + "</p>";
    return view;
}

struct Decimal {
    long long whole = 0;
    std::string before, repeating;
};
Decimal longDivision(long long p, long long q) {
    Decimal d;
    d.whole = p / q;
    long long r = p % q;
    std::map<long long, std::size_t> seen;
    std::string digits;
    while (r && !seen.count(r) && digits.size() < 400) {
        seen[r] = digits.size();
        r *= 10;
        digits += static_cast<char>('0' + r / q);
        r %= q;
    }
    const std::size_t start = r && seen.count(r) ? seen[r] : digits.size();
    d.before = digits.substr(0, start);
    d.repeating = digits.substr(start);
    return d;
}

LabView decimals(const LabValues& v, const Lang& lang) {
    const long long p = static_cast<long long>(get(v, "p")), q = static_cast<long long>(get(v, "q"));
    const Decimal d = longDivision(p, q);
    std::string comma = lang.T(.5);  // «0,5» ou «0.5»: daqui sai o separador do idioma
    comma = comma.substr(1, comma.size() - 2);
    const std::string written = num(d.whole) + (d.before.empty() && d.repeating.empty() ? "" : comma) + d.before +
                                (d.repeating.empty() ? "" : "\\overline{" + d.repeating + "}");
    LabView view;
    view.head = "$\\dfrac{" + num(p) + "}{" + num(q) + "}=" + written + "$<br>";
    if (!d.repeating.empty())
        view.head += lang.tr("Período de ⟨0⟩ algarismo(s)⟨1⟩.",
                             {num(static_cast<long long>(d.repeating.size())),
                              d.before.empty() ? "" : lang.tr(", anteperíodo «⟨0⟩»", {d.before})});
    else view.head += lang.tr("Dízima finita: a divisão acaba.");

    long long r = p % q;
    std::string rows;
    std::set<long long> seen;
    for (int i = 0; i < 12 && r; ++i) {
        const bool again = seen.count(r) > 0;
        rows += "<tr><td>" + num(r) + (again ? " ↺" : "") + "</td><td>" + (again ? lang.tr("repete") : num(r * 10 / q)) + "</td></tr>";
        if (again) break;
        seen.insert(r);
        r = r * 10 % q;
    }
    if (!rows.empty())
        view.foot = lang.tr("<p>Passos da divisão (quando um resto se repete, os algarismos também):</p><table><tr><th>resto</th><th>algarismo seguinte</th></tr>⟨0⟩</table>", {rows});
    return view;
}

LabView polygons(const LabValues& v, const Lang& lang) {
    const int n = static_cast<int>(get(v, "n"));
    const double low = n * std::sin(pi / n), high = n * std::tan(pi / n);
    LabView view;
    view.head = lang.tr("$⟨0⟩ \\;\\lt\\; \\pi \\;\\lt\\; ⟨1⟩$<br>Com ⟨2⟩ lados, a diferença entre os dois limites é ⟨3⟩.",
                        {lang.T(low, 6), lang.T(high, 6), num(n), lang.fmt(high - low, 6)});
    Sketch s = plain(0, 0, 7.2);
    circle(s, 1, grey);
    circle(s, 1, coral, n);
    circle(s, 1 / std::cos(pi / n), blue, n);
    view.graphs.push_back(std::move(s));
    return view;
}

LabView numberE(const LabValues& v, const Lang& lang) {
    const int n = static_cast<int>(get(v, "n"));
    const double value = std::pow(1 + 1.0 / n, n);
    LabView view;
    view.head = "$\\left(1+\\frac{1}{" + num(n) + "}\\right)^{" + num(n) + "}=" + lang.T(value, 6) + "\\qquad e=" + lang.T(std::exp(1.0), 6) + "$";
    Sketch s = plain(28, 2, 64, 4);
    s.functions = {[](double x) { return x >= 1 ? std::pow(1 + 1 / x, x) : nan_; }};
    s.dashed = {[](double) { return std::exp(1.0); }};
    if (n <= 60) s.points = {{static_cast<double>(n), value}};
    view.graphs.push_back(std::move(s));
    return view;
}

LabView complexPlane(const LabValues& v, const Lang& lang) {
    const double a = get(v, "a"), b = get(v, "b"), c = get(v, "c"), d = get(v, "d");
    const bool sum = get(v, "op") == 1;
    const double re = sum ? a + c : a * c - b * d, im = sum ? b + d : a * d + b * c;
    LabView view;
    view.head = "$z=" + lang.complex(a, b) + "\\quad w=" + lang.complex(c, d) + "\\quad " + (sum ? "z+w" : "z\\cdot w") + "=" +
                lang.complex(re, im) + "$<br>$|z|=" + lang.T(std::hypot(a, b), 2) + ",\\ \\arg z=" + lang.T(std::atan2(b, a) * 180 / pi, 1) +
                "^\\circ$";
    double size = 6;
    size = std::max({size, std::fabs(re), std::fabs(im)});
    Sketch s = plain(0, 0, size * 3.2);
    arrow(s, a, b, blue, "z");
    arrow(s, c, d, green, "w");
    arrow(s, re, im, coral, sum ? "z+w" : "z·w");
    view.graphs.push_back(std::move(s));
    return view;
}

// ---------- cálculo ----------

double derivativeAt(const Function1& f, double x, double h = 1e-5) { return (f(x + h) - f(x - h)) / (2 * h); }
double simpson(const Function1& f, double a, double b, int n = 2000) {
    const double h = (b - a) / n;
    double s = f(a) + f(b);
    for (int i = 1; i < n; ++i) s += f(a + i * h) * (i % 2 ? 4 : 2);
    return s * h / 3;
}
template <class T, std::size_t N>
const T& choose(const T (&list)[N], double number) {
    return list[static_cast<std::size_t>(std::clamp(number, 1.0, static_cast<double>(N))) - 1];
}

LabView limit(const LabValues& v, const Lang& lang) {
    struct Case {
        const char* tex;
        double (*f)(double);
        double a, l;
    };
    static const Case cases[] = {
        {"\\dfrac{x^2-1}{x-1}", [](double x) { return (x * x - 1) / (x - 1); }, 1, 2},
        {"\\dfrac{\\sin x}{x}", [](double x) { return std::sin(x) / x; }, 0, 1},
        {"\\dfrac{x^2-4}{x-2}", [](double x) { return (x * x - 4) / (x - 2); }, 2, 4},
        {"\\dfrac{e^x-1}{x}", [](double x) { return (std::exp(x) - 1) / x; }, 0, 1}};
    const Case& c = choose(cases, get(v, "k"));
    const double h = std::pow(10, -get(v, "d"));
    LabView view;
    view.head = "$\\lim_{x\\to " + lang.T(c.a) + "} " + c.tex + "=" + lang.T(c.l) + "$";
    Sketch s = plain(c.a, c.l, 10, 6);
    s.functions = {c.f};
    s.holes = {{c.a, c.l}};
    s.points = {{c.a - h, c.f(c.a - h)}, {c.a + h, c.f(c.a + h)}};
    view.graphs.push_back(std::move(s));
    view.facts.push_back({lang.tr("Pela esquerda"), "$f(" + lang.T(c.a - h, 5) + ")\\approx " + lang.T(c.f(c.a - h), 6) + "$"});
    view.facts.push_back({lang.tr("Pela direita"), "$f(" + lang.T(c.a + h, 5) + ")\\approx " + lang.T(c.f(c.a + h), 6) + "$"});
    view.facts.push_back({lang.tr("Bolinha aberta"), lang.tr("a função não existe ali")});
    return view;
}

LabView tangent(const LabValues& v, const Lang& lang) {
    struct Case {
        const char* tex;
        double (*f)(double);
    };
    static const Case cases[] = {{"x^2/2", [](double x) { return x * x / 2; }},
                                 {"x^3/4 - x^2", [](double x) { return x * x * x / 4 - x * x; }},
                                 {"\\sin x", [](double x) { return std::sin(x); }},
                                 {"e^x", [](double x) { return std::exp(x); }}};
    const Case& c = choose(cases, get(v, "k"));
    const Function1 f = c.f;
    const double a = get(v, "a"), h = get(v, "h"), m = (f(a + h) - f(a)) / h, d = derivativeAt(f, a);
    LabView view;
    view.head = std::string("$f(x)=") + c.tex + "\\qquad \\dfrac{f(a+h)-f(a)}{h}=" + lang.T(m) + "\\quad\\to\\quad f'(a)=" + lang.T(d) + "$";
    Sketch s = plain(0, 0, 14);
    // a função a coral, a tangente a azul, a derivada a verde; a secante tracejada
    s.functions = {f, [f, a, d](double x) { return f(a) + d * (x - a); }, [f](double x) { return derivativeAt(f, x); }};
    s.dashed = {[f, a, m](double x) { return f(a) + m * (x - a); }};
    s.points = {{a, f(a)}, {a + h, f(a + h)}};
    s.labels = {"A", "B"};
    view.graphs.push_back(std::move(s));
    view.facts.push_back({lang.tr("Azul"), lang.tr("tangente em A")});
    view.facts.push_back({lang.tr("Tracejado"), lang.tr("secante AB")});
    view.facts.push_back({lang.tr("Verde"), lang.tr("a função derivada $f'$")});
    view.facts.push_back({lang.tr("Aqui a função"), lang.tr(d > .001 ? "está a subir" : d < -.001 ? "está a descer" : "está plana")});
    return view;
}

LabView integral(const LabValues& v, const Lang& lang) {
    struct Case {
        const char* tex;
        double (*f)(double);
    };
    static const Case cases[] = {{"x^2/4", [](double x) { return x * x / 4; }},
                                 {"\\sin x", [](double x) { return std::sin(x); }},
                                 {"x^3/4 - x", [](double x) { return x * x * x / 4 - x; }},
                                 {"e^{x/2}", [](double x) { return std::exp(x / 2); }}};
    const Case& c = choose(cases, get(v, "k"));
    const double a = get(v, "a"), b = get(v, "b");
    const int n = static_cast<int>(get(v, "n"));
    const double width = (b - a) / n, exact = simpson(c.f, a, b);
    double sum = 0;
    Sketch s = plain(0, 1, 12);
    s.functions = {c.f};
    for (int i = 0; i < n; ++i) {
        const double x = a + (i + .5) * width, y = c.f(x);
        sum += y * width;
        if (width != 0) s.segments.push_back({x, 0, x, y, blue, false, false, std::fabs(width)});
    }
    LabView view;
    view.head = "$\\int_{" + lang.T(a) + "}^{" + lang.T(b) + "} " + c.tex + "\\,dx\\approx " + lang.T(exact, 4) + "$";
    view.graphs.push_back(std::move(s));
    view.facts.push_back({lang.tr("Soma dos retângulos"), dollars(lang.T(sum, 4))});
    view.facts.push_back({lang.tr("Valor do integral"), dollars(lang.T(exact, 4))});
    view.facts.push_back({lang.tr("Erro"), dollars(lang.T(std::fabs(sum - exact), 4))});
    return view;
}

// ---------- combinatória, estatística e probabilidades ----------

LabView counting(const LabValues& v, const Lang& lang) {
    const int n = static_cast<int>(get(v, "n"));
    std::vector<std::string> list;
    std::string letters = std::string("ABCDEFGH").substr(0, static_cast<std::size_t>(n));
    do list.push_back(letters);
    while (list.size() < 120 && std::next_permutation(letters.begin(), letters.end()));
    std::vector<std::string> product;
    for (int i = n; i >= 1; --i) product.push_back(num(i));
    const std::string total = num(static_cast<long long>(factorial(n)));
    LabView view;
    view.head = "$P_{" + num(n) + "}=" + num(n) + "!=" + (n > 1 ? join(product, "\\cdot ") + "=" : "") + total + "$";
    view.foot = "<p>" + join(list, " · ") + (factorial(n) > 120 ? " …" : "") + "</p>";
    view.facts.push_back({lang.L("Permutações em linha", "Linear permutations", "Permutaciones lineales"), dollars(total)});
    view.facts.push_back({lang.L("Permutações circulares", "Circular permutations", "Permutaciones circulares"),
                          "$(" + num(n) + "-1)!=" + num(static_cast<long long>(factorial(n - 1))) + "$"});
    return view;
}

LabView choosing(const LabValues& v, const Lang& lang) {
    const int n = static_cast<int>(get(v, "n")), k = static_cast<int>(get(v, "k"));
    LabView view;
    if (k > n) {
        view.facts.push_back({"k > n", lang.L("Sem repetição não há escolhas possíveis.", "Without repetition there is no possible choice.",
                                              "Sin repetición no hay elecciones posibles.")});
        return view;
    }
    std::vector<std::string> list;
    std::vector<char> got;
    const std::function<void(int)> walk = [&](int from) {
        if (list.size() >= 80) return;
        if (static_cast<int>(got.size()) == k) {
            std::vector<std::string> names;
            for (const char c : got) names.emplace_back(1, c);
            list.push_back("{" + join(names, ",") + "}");
            return;
        }
        for (int i = from; i < n; ++i) {
            got.push_back("ABCDEFGHIJKL"[i]);
            walk(i + 1);
            got.pop_back();
        }
    };
    walk(0);
    const long long c = static_cast<long long>(combinations(n, k));
    long long power = 1;
    for (int i = 0; i < k; ++i) power *= n;
    view.head = "$C^{" + num(n) + "}_{" + num(k) + "}=\\dfrac{" + num(n) + "!}{" + num(k) + "!\\," + num(n - k) + "!}=" + num(c) + "$";
    view.foot = "<p>" + lang.L("Combinações (a ordem não conta):", "Combinations (order ignored):", "Combinaciones (sin orden):") + "</p><p>" +
                join(list, " ") + (c > 80 ? " …" : "") + "</p>";
    view.facts.push_back({lang.L("Arranjos (com ordem)", "Arrangements (ordered)", "Variaciones (con orden)"),
                          dollars(num(static_cast<long long>(arrangements(n, k))))});
    view.facts.push_back({lang.L("Arranjos com repetição", "With repetition, ordered", "Variaciones con repetición"),
                          "$" + num(n) + "^{" + num(k) + "}=" + num(power) + "$"});
    view.facts.push_back({lang.L("Combinações com repetição", "Combinations with repetition", "Combinaciones con repetición"),
                          dollars(num(static_cast<long long>(combinations(n + k - 1, k))))});
    return view;
}

LabView binomialTheorem(const LabValues& v, const Lang& lang) {
    const int n = static_cast<int>(get(v, "n"));
    std::string expansion;
    for (int k = 0; k <= n && n > 0; ++k) {
        const long long c = static_cast<long long>(combinations(n, k));
        const auto power = [](const std::string& x, int e) { return e == 0 ? "" : e == 1 ? x : x + "^{" + num(e) + "}"; };
        expansion += (k ? "+" : "") + (c == 1 ? "" : num(c)) + power("a", n - k) + power("b", k);
    }
    std::string triangle;
    for (int i = 0; i <= n; ++i) {
        std::vector<std::string> row;
        for (int k = 0; k <= i; ++k) row.push_back(num(static_cast<long long>(combinations(i, k))));
        const std::string numbers = join(row, "&nbsp;&nbsp;&nbsp;");
        triangle += "<p align=\"center\">" + (i == n ? "<b>" + numbers + "</b>" : numbers) + "</p>";
    }
    LabView view;
    view.head = "$(a+b)^{" + num(n) + "}=" + (n ? expansion : "1") + "$";
    view.foot = triangle;
    view.facts.push_back({lang.L("Soma da linha", "Row sum", "Suma de la fila"), "$2^{" + num(n) + "}=" + num(1LL << n) + "$"});
    view.facts.push_back({lang.L("Número de termos", "Number of terms", "Número de términos"), dollars(num(n + 1))});
    return view;
}

/// Os números escritos na caixa, separados por espaços ou ponto e vírgula.
std::optional<std::vector<double>> readData(const std::string& source) {
    std::string s = source;
    std::replace(s.begin(), s.end(), ';', ' ');
    std::istringstream stream(s);
    std::vector<double> out;
    for (std::string word; stream >> word;) {
        std::replace(word.begin(), word.end(), ',', '.');
        std::istringstream one(word);
        one.imbue(std::locale::classic());
        double v = 0;
        if (!(one >> v) || one.peek() != std::char_traits<char>::eof() || std::fabs(v) > 1e6) return std::nullopt;
        out.push_back(v);
    }
    if (out.size() < 2 || out.size() > 60) return std::nullopt;
    return out;
}

LabView statisticsView(const LabValues& v, const Lang& lang) {
    LabView view;
    const auto data = readData(text(v, "data"));
    if (!data) {
        view.head = lang.L("Escreve entre 2 e 60 números separados por espaços ou ponto e vírgula.",
                           "Type 2 to 60 numbers separated by spaces or semicolons.",
                           "Escribe entre 2 y 60 números separados por espacios o punto y coma.");
        return view;
    }
    std::vector<double> sorted = *data;
    std::sort(sorted.begin(), sorted.end());
    const Summary r = summarise(sorted);
    const double lo = std::floor(sorted.front()), hi = std::ceil(sorted.back());
    if (hi - lo <= 60) {
        std::vector<double> frequency(static_cast<std::size_t>(hi - lo) + 1);
        for (const double x : sorted) ++frequency[static_cast<std::size_t>(std::lround(x - lo))];
        view.graphs.push_back(bars(frequency, lo));
    }
    std::vector<std::string> modes;
    for (const double m : r.modes) modes.push_back(dollars(lang.T(m)));
    view.facts.push_back({lang.L("Média", "Mean", "Media"), dollars(lang.T(r.mean))});
    view.facts.push_back({lang.L("Mediana", "Median", "Mediana"), dollars(lang.T(r.median))});
    view.facts.push_back({lang.L("Moda", "Mode", "Moda"), modes.empty() ? lang.L("não há", "none", "no hay") : join(modes, " ")});
    view.facts.push_back({lang.L("Amplitude", "Range", "Rango"), dollars(lang.T(r.range))});
    view.facts.push_back({lang.L("Desvio-padrão", "Standard deviation", "Desviación típica"), dollars(lang.T(r.deviation))});
    return view;
}

LabView dice(const LabValues& v, const Lang& lang) {
    std::vector<double> observed, theory;
    const double total = get(v, "total");
    for (int i = 0; i < 11; ++i) {
        observed.push_back(total ? get(v, "s" + num(i)) / total : 0);
        theory.push_back((6 - std::abs(i - 5)) / 36.0);
    }
    LabView view;
    view.graphs.push_back(bars(observed, 2, theory));
    view.facts.push_back({lang.L("Lançamentos", "Rolls", "Lanzamientos"), dollars(lang.T(total))});
    view.facts.push_back({lang.L("Soma 7 observada", "Observed sum 7", "Suma 7 observada"), dollars(lang.T(observed[5]))});
    view.facts.push_back({lang.L("Soma 7 teórica", "Theoretical sum 7", "Suma 7 teórica"), "$\\frac{1}{6}\\approx " + lang.T(1 / 6.0) + "$"});
    return view;
}

LabView binomialDistribution(const LabValues& v, const Lang& lang) {
    const int n = static_cast<int>(get(v, "n"));
    const double p = get(v, "p");
    std::vector<double> values;
    double c = 1;
    for (int k = 0; k <= n; ++k) {
        values.push_back(c * std::pow(p, k) * std::pow(1 - p, n - k));
        c = c * (n - k) / (k + 1);
    }
    LabView view;
    view.head = "$X\\sim B(" + num(n) + ";\\," + lang.T(p, 2) + ")$";
    view.graphs.push_back(bars(values, 0));
    view.facts.push_back({lang.L("Valor médio", "Expected value", "Valor esperado"), "$np=" + lang.T(n * p) + "$"});
    view.facts.push_back({lang.L("Desvio-padrão", "Standard deviation", "Desviación típica"),
                          "$\\sqrt{np(1-p)}=" + lang.T(std::sqrt(n * p * (1 - p))) + "$"});
    return view;
}

// ---------- lógica ----------

constexpr int gray[] = {0, 1, 3, 2};

LabView karnaughMap(const LabValues& v, const Lang&) {
    LabView view;
    std::vector<int> ones;
    for (int m = 0; m < 16; ++m) {
        const bool on = get(v, "m" + num(m)) != 0;
        if (on) ones.push_back(m);
        view.captions["m" + num(m)] = on ? "1" : "0";
    }
    view.head = "<h3>F = " + escape(minimise({'A', 'B', 'C', 'D'}, ones)) + "</h3>";
    return view;
}

// ---------- programação ----------

/// Um subconjunto de ARM64, interpretado aqui mesmo.
struct Machine {
    struct Instruction {
        std::string op;
        std::vector<std::string> args;
        int line;
    };
    std::vector<Instruction> code;
    std::map<std::string, std::size_t> labels;
    long long x[8] = {};
    std::size_t pc = 0;
    int compare = 0, steps = 0;
    bool done = false;
    const Lang& lang;

    Machine(const std::string& source, const Lang& lang) : lang(lang) {
        const auto lines = splitLines(source);
        for (std::size_t n = 0; n < lines.size(); ++n) {
            std::string s = lines[n].substr(0, std::min(lines[n].find("//"), lines[n].find(';')));
            for (char& c : s) c = c == ',' || c == '\t' || c == '\r' ? ' ' : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            std::istringstream words(s);
            std::string word;
            if (!(words >> word)) continue;
            if (const auto colon = word.find(':'); colon != std::string::npos) {
                labels[word.substr(0, colon)] = code.size();
                word = word.substr(colon + 1);
                if (word.empty() && !(words >> word)) continue;
            }
            Instruction i{word, {}, static_cast<int>(n)};
            while (words >> word) i.args.push_back(word);
            code.push_back(std::move(i));
        }
        done = code.empty();
    }

    [[noreturn]] void fail(const Instruction& i, const std::string& pt, const std::string& en, const std::string& es) const {
        const std::string n = num(i.line + 1);
        throw std::invalid_argument(lang.L("Linha " + n + ": " + pt, "Line " + n + ": " + en, "Línea " + n + ": " + es));
    }

    void step() {
        if (done) return;
        const Instruction& i = code[pc];
        const auto arg = [&](std::size_t k) { return k < i.args.size() ? i.args[k] : std::string(); };
        const auto reg = [&](const std::string& s) -> long long& {
            if (s.size() != 2 || s[0] != 'x' || s[1] < '0' || s[1] > '7')
                fail(i, "usa registos x0 a x7.", "use registers x0 to x7.", "usa registros x0 a x7.");
            return x[s[1] - '0'];
        };
        const auto value = [&](std::string s) -> long long {
            if (!s.empty() && s[0] == '#') s.erase(0, 1);
            const std::size_t first = !s.empty() && s[0] == '-' ? 1 : 0;
            if (s.size() > first && s.size() < 16 && s.find_first_not_of("0123456789", first) == std::string::npos) return std::stoll(s);
            return reg(s);
        };
        const auto jump = [&](const std::string& label) {
            const auto it = labels.find(label);
            if (it == labels.end()) fail(i, "etiqueta desconhecida.", "unknown label.", "etiqueta desconocida.");
            pc = it->second;
        };
        const std::string& op = i.op;
        ++pc;
        constexpr long long top = 1LL << 53;  // o limite dos inteiros exatos da versão web
        const auto store = [&](double wide, long long exact) {
            if (std::fabs(wide) >= static_cast<double>(top)) fail(i, "o número ficou demasiado grande.", "the number became too large.", "el número es demasiado grande.");
            reg(arg(0)) = exact;
        };
        static const std::set<std::string> binary{"add", "sub", "mul", "sdiv", "and", "orr", "eor", "lsl", "lsr"};
        if (op == "mov") {
            const long long v = value(arg(1));
            store(static_cast<double>(v), v);
        } else if (binary.count(op)) {
            const long long p = value(arg(1)), q = value(arg(2));
            if (op == "add") store(static_cast<double>(p) + q, p + q);
            else if (op == "sub") store(static_cast<double>(p) - q, p - q);
            else if (op == "mul") {
                const double wide = static_cast<double>(p) * static_cast<double>(q);
                store(wide, std::fabs(wide) < static_cast<double>(top) ? p * q : 0);
            } else if (op == "sdiv") store(0, q ? p / q : 0);
            else if (op == "and") store(0, p & q);
            else if (op == "orr") store(0, p | q);
            else if (op == "eor") store(0, p ^ q);
            else {
                const double wide = std::floor(static_cast<double>(p) * std::pow(2.0, op == "lsl" ? static_cast<double>(q) : -static_cast<double>(q)));
                store(wide, std::fabs(wide) < static_cast<double>(top) ? static_cast<long long>(wide) : 0);
            }
        } else if (op == "cmp") {
            const long long p = value(arg(0)), q = value(arg(1));
            compare = p > q ? 1 : p < q ? -1 : 0;
        } else if (op == "b") jump(arg(0));
        else if (op == "b.eq" || op == "b.ne" || op == "b.lt" || op == "b.le" || op == "b.gt" || op == "b.ge") {
            const bool taken = op == "b.eq" ? compare == 0 : op == "b.ne" ? compare != 0 : op == "b.lt" ? compare < 0
                               : op == "b.le" ? compare <= 0 : op == "b.gt" ? compare > 0 : compare >= 0;
            if (taken) jump(arg(0));
        } else if (op == "ret") pc = code.size();
        else fail(i, "instrução «" + op + "» desconhecida.", "unknown instruction “" + op + "”.", "instrucción «" + op + "» desconocida.");
        ++steps;
        done = pc >= code.size() || steps >= 2000;
    }
};

const char* sumProgram = R"(        mov x0, #0        // soma = 0
        mov x1, #1        // i = 1
ciclo:  cmp x1, #5
        b.gt fim
        add x0, x0, x1    // soma += i
        add x1, x1, #1    // i++
        b ciclo
fim:    ret)";

LabView assembly(const LabValues& v, const Lang& lang) {
    const std::string source = text(v, "code");
    Machine m(source, lang);
    std::string error;
    try {
        for (int i = 0; i < static_cast<int>(get(v, "steps")) && !m.done; ++i) m.step();
    } catch (const std::invalid_argument& problem) {
        error = problem.what();
    }
    if (m.steps >= 2000)
        error = lang.L("Parei ao fim de 2000 instruções: há um ciclo infinito?", "Stopped after 2000 instructions: an infinite loop?",
                       "Parado tras 2000 instrucciones: ¿un bucle infinito?");
    LabView view;
    view.head = error.empty() ? "" : "<p><b>" + escape(error) + "</b></p>";
    view.foot = listing(source, m.done || !error.empty() ? -1 : m.code[m.pc].line);
    for (int i = 0; i < 8; ++i) view.facts.push_back({"x" + num(i), num(m.x[i])});
    view.facts.push_back({lang.L("Comparação", "Compare flag", "Comparación"), m.compare < 0 ? "&lt;" : m.compare > 0 ? "&gt;" : "="});
    view.facts.push_back({lang.L("Instruções", "Instructions", "Instrucciones"), num(m.steps)});
    return view;
}

/// Um passo de um programa seguido linha a linha.
struct Trace {
    int line;
    std::vector<std::pair<std::string, std::string>> variables;
    std::string note{};
};
struct Program {
    std::string name, code;
    std::vector<Trace> trace;
};

std::vector<Program> programs(const std::string& topic, const Lang& lang) {
    if (topic == "linguagemc") {
        Program loop{lang.L("Ciclo", "Loop", "Bucle"),
                     "#include <stdio.h>\n\nint main(void) {\n    int n = 5;\n    long f = 1;\n    for (int i = 2; i <= n; i++) {\n"
                     "        f = f * i;\n    }\n    printf(\"%d! = %ld\\n\", n, f);\n    return 0;\n}",
                     {{3, {{"n", "5"}}}, {4, {{"n", "5"}, {"f", "1"}}}}};
        int f = 1;
        for (int i = 2; i <= 5; ++i) {
            loop.trace.push_back({5, {{"n", "5"}, {"f", num(f)}, {"i", num(i)}}});
            f *= i;
            loop.trace.push_back({6, {{"n", "5"}, {"f", num(f)}, {"i", num(i)}}});
        }
        loop.trace.push_back({8, {{"n", "5"}, {"f", num(f)}}, "5! = " + num(f)});

        Program pointers{
            lang.L("Apontadores", "Pointers", "Punteros"),
            "#include <stdio.h>\n\nvoid troca(int *a, int *b) {\n    int t = *a;\n    *a = *b;\n    *b = t;\n}\n\nint main(void) {\n"
            "    int x = 3, y = 7;\n    troca(&x, &y);\n    printf(\"%d %d\\n\", x, y);\n    return 0;\n}",
            {{9, {{"x", "3"}, {"y", "7"}}},
             {10, {{"x", "3"}, {"y", "7"}}, lang.L("&x é o endereço de x.", "&x is the address of x.", "&x es la dirección de x.")},
             {2, {{"x", "3"}, {"y", "7"}, {"a", "&x"}, {"b", "&y"}}},
             {3, {{"x", "3"}, {"y", "7"}, {"a", "&x"}, {"b", "&y"}, {"t", "3"}},
              lang.L("*a lê o valor no endereço a.", "*a reads the value at address a.", "*a lee el valor en la dirección a.")},
             {4, {{"x", "7"}, {"y", "7"}, {"a", "&x"}, {"b", "&y"}, {"t", "3"}}},
             {5, {{"x", "7"}, {"y", "3"}, {"a", "&x"}, {"b", "&y"}, {"t", "3"}}},
             {11, {{"x", "7"}, {"y", "3"}}, "7 3"}}};

        Program array{lang.L("Vetor", "Array", "Vector"),
                      "#include <stdio.h>\n\nint main(void) {\n    int v[4] = {8, 3, 12, 5};\n    int max = v[0];\n\n"
                      "    for (int i = 1; i < 4; i++) {\n        if (v[i] > max) max = v[i];\n    }\n    printf(\"%d\\n\", max);\n    return 0;\n}",
                      {{3, {{"v", "{8, 3, 12, 5}"}}}, {4, {{"max", "8"}}}}};
        const int values[] = {8, 3, 12, 5};
        int top = 8;
        for (int i = 1; i < 4; ++i) {
            array.trace.push_back({6, {{"i", num(i)}, {"v[i]", num(values[i])}, {"max", num(top)}}});
            if (values[i] > top) {
                top = values[i];
                array.trace.push_back({7, {{"i", num(i)}, {"v[i]", num(values[i])}, {"max", num(top)}}});
            }
        }
        array.trace.push_back({9, {{"max", num(top)}}, num(top)});
        return {loop, pointers, array};
    }
    Program vector{"std::vector",
                   "#include <iostream>\n#include <vector>\n\nint main() {\n    std::vector<int> v;\n    for (int i = 1; i <= 4; i++) {\n"
                   "        v.push_back(i * i);\n    }\n    for (int x : v) std::cout << x << ' ';\n}",
                   {{4, {{"v", "{}"}, {"size()", "0"}}}}};
    std::vector<std::string> squares;
    for (int i = 1; i <= 4; ++i) {
        squares.push_back(num(i * i));
        vector.trace.push_back({6, {{"i", num(i)}, {"v", "{" + join(squares, ", ") + "}"}, {"size()", num(i)}}});
    }
    std::string printed;
    for (const auto& x : squares) {
        printed += x + " ";
        vector.trace.push_back({8, {{"x", x}, {"v", "{" + join(squares, ", ") + "}"}}, printed});
    }
    Program classes{
        lang.L("Classes", "Classes", "Clases"),
        "#include <iostream>\n\nclass Contador {\n    int valor = 0;\npublic:\n    void somar() { ++valor; }\n"
        "    int ler() const { return valor; }\n};\n\nint main() {\n    Contador a;\n    Contador &r = a;\n    Contador c;\n"
        "    r.somar();\n    c.somar();\n    c.somar();\n    std::cout << a.ler() << ' ' << c.ler();\n}",
        {{10, {{"a.valor", "0"}}},
         {11, {{"a.valor", "0"}, {"r", "→ a"}}, lang.L("r é outro nome para a.", "r is another name for a.", "r es otro nombre para a.")},
         {12, {{"a.valor", "0"}, {"r", "→ a"}, {"c.valor", "0"}},
          lang.L("c é um objeto novo, independente.", "c is a new, independent object.", "c es un objeto nuevo e independiente.")},
         {13, {{"a.valor", "1"}, {"r", "→ a"}, {"c.valor", "0"}}},
         {14, {{"a.valor", "1"}, {"r", "→ a"}, {"c.valor", "1"}}},
         {15, {{"a.valor", "1"}, {"r", "→ a"}, {"c.valor", "2"}}},
         {16, {{"a.valor", "1"}, {"c.valor", "2"}}, "1 2"}}};
    return {vector, classes};
}

LabView follow(const std::string& topic, const LabValues& v, const Lang& lang) {
    const auto all = programs(topic, lang);
    const Program& program = all[std::min(all.size() - 1, static_cast<std::size_t>(get(v, "program")))];
    const std::size_t n = program.trace.size(), k = static_cast<std::size_t>(get(v, "at")) % n;
    const Trace& step = program.trace[k];
    LabView view;
    view.head = "<h3>" + escape(program.name) + " · " + num(static_cast<long long>(k) + 1) + " / " + num(static_cast<long long>(n)) + "</h3>";
    view.foot = listing(program.code, step.line);
    if (!step.note.empty()) view.foot += "<p>" + escape(step.note) + "</p>";
    for (const auto& [name, value] : step.variables) view.facts.push_back({escape(name), escape(value)});
    return view;
}

}  // namespace

std::optional<LabSpec> labSpec(const std::string& topic, const Lang& lang) {
    if (const auto* t = material::find(topic)) return material::labSpec(*t);
    const auto tr = [&](const char* key) { return lang.tr(key); };
    LabSpec spec;
    auto& c = spec.controls;
    if (topic == "pa")
        c = {slider("u", tr("Primeiro termo u₁"), -10, 10, 1, 2), slider("r", tr("Razão r"), -5, 5, .5, 2),
             slider("n", tr("Número de termos n"), 2, 20, 1, 8)};
    else if (topic == "pg")
        c = {slider("u", tr("Primeiro termo u₁"), -10, 10, 1, 8), slider("r", tr("Razão r"), -2, 2, .1, .5),
             slider("n", tr("Número de termos n"), 2, 15, 1, 8)};
    else if (topic == "vetores")
        c = {slider("a", "u₁", -6, 6, .5, 4), slider("b", "u₂", -6, 6, .5, 1), slider("c", "v₁", -6, 6, .5, 1), slider("d", "v₂", -6, 6, .5, 3)};
    else if (topic == "matrizes")
        c = {slider("a", "a", -4, 4, .5, 2), slider("b", "b", -4, 4, .5, 1), slider("c", "c", -4, 4, .5, 0), slider("d", "d", -4, 4, .5, 2)};
    else if (topic == "determinantes")
        c = {slider("a", "a", -5, 5, .5, 3), slider("b", "b", -5, 5, .5, 1), slider("c", "c", -5, 5, .5, 1), slider("d", "d", -5, 5, .5, 3)};
    else if (topic == "trigonometria") {
        c = {slider("g", tr("Ângulo θ (graus)"), 0, 360, 1, 40)};
        c[0].animate = true;
    } else if (topic == "dizimas")
        c = {slider("p", tr("Numerador"), 1, 50, 1, 1), slider("q", tr("Denominador"), 2, 60, 1, 7)};
    else if (topic == "pi")
        c = {slider("n", tr("Número de lados"), 3, 96, 1, 6)};
    else if (topic == "e")
        c = {slider("n", tr("n (vezes por ano)"), 1, 1000, 1, 2)};
    else if (topic == "complexos")
        c = {slider("a", tr("z: parte real"), -5, 5, 1, 3), slider("b", tr("z: parte imaginária"), -5, 5, 1, 1),
             slider("c", tr("w: parte real"), -5, 5, 1, 0), slider("d", tr("w: parte imaginária"), -5, 5, 1, 1),
             slider("op", tr("Operação: 1 soma, 2 produto"), 1, 2, 1, 2)};
    else if (topic == "limites")
        c = {slider("k", tr("Exemplo (1 a 4)"), 1, 4, 1, 1), slider("d", tr("Distância ao ponto (10 elevado a −d)"), 0, 5, 1, 1)};
    else if (topic == "derivadas")
        c = {slider("k", tr("Função (1 a 4)"), 1, 4, 1, 1), slider("a", tr("Ponto x = a"), -4, 4, .25, 1),
             slider("h", tr("Distância h (secante → tangente)"), .01, 3, .01, 2)};
    else if (topic == "integrais")
        c = {slider("k", tr("Função (1 a 4)"), 1, 4, 1, 1), slider("a", tr("Início a"), -5, 5, .5, 0),
             slider("b", tr("Fim b"), -5, 5, .5, 3), slider("n", tr("Número de retângulos"), 1, 100, 1, 6)};
    else if (topic == "contagem")
        c = {slider("n", lang.L("Elementos n", "Items n", "Elementos n"), 1, 8, 1, 3)};
    else if (topic == "arranjos")
        c = {slider("n", lang.L("Elementos n", "Items n", "Elementos n"), 1, 12, 1, 5),
             slider("k", lang.L("Escolhidos k", "Chosen k", "Elegidos k"), 0, 12, 1, 3)};
    else if (topic == "newton")
        c = {slider("n", "n", 0, 10, 1, 4)};
    else if (topic == "estatistica") {
        Control data;
        data.kind = Control::Kind::Text;
        data.key = "data";
        data.label = lang.L("Dados (separados por espaços)", "Data (separated by spaces)", "Datos (separados por espacios)");
        data.text = "2 3 3 4 5 5 5 6 8 9";
        c = {data};
    } else if (topic == "probabilidade") {
        spec.intro = lang.L("Lança dois dados muitas vezes. As barras são as frequências observadas da soma; os pontos são as probabilidades teóricas.",
                            "Roll two dice many times. Bars are observed frequencies of the sum; dots are the theoretical probabilities.",
                            "Lanza dos dados muchas veces. Las barras son las frecuencias observadas de la suma; los puntos, las probabilidades teóricas.");
        c = {buttons("roll", {{"+10", "+10"}, {"+100", "+100"}, {"+1000", "+1000"}, {"clear", lang.L("Limpar", "Clear", "Borrar")}}, 4)};
    } else if (topic == "distribuicoes")
        c = {slider("n", "n", 1, 40, 1, 10), slider("p", "p", 0, 1, .05, .5)};
    else if (topic == "karnaugh") {
        spec.intro = lang.L("Mapa de Karnaugh de 4 variáveis: toca nas casas para mudar a saída.",
                            "4-variable Karnaugh map: tap the cells to change the output.",
                            "Mapa de Karnaugh de 4 variables: toca las casillas para cambiar la salida.");
        const auto bits = [](int g) { return num(g >> 1) + num(g & 1); };
        std::vector<Button> cells{{"", "AB\\CD"}};
        for (const int column : gray) cells.push_back({"", bits(column)});
        for (const int row : gray) {
            cells.push_back({"", bits(row)});
            for (const int column : gray) cells.push_back({"m" + num(row * 4 + column), "0"});
        }
        c = {buttons("map", cells, 5)};
    } else if (topic == "assembly") {
        spec.intro = lang.L("Escreve um programa e executa-o instrução a instrução. Há os registos x0 a x7.",
                            "Write a program and run it one instruction at a time. Registers x0 to x7 are available.",
                            "Escribe un programa y ejecútalo instrucción a instrucción. Hay registros x0 a x7.");
        Control code;
        code.kind = Control::Kind::Code;
        code.key = "code";
        code.text = sumProgram;
        c = {code, buttons("run", {{"step", lang.L("Passo", "Step", "Paso")}, {"all", lang.L("Executar", "Run", "Ejecutar")},
                                   {"restart", lang.L("Recomeçar", "Restart", "Reiniciar")}}, 3)};
    } else if (topic == "linguagemc" || topic == "cpp") {
        std::vector<Button> names;
        const auto all = programs(topic, lang);
        for (std::size_t i = 0; i < all.size(); ++i) names.push_back({"program" + num(static_cast<long long>(i)), all[i].name});
        c = {buttons("programs", names, 3), buttons("walk", {{"back", "←"}, {"next", lang.L("Passo", "Step", "Paso") + " →"}}, 2)};
    } else
        return std::nullopt;
    return spec;
}

LabValues labStart(const LabSpec& spec) {
    LabValues v;
    for (const Control& c : spec.controls) {
        if (c.kind == Control::Kind::Slider) v.numbers[c.key] = c.value;
        if (c.kind == Control::Kind::Text || c.kind == Control::Kind::Code) v.texts[c.key] = c.text;
    }
    // o mapa de Karnaugh começa com um exemplo desenhado
    if (std::any_of(spec.controls.begin(), spec.controls.end(), [](const Control& c) { return c.key == "map"; }))
        for (const int m : {3, 5, 7, 11, 15}) v.numbers["m" + num(m)] = 1;
    return v;
}

LabView labView(const std::string& topic, const LabValues& values, const Lang& lang) {
    if (const auto* t = material::find(topic)) return material::labView(*t, values, lang);
    if (topic == "pa") return sequence(values, lang, false);
    if (topic == "pg") return sequence(values, lang, true);
    if (topic == "vetores" || topic == "matrizes" || topic == "determinantes") return algebra(topic, values, lang);
    if (topic == "trigonometria") return trigonometry(values, lang);
    if (topic == "dizimas") return decimals(values, lang);
    if (topic == "pi") return polygons(values, lang);
    if (topic == "e") return numberE(values, lang);
    if (topic == "complexos") return complexPlane(values, lang);
    if (topic == "limites") return limit(values, lang);
    if (topic == "derivadas") return tangent(values, lang);
    if (topic == "integrais") return integral(values, lang);
    if (topic == "contagem") return counting(values, lang);
    if (topic == "arranjos") return choosing(values, lang);
    if (topic == "newton") return binomialTheorem(values, lang);
    if (topic == "estatistica") return statisticsView(values, lang);
    if (topic == "probabilidade") return dice(values, lang);
    if (topic == "distribuicoes") return binomialDistribution(values, lang);
    if (topic == "karnaugh") return karnaughMap(values, lang);
    if (topic == "assembly") return assembly(values, lang);
    if (topic == "linguagemc" || topic == "cpp") return follow(topic, values, lang);
    return {};
}

void labPress(const std::string& topic, const std::string& button, LabValues& v, std::mt19937& random) {
    auto& n = v.numbers;
    if (topic == "probabilidade") {
        if (button == "clear") {
            n.clear();
            return;
        }
        const int rolls = std::stoi(button);
        std::uniform_int_distribution<int> die(1, 6);
        for (int i = 0; i < rolls; ++i) ++n["s" + num(die(random) + die(random) - 2)];
        n["total"] += rolls;
    } else if (topic == "karnaugh") {
        n[button] = n[button] != 0 ? 0 : 1;
    } else if (topic == "assembly") {
        if (button == "step") ++n["steps"];
        else n["steps"] = button == "all" ? 2000 : 0;
    } else if (button.rfind("program", 0) == 0) {
        n["program"] = std::stoi(button.substr(7));
        n["at"] = 0;
    } else if (button == "next" || button == "back") {
        const Lang any;
        const auto all = programs(topic, any);
        const double size = static_cast<double>(all[std::min(all.size() - 1, static_cast<std::size_t>(n["program"]))].trace.size());
        n["at"] = std::fmod(n["at"] + (button == "next" ? 1 : size - 1), size);
    }
}

}  // namespace ml
