#include "ml/tools.h"

#include <algorithm>
#include <cmath>
#include <optional>

#include "engine.h"
#include "fraction.h"

namespace ml {
namespace {

using cas::Fraction;
using Poly = std::vector<Fraction>;  // do grau maior para o menor
using Matrix = std::vector<std::vector<Fraction>>;
using Vector = std::vector<Fraction>;

std::string join(const std::vector<std::string>& parts, const std::string& by) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) out += (i ? by : "") + parts[i];
    return out;
}

std::string tx(const Fraction& a) {
    if (a.d == 1) return std::to_string(a.n);
    return std::string(a.n < 0 ? "-" : "") + "\\tfrac{" + std::to_string(std::llabs(a.n)) + "}{" + std::to_string(a.d) + "}";
}
std::string par(const Fraction& a) { return a.n < 0 ? "(" + tx(a) + ")" : tx(a); }
std::string sub(int i) { return "_{" + std::to_string(i) + "}"; }
bool allZero(const Poly& p) {
    return std::all_of(p.begin(), p.end(), [](const Fraction& c) { return c.zero(); });
}

/// O que as três ferramentas partilham: o idioma, o resultado e a leitura de números.
struct Tool {
    const Lang& lang;
    Calculation out;
    ml::Section steps;

    explicit Tool(const Lang& lang) : lang(lang) {
        steps.title = lang.tr("Passo a passo");
        steps.open = true;
    }
    std::string tr(const std::string& key, std::initializer_list<std::string> values = {}) const { return lang.tr(key, values); }
    [[noreturn]] void fail(const std::string& message) const { throw std::invalid_argument(message); }
    void step(const std::string& text) { steps.steps.push_back(text); }
    Calculation done() {
        if (!steps.steps.empty()) out.sections.push_back(std::move(steps));
        return std::move(out);
    }

    /// «3», «−2», «0,5» ou «1/2».
    Fraction read(const std::string& source) const {
        std::string s;
        for (std::size_t i = 0; i < source.size(); ++i) {
            if (source.compare(i, 3, "−") == 0) s += '-', i += 2;
            else if (source[i] == ',') s += '.';
            else if (source[i] != ' ') s += source[i];
        }
        const auto wrong = [&]() { fail(tr("«⟨0⟩» não é um número: usa 3, −2, 0,5 ou 1/2.", {source.empty() ? "?" : source})); };
        const auto one = [&](const std::string& t) {
            std::size_t i = 0;
            const bool negative = !t.empty() && t[0] == '-';
            if (negative) ++i;
            long long n = 0, d = 1;
            int whole = 0, decimals = 0;
            bool point = false;
            for (; i < t.size(); ++i) {
                if (t[i] == '.' && !point) {
                    point = true;
                    continue;
                }
                if (t[i] < '0' || t[i] > '9' || (point ? ++decimals > 6 : ++whole > 9)) wrong();
                n = n * 10 + (t[i] - '0');
                if (point) d *= 10;
            }
            if (!whole && !decimals) wrong();
            return Fraction(negative ? -n : n, d);
        };
        const auto slash = s.find('/');
        const Fraction top = one(s.substr(0, slash));
        if (slash == std::string::npos) return top;
        const Fraction bottom = one(s.substr(slash + 1));
        if (bottom.zero()) wrong();
        return top / bottom;
    }
};

// ---------- polinómios ----------

/// De um número calculado pelo leitor de expressões para a fração que ele representa.
Fraction fromNumber(double v) {
    double x = v, whole = std::floor(x);
    long long h0 = static_cast<long long>(whole), h1 = 1, k0 = 1, k1 = 0;
    for (int i = 0; i < 30 && std::fabs(static_cast<double>(h0) / k0 - v) > 1e-11 * std::max(1.0, std::fabs(v)); ++i) {
        x = 1 / (x - whole);
        whole = std::floor(x);
        if (std::fabs(whole) > 1e12) break;
        const long long a = static_cast<long long>(whole);
        const long long h = Fraction::plus(Fraction::times(a, h0), h1), k = Fraction::plus(Fraction::times(a, k0), k1);
        h1 = h0, h0 = h, k1 = k0, k0 = k;
    }
    return {h0, k0};
}

Poly trim(const Poly& p) {
    std::size_t i = 0;
    while (i + 1 < p.size() && p[i].zero()) ++i;
    return Poly(p.begin() + static_cast<std::ptrdiff_t>(i), p.end());
}
Poly add(const Poly& a, const Poly& b, int sign = 1) {
    const std::size_t n = std::max(a.size(), b.size());
    Poly r(n);
    for (std::size_t i = 0; i < a.size(); ++i) r[n - a.size() + i] = a[i];
    for (std::size_t i = 0; i < b.size(); ++i) r[n - b.size() + i] = r[n - b.size() + i] + (sign > 0 ? b[i] : -b[i]);
    return trim(r);
}
Poly multiply(const Poly& a, const Poly& b) {
    Poly r(a.size() + b.size() - 1);
    for (std::size_t i = 0; i < a.size(); ++i)
        for (std::size_t j = 0; j < b.size(); ++j) r[i + j] = r[i + j] + a[i] * b[j];
    return trim(r);
}
Poly monomial(const Fraction& c, std::size_t degree) {
    Poly m(degree + 1);
    m[0] = c;
    return m;
}
std::string polyTex(const Poly& p) {
    std::string out;
    const int n = static_cast<int>(p.size()) - 1;
    for (int i = 0; i <= n; ++i) {
        const Fraction c = p[static_cast<std::size_t>(i)];
        if (c.zero()) continue;
        const int e = n - i;
        const Fraction a = c.abs();
        const std::string x = e == 0 ? "" : e == 1 ? "x" : "x^{" + std::to_string(e) + "}";
        out += out.empty() ? (c.n < 0 ? "-" : "") : (c.n < 0 ? " - " : " + ");
        out += (e && a == Fraction(1) ? "" : tx(a)) + x;
    }
    return out.empty() ? "0" : out;
}
Fraction valueAt(const Poly& p, const Fraction& a) {
    Fraction s;
    for (const Fraction& c : p) s = s * a + c;
    return s;
}
Poly horner(const Poly& p, const Fraction& a) {
    Poly out;
    for (std::size_t i = 0; i < p.size(); ++i) out.push_back(i ? p[i] + a * out[i - 1] : p[i]);
    return out;
}
/// O quadro de Ruffini.
std::string ruffini(const Poly& p, const Fraction& a) {
    const Poly r = horner(p, a);
    std::vector<std::string> top, middle, bottom;
    for (const Fraction& c : p) top.push_back(tx(c));
    for (std::size_t i = 0; i + 1 < p.size(); ++i) middle.push_back(tx(r[i] * a));
    for (const Fraction& c : r) bottom.push_back(tx(c));
    return "$\\begin{array}{c|" + std::string(p.size(), 'c') + "} & " + join(top, " & ") + " \\\\ " + tx(a) + " & & " +
           join(middle, " & ") + " \\\\ \\hline & " + join(bottom, " & ") + " \\end{array}$";
}
/// «(x − a)».
std::string binomial(const Fraction& a) { return "\\left(x " + std::string(a.n < 0 ? "+ " : "- ") + tx(a.abs()) + "\\right)"; }

std::vector<long long> divisors(long long n) {
    n = std::llabs(n);
    std::vector<long long> out;
    for (long long k = 1; k * k <= n; ++k)
        if (n % k == 0) out.push_back(k), out.push_back(n / k);
    return out;
}

/// Uma raiz racional de `p`, se houver.
std::optional<Fraction> rationalRoot(const Poly& p) {
    long long l = 1;
    for (const Fraction& c : p) l = Fraction::times(l / std::gcd(l, c.d), c.d);
    const long long first = Fraction::times(p.front().n, l / p.front().d), last = Fraction::times(p.back().n, l / p.back().d);
    if (std::llabs(first) > 10000000 || std::llabs(last) > 10000000) return std::nullopt;
    for (const long long u : divisors(last))
        for (const long long v : divisors(first))
            for (const int s : {1, -1}) {
                const Fraction a(s * u, v);
                try {
                    if (valueAt(p, a).zero()) return a;
                } catch (const cas::TooBig&) {  // um candidato enorme não é raiz de coeficientes pequenos
                }
            }
    return std::nullopt;
}

struct Factored {
    std::vector<Fraction> exact;
    std::vector<std::complex<double>> approximate;
    std::string product;
};

/// Primeiro as raízes racionais (Ruffini), depois a fórmula do 2.º grau, e só no fim valores aproximados.
Factored factor(Tool& tool, const cas::Engine& engine, Poly p) {
    Factored out;
    std::vector<std::string> factors;
    int zeros = 0;
    while (p.size() > 1 && p.back().zero()) {
        p.pop_back();
        out.exact.push_back({});
        ++zeros;
        tool.step(tool.tr("Não há termo independente: $x = 0$ é raiz e põe-se $x$ em evidência."));
    }
    if (zeros) factors.push_back(zeros > 1 ? "x^{" + std::to_string(zeros) + "}" : "x");
    while (p.size() > 2) {
        const auto a = rationalRoot(p);
        if (!a) break;
        tool.step(tool.tr("$x = ⟨0⟩$ é raiz. Divide-se por Ruffini:", {tx(*a)}) + " " + ruffini(p, *a));
        out.exact.push_back(*a);
        factors.push_back(binomial(*a));
        p = horner(p, *a);
        p.pop_back();
    }
    const Fraction lead = p.front();
    const auto monic = [&] {
        Poly m;
        for (const Fraction& c : p) m.push_back(c / lead);
        return m;
    };
    if (p.size() == 2) {
        const Fraction a = -p[1] / p[0];
        out.exact.push_back(a);
        factors.push_back(binomial(a));
    } else if (p.size() == 3) {
        const double a = p[0].value(), b = p[1].value(), c = p[2].value(), delta = b * b - 4 * a * c;
        const double middle = -b / (2 * a), half = std::sqrt(std::fabs(delta)) / (2 * std::fabs(a));
        tool.step(tool.tr("Fórmula resolvente em $⟨0⟩$: $\\Delta = ⟨1⟩$.", {polyTex(p), engine.nice(delta)}));
        if (delta >= 0) out.approximate = {middle + half, middle - half};
        else out.approximate = {{middle, half}, {middle, -half}};
        factors.push_back("\\left(" + polyTex(monic()) + "\\right)");
    } else if (p.size() > 3) {
        // método de Durand-Kerner: todas as raízes ao mesmo tempo
        const Poly m = monic();
        const std::size_t n = m.size() - 1;
        std::vector<std::complex<double>> z;
        for (std::size_t k = 0; k < n; ++k) z.push_back(std::pow(std::complex<double>(.4, .9), static_cast<double>(k + 1)));
        for (int round = 0; round < 300; ++round)
            for (std::size_t i = 0; i < n; ++i) {
                std::complex<double> value = 0, denominator = 1;
                for (const Fraction& c : m) value = value * z[i] + c.value();
                for (std::size_t j = 0; j < n; ++j)
                    if (j != i) denominator *= z[i] - z[j];
                if (std::norm(denominator) > 1e-30) z[i] -= value / denominator;
            }
        for (const auto& w : z) out.approximate.push_back({w.real(), std::fabs(w.imag()) < 1e-7 ? 0 : w.imag()});
        tool.step(tool.tr("O que sobra não tem raízes racionais: as restantes são calculadas por aproximação."));
        factors.push_back("\\left(" + polyTex(monic()) + "\\right)");
    }
    const std::string coefficient = lead == Fraction(1) ? "" : lead == Fraction(-1) ? "-" : tx(lead);
    out.product = coefficient + join(factors, "");
    if (out.product.empty()) out.product = "1";
    return out;
}

void graphOf(Tool& tool, const Poly& p, const std::vector<std::pair<double, double>>& points) {
    std::vector<double> c;
    for (const Fraction& k : p) c.push_back(k.value());
    const auto f = [c](double x) {
        double v = 0;
        for (const double k : c) v = v * x + k;
        return v;
    };
    // a janela mostra os pontos e um pouco da curva à volta
    double lo = -4, hi = 4, low = -2, high = 2;
    for (const auto& [x, y] : points)
        if (std::fabs(x) < 40) lo = std::min(lo, x), hi = std::max(hi, x);
    const double cx = (lo + hi) / 2;
    for (const double x : {0.0, cx - 2, cx, cx + 2})
        if (const double y = f(x); std::fabs(y) <= 15) low = std::min(low, y), high = std::max(high, y);
    for (const auto& [x, y] : points)
        if (std::fabs(y) < 60) low = std::min(low, y), high = std::max(high, y);
    Sketch s{{f}, points};
    s.span = std::max(12.0, (hi - lo) * 1.35);
    s.cx = cx;
    s.cy = (low + high) / 2;
    s.spanY = std::max(10.0, (high - low) * 1.35);
    tool.out.graph = std::move(s);
}

Calculation polynomials(Tool& tool, const std::string& op, const std::string& pText, const std::string& qText, const std::string& aText) {
    cas::Engine engine(tool.lang);
    const auto poly = [&](const std::string& text, const std::string& name) {
        const cas::Input in = engine.parse(text);
        std::optional<cas::Poly> c;
        if (in.type == cas::Input::Type::Function || in.type == cas::Input::Type::Expression) c = cas::toPoly(cas::simplify(in.lhs));
        if (!c || c->size() > 13 ||
            std::any_of(c->begin(), c->end(), [](double v) { return !std::isfinite(v) || std::fabs(v) > 1e9; }))
            tool.fail(tool.tr("⟨0⟩ tem de ser um polinómio em x (até ao grau 12).", {name}));
        Poly out;
        for (const double v : *c) out.push_back(fromNumber(v));
        return trim(out);
    };
    const Poly P = poly(pText, "P(x)");
    if (op == "val") {
        const Fraction a = tool.read(aText), v = valueAt(P, a);
        tool.step("$P(x) = " + polyTex(P) + "$");
        tool.step(ruffini(P, a));
        tool.step(tool.tr("O último número do quadro é $P(⟨0⟩)$.", {tx(a)}));
        tool.out.answer = "$P(" + tx(a) + ") = " + tx(v) + "$";
        graphOf(tool, P, {{a.value(), v.value()}});
    } else if (op == "der") {
        const std::size_t n = P.size() - 1;
        Poly d;
        for (std::size_t i = 0; i < n; ++i) d.push_back(P[i] * Fraction(static_cast<long long>(n - i)));
        if (d.empty()) d.push_back({});
        tool.step("$P(x) = " + polyTex(P) + "$");
        tool.step(tool.tr("Cada termo $a x^n$ passa a $n\\,a x^{n-1}$; as constantes desaparecem."));
        tool.out.answer = "$P'(x) = " + polyTex(trim(d)) + "$";
        graphOf(tool, trim(d), {});
    } else if (op == "roots") {
        if (P.size() < 2) tool.fail(tool.tr("Um polinómio constante não tem raízes para procurar."));
        tool.step("$P(x) = " + polyTex(P) + "$");
        const Factored r = factor(tool, engine, P);
        std::vector<std::string> list;
        std::vector<std::pair<double, double>> points;
        const auto addRoot = [&](const std::string& text, std::complex<double> z) {
            if (std::find(list.begin(), list.end(), "$" + text + "$") == list.end()) list.push_back("$" + text + "$");
            if (z.imag() == 0 && std::fabs(z.real()) < 40) points.push_back({z.real(), 0});
        };
        for (const Fraction& a : r.exact) addRoot(tx(a), a.value());
        for (const auto& z : r.approximate) addRoot(engine.tex(cas::value(z)), z);
        tool.out.answer = tool.tr("Raízes") + ": " + join(list, ", &nbsp; ") + "<br>" + tool.tr("Fatorizado") + ": $P(x) = " + r.product + "$";
        graphOf(tool, P, points);
    } else {
        const Poly Q = poly(qText, "Q(x)");
        if (op == "div") {
            if (allZero(Q)) tool.fail(tool.tr("Não se pode dividir pelo polinómio zero."));
            tool.step("$P(x) = " + polyTex(P) + ", \\quad Q(x) = " + polyTex(Q) + "$");
            Poly rest = P, quotient{Fraction()};
            while (rest.size() >= Q.size() && !allZero(rest)) {
                const Poly term = monomial(rest[0] / Q[0], rest.size() - Q.size()), taken = multiply(term, Q);
                Poly next = add(rest, taken, -1);
                tool.step(tool.tr("Termo do quociente: $⟨0⟩$. Subtrai-se $⟨1⟩$ e fica $⟨2⟩$.", {polyTex(term), polyTex(taken), polyTex(next)}));
                quotient = add(quotient, term);
                if (next.size() >= rest.size()) next.erase(next.begin());
                rest = next.empty() ? Poly{Fraction()} : trim(next);
                if (rest.size() == 1 && rest[0].zero()) break;
            }
            tool.out.answer = tool.tr("Quociente") + ": $" + polyTex(quotient) + "$<br>" + tool.tr("Resto") + ": $" + polyTex(rest) + "$";
        } else {
            const Poly R = op == "mul" ? multiply(P, Q) : add(P, Q, op == "sum" ? 1 : -1);
            const std::string sign = op == "sum" ? "+" : op == "dif" ? "-" : "\\times";
            tool.step("$\\left(" + polyTex(P) + "\\right) " + sign + " \\left(" + polyTex(Q) + "\\right)$");
            if (op == "mul")
                for (std::size_t i = 0; i < P.size(); ++i)
                    if (!P[i].zero()) {
                        const Poly term = monomial(P[i], P.size() - 1 - i);
                        tool.step("$\\left(" + polyTex(term) + "\\right)\\left(" + polyTex(Q) + "\\right) = " + polyTex(multiply(term, Q)) + "$");
                    }
            tool.step(tool.tr("Juntam-se os termos do mesmo grau."));
            tool.out.answer = "$" + polyTex(R) + "$";
            graphOf(tool, R, {});
        }
    }
    return tool.done();
}

// ---------- matrizes ----------

std::string matrixTex(const Matrix& m, std::size_t bar = 0) {
    std::vector<std::string> rows;
    for (const auto& r : m) {
        std::vector<std::string> cells;
        for (const Fraction& v : r) cells.push_back(tx(v));
        rows.push_back(join(cells, " & "));
    }
    if (!bar) return "\\begin{pmatrix} " + join(rows, " \\\\ ") + " \\end{pmatrix}";
    return "\\left(\\begin{array}{" + std::string(m[0].size() - bar, 'c') + "|" + std::string(bar, 'c') + "} " + join(rows, " \\\\ ") +
           " \\end{array}\\right)";
}

/// «L₃ ← L₃ − 2 L₁».
std::string rowOperation(std::size_t i, std::size_t pivot, const Fraction& k, const Matrix& m, std::size_t bar) {
    const std::string a = "L" + sub(static_cast<int>(i) + 1), b = "L" + sub(static_cast<int>(pivot) + 1);
    return "$" + a + " \\leftarrow " + a + (k.n < 0 ? " + " : " - ") + tx(k.abs()) + "\\, " + b + ": \\quad " + matrixTex(m, bar) + "$";
}
std::string rowSwap(std::size_t i, std::size_t j, const Matrix& m, std::size_t bar) {
    return "$L" + sub(static_cast<int>(i) + 1) + " \\leftrightarrow L" + sub(static_cast<int>(j) + 1) + ": \\quad " + matrixTex(m, bar) + "$";
}

struct Reduced {
    Matrix m;
    std::vector<std::string> steps;
    std::vector<std::size_t> pivots;
};

/// Eliminação de Gauss-Jordan sobre as primeiras `columns` colunas, com cada operação escrita.
Reduced reduceRows(Matrix m, std::size_t columns, std::size_t bar) {
    Reduced out;
    std::size_t row = 0;
    for (std::size_t c = 0; c < columns && row < m.size(); ++c) {
        std::size_t p = row;
        while (p < m.size() && m[p][c].zero()) ++p;
        if (p == m.size()) continue;
        if (p != row) {
            std::swap(m[p], m[row]);
            out.steps.push_back(rowSwap(row, p, m, bar));
        }
        const Fraction inverse = Fraction(1) / m[row][c];
        if (!(inverse == Fraction(1))) {
            for (Fraction& v : m[row]) v = v * inverse;
            const std::string l = "L" + sub(static_cast<int>(row) + 1);
            out.steps.push_back("$" + l + " \\leftarrow " + tx(inverse) + "\\, " + l + ": \\quad " + matrixTex(m, bar) + "$");
        }
        for (std::size_t i = 0; i < m.size(); ++i) {
            if (i == row || m[i][c].zero()) continue;
            const Fraction k = m[i][c];
            for (std::size_t j = 0; j < m[i].size(); ++j) m[i][j] = m[i][j] - k * m[row][j];
            out.steps.push_back(rowOperation(i, row, k, m, bar));
        }
        out.pivots.push_back(c);
        ++row;
    }
    out.m = std::move(m);
    return out;
}

Fraction determinant(Tool& tool, Matrix m) {
    const std::size_t n = m.size();
    if (n == 1) return m[0][0];
    if (n == 2) {
        const Fraction v = m[0][0] * m[1][1] - m[0][1] * m[1][0];
        tool.step("$\\det A = " + par(m[0][0]) + "\\cdot" + par(m[1][1]) + " - " + par(m[0][1]) + "\\cdot" + par(m[1][0]) + " = " + tx(v) + "$");
        return v;
    }
    Fraction v(1);
    tool.step(tool.tr("Põe-se a matriz em triângulo; o determinante é o produto da diagonal (cada troca de linhas muda o sinal)."));
    for (std::size_t c = 0; c < n; ++c) {
        std::size_t p = c;
        while (p < n && m[p][c].zero()) ++p;
        if (p == n) {
            tool.step(tool.tr("Há uma coluna sem pivô: o determinante é zero."));
            return {};
        }
        if (p != c) {
            std::swap(m[p], m[c]);
            v = -v;
            tool.step(rowSwap(c, p, m, 0));
        }
        for (std::size_t i = c + 1; i < n; ++i) {
            if (m[i][c].zero()) continue;
            const Fraction k = m[i][c] / m[c][c];
            for (std::size_t j = 0; j < n; ++j) m[i][j] = m[i][j] - k * m[c][j];
            tool.step(rowOperation(i, c, k, m, 0));
        }
        v = v * m[c][c];
    }
    tool.step("$\\det A = " + tx(v) + "$");
    return v;
}

void solveSystem(Tool& tool, const Matrix& a, const Vector& b) {
    const std::size_t n = a[0].size();
    Matrix augmented = a;
    for (std::size_t i = 0; i < a.size(); ++i) augmented[i].push_back(b[i]);
    const Reduced r = reduceRows(augmented, n, 1);
    tool.steps.steps = r.steps;
    for (const auto& row : r.m)
        if (std::all_of(row.begin(), row.end() - 1, [](const Fraction& v) { return v.zero(); }) && !row[n].zero()) {
            tool.out.answer = tool.tr("Sistema impossível: não tem solução.");
            return;
        }
    static const char* names[] = {"x", "y", "z", "w", "t"};
    std::vector<std::size_t> free;
    for (std::size_t j = 0; j < n; ++j)
        if (std::find(r.pivots.begin(), r.pivots.end(), j) == r.pivots.end()) free.push_back(j);
    std::vector<std::string> solutions;
    for (std::size_t j = 0; j < n; ++j) {
        const auto at = std::find(r.pivots.begin(), r.pivots.end(), j);
        if (at == r.pivots.end()) continue;
        const auto i = static_cast<std::size_t>(at - r.pivots.begin());
        std::string s = r.m[i][n].zero() ? "" : tx(r.m[i][n]);
        for (const std::size_t f : free) {
            const Fraction k = -r.m[i][f];
            if (k.zero()) continue;
            s += k.n < 0 ? "-" : s.empty() ? "" : "+";
            s += (k.abs() == Fraction(1) ? "" : tx(k.abs())) + names[f];
        }
        solutions.push_back("$" + std::string(names[j]) + " = " + (s.empty() ? "0" : s) + "$");
    }
    tool.out.answer = join(solutions, ", &nbsp; ");
    if (!free.empty()) {
        std::vector<std::string> list;
        for (const std::size_t f : free) list.push_back("$" + std::string(names[f]) + "$");
        tool.out.answer += "<br>" + tool.tr("Indeterminado: ⟨0⟩ pode ser qualquer número.", {join(list, ", ")});
    }
}

Calculation matrices(Tool& tool, const std::string& op, const Cells& aText, const Cells& bText, const std::vector<std::string>& column,
                     const std::string& kText) {
    const auto read = [&](const Cells& cells) {
        if (cells.empty() || cells.size() > 5 || cells[0].empty() || cells[0].size() > 5) tool.fail(tool.tr("A matriz não pode estar vazia."));
        Matrix m;
        for (const auto& row : cells) {
            m.emplace_back();
            for (const auto& cell : row) m.back().push_back(tool.read(cell));
        }
        return m;
    };
    const Matrix A = read(aText);
    const auto square = [&] {
        if (A.size() != A[0].size()) tool.fail(tool.tr("Esta operação precisa de uma matriz quadrada."));
    };
    if (op == "sum" || op == "dif") {
        const Matrix B = read(bText);
        if (A.size() != B.size() || A[0].size() != B[0].size()) tool.fail(tool.tr("Para somar ou subtrair, A e B têm de ter o mesmo tamanho."));
        const std::string sign = op == "sum" ? "+" : "-";
        std::vector<std::string> rows;
        Matrix R = A;
        for (std::size_t i = 0; i < A.size(); ++i) {
            std::vector<std::string> cells;
            for (std::size_t j = 0; j < A[i].size(); ++j) {
                cells.push_back(tx(A[i][j]) + " " + sign + " " + par(B[i][j]));
                R[i][j] = op == "sum" ? A[i][j] + B[i][j] : A[i][j] - B[i][j];
            }
            rows.push_back(join(cells, " & "));
        }
        tool.step(tool.tr("Faz-se a operação entrada a entrada."));
        tool.step("$\\begin{pmatrix} " + join(rows, " \\\\ ") + " \\end{pmatrix}$");
        tool.out.answer = "$A " + sign + " B = " + matrixTex(R) + "$";
    } else if (op == "mul") {
        const Matrix B = read(bText);
        if (A[0].size() != B.size()) tool.fail(tool.tr("Para multiplicar, as colunas de A têm de ser tantas como as linhas de B."));
        Matrix R(A.size(), Vector(B[0].size()));
        for (std::size_t i = 0; i < A.size(); ++i)
            for (std::size_t j = 0; j < B[0].size(); ++j) {
                std::vector<std::string> terms;
                for (std::size_t k = 0; k < B.size(); ++k) {
                    R[i][j] = R[i][j] + A[i][k] * B[k][j];
                    terms.push_back(par(A[i][k]) + "\\cdot" + par(B[k][j]));
                }
                tool.step("$c_{" + std::to_string(i + 1) + std::to_string(j + 1) + "} = " + join(terms, " + ") + " = " + tx(R[i][j]) + "$");
            }
        tool.out.answer = "$A \\times B = " + matrixTex(R) + "$";
    } else if (op == "k") {
        const Fraction k = tool.read(kText);
        Matrix R = A;
        for (auto& row : R)
            for (Fraction& v : row) v = k * v;
        tool.step(tool.tr("Cada entrada é multiplicada por k."));
        tool.out.answer = "$" + tx(k) + "\\,A = " + matrixTex(R) + "$";
    } else if (op == "t") {
        Matrix R(A[0].size(), Vector(A.size()));
        for (std::size_t i = 0; i < A.size(); ++i)
            for (std::size_t j = 0; j < A[0].size(); ++j) R[j][i] = A[i][j];
        tool.step(tool.tr("As linhas passam a colunas."));
        tool.out.answer = "$A^{T} = " + matrixTex(R) + "$";
    } else if (op == "det") {
        square();
        const Fraction d = determinant(tool, A);
        tool.out.answer = "$\\det A = " + tx(d) + "$";
    } else if (op == "inv") {
        square();
        const std::size_t n = A.size();
        Matrix augmented = A;
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j) augmented[i].push_back(i == j ? 1 : 0);
        const Reduced r = reduceRows(augmented, n, n);
        tool.step("$[A\\,|\\,I] = " + matrixTex(augmented, n) + "$");
        for (const auto& line : r.steps) tool.step(line);
        if (r.pivots.size() < n) tool.out.answer = tool.tr("A matriz não tem inversa (o determinante é zero).");
        else {
            Matrix inverse;
            for (const auto& row : r.m) inverse.emplace_back(row.begin() + static_cast<std::ptrdiff_t>(n), row.end());
            tool.out.answer = "$A^{-1} = " + matrixTex(inverse) + "$";
        }
    } else if (op == "rank") {
        const Reduced r = reduceRows(A, A[0].size(), 0);
        tool.steps.steps = r.steps;
        if (r.steps.empty()) tool.step(tool.tr("A matriz já está em escada."));
        tool.out.answer = tool.tr("car A") + " $= " + std::to_string(r.pivots.size()) + "$";
    } else {
        if (column.size() != A.size()) tool.fail(tool.tr("A matriz não pode estar vazia."));
        Vector b;
        for (const auto& cell : column) b.push_back(tool.read(cell));
        solveSystem(tool, A, b);
    }
    return tool.done();
}

// ---------- vetores ----------

std::string vectorTex(const Vector& v) {
    std::vector<std::string> parts;
    for (const Fraction& x : v) parts.push_back(tx(x));
    return "(" + join(parts, ";\\,") + ")";
}
Fraction dot(const Vector& a, const Vector& b) {
    Fraction s;
    for (std::size_t i = 0; i < a.size(); ++i) s = s + a[i] * b[i];
    return s;
}

Calculation vectors(Tool& tool, const std::string& op, const std::vector<std::string>& uText, const std::vector<std::string>& vText,
                    const std::string& kText) {
    cas::Engine engine(tool.lang);
    Vector u, v;
    for (const auto& s : uText) u.push_back(tool.read(s));
    for (const auto& s : vText) v.push_back(tool.read(s));
    if (u.size() < 2 || u.size() > 5 || u.size() != v.size()) tool.fail(tool.tr("A matriz não pode estar vazia."));

    struct Arrow {
        Vector w;
        int colour;
        std::string name;
    };
    const std::vector<Arrow> base{{u, 0, "u"}, {v, 2, "v"}};
    const auto draw = [&](const std::vector<Arrow>& arrows) {
        if (u.size() != 2) return;  // só se desenha no plano
        Sketch s{{}, {}};
        double size = 3;
        for (const Arrow& a : arrows) {
            const double x = a.w[0].value(), y = a.w[1].value();
            s.segments.push_back({0, 0, x, y, a.colour, true});
            s.points.push_back({x, y});
            s.labels.push_back(a.name);
            size = std::max({size, std::fabs(x), std::fabs(y)});
        }
        s.span = size * 3;
        tool.out.graph = std::move(s);
    };
    const auto squares = [&](const Vector& w) {
        std::vector<std::string> terms;
        for (const Fraction& x : w) terms.push_back(par(x) + "^2");
        return join(terms, " + ");
    };
    if (op == "sum" || op == "dif") {
        const std::string sign = op == "sum" ? "+" : "-";
        Vector r;
        std::vector<std::string> parts;
        for (std::size_t i = 0; i < u.size(); ++i) {
            r.push_back(op == "sum" ? u[i] + v[i] : u[i] - v[i]);
            parts.push_back(tx(u[i]) + " " + sign + " " + par(v[i]));
        }
        tool.step("$(" + join(parts, ";\\,") + ")$");
        tool.out.answer = "$u " + sign + " v = " + vectorTex(r) + "$";
        auto arrows = base;
        arrows.push_back({r, 1, op == "sum" ? "u+v" : "u−v"});
        draw(arrows);
    } else if (op == "k") {
        const Fraction k = tool.read(kText);
        Vector r;
        for (const Fraction& x : u) r.push_back(k * x);
        tool.step(tool.tr("Cada componente é multiplicada por k."));
        tool.out.answer = "$" + tx(k) + "\\,u = " + vectorTex(r) + "$";
        draw({{r, 1, "k·u"}, {u, 0, "u"}});
    } else if (op == "dot") {
        std::vector<std::string> terms;
        for (std::size_t i = 0; i < u.size(); ++i) terms.push_back(par(u[i]) + "\\cdot" + par(v[i]));
        tool.step("$u \\cdot v = " + join(terms, " + ") + "$");
        const Fraction d = dot(u, v);
        tool.out.answer = "$u \\cdot v = " + tx(d) + "$" + (d.zero() ? " · " + tool.tr("os vetores são perpendiculares") : "");
        draw(base);
    } else if (op == "cross") {
        if (u.size() != 3) tool.fail(tool.tr("O produto vetorial só existe com dimensão 3."));
        Vector c;
        for (std::size_t i = 0; i < 3; ++i) {
            const std::size_t j = (i + 1) % 3, k = (i + 2) % 3;
            c.push_back(u[j] * v[k] - u[k] * v[j]);
            tool.step("$" + std::string(1, "xyz"[i]) + ": \\; " + par(u[j]) + "\\cdot" + par(v[k]) + " - " + par(u[k]) + "\\cdot" + par(v[j]) +
                      " = " + tx(c[i]) + "$");
        }
        tool.out.answer = "$u \\times v = " + vectorTex(c) + "$";
    } else if (op == "norm") {
        const Fraction uu = dot(u, u), vv = dot(v, v);
        tool.step("$\\|u\\|^2 = " + squares(u) + " = " + tx(uu) + "$");
        tool.step("$\\|v\\|^2 = " + squares(v) + " = " + tx(vv) + "$");
        tool.out.answer = "$\\|u\\| = " + engine.nice(std::sqrt(uu.value())) + "$, &nbsp; $\\|v\\| = " + engine.nice(std::sqrt(vv.value())) + "$";
        draw(base);
    } else {
        const Fraction d = dot(u, v), uu = dot(u, u), vv = dot(v, v);
        if (vv.zero() || (op == "ang" && uu.zero())) tool.fail(tool.tr("O vetor nulo não tem direção."));
        if (op == "ang") {
            const double c = d.value() / std::sqrt(uu.value() * vv.value());
            const double angle = std::acos(std::clamp(c, -1.0, 1.0)) * 180 / 3.14159265358979323846;
            tool.step("$u \\cdot v = " + tx(d) + "$");
            tool.step("$\\cos\\theta = \\dfrac{u \\cdot v}{\\|u\\|\\,\\|v\\|} = " + engine.nice(c) + "$");
            tool.out.answer = "$\\theta = " + tool.lang.T(angle, 4) + "^{\\circ}$";
            draw(base);
        } else {
            Vector r;
            for (const Fraction& x : v) r.push_back(d / vv * x);
            tool.step("$\\mathrm{proj}_v u = \\dfrac{u \\cdot v}{v \\cdot v}\\, v = \\dfrac{" + tx(d) + "}{" + tx(vv) + "}\\, " + vectorTex(v) + "$");
            tool.out.answer = "$\\mathrm{proj}_v u = " + vectorTex(r) + "$";
            auto arrows = base;
            arrows.push_back({r, 1, "proj"});
            draw(arrows);
        }
    }
    return tool.done();
}

/// As contas exatas desistem quando os números ficam enormes: diz-se isso em palavras.
template <class Work>
Calculation guarded(const Lang& lang, Work work) {
    Tool tool(lang);
    try {
        return work(tool);
    } catch (const cas::TooBig&) {
        throw std::invalid_argument(lang.tr("Os números ficaram grandes demais para contas exatas."));
    }
}

}  // namespace

Calculation polynomialTool(const std::string& op, const std::string& p, const std::string& q, const std::string& a, const Lang& lang) {
    return guarded(lang, [&](Tool& tool) { return polynomials(tool, op, p, q, a); });
}

Calculation matrixTool(const std::string& op, const Cells& a, const Cells& b, const std::vector<std::string>& column,
                       const std::string& k, const Lang& lang) {
    return guarded(lang, [&](Tool& tool) { return matrices(tool, op, a, b, column, k); });
}

Calculation vectorTool(const std::string& op, const std::vector<std::string>& u, const std::vector<std::string>& v,
                       const std::string& k, const Lang& lang) {
    return guarded(lang, [&](Tool& tool) { return vectors(tool, op, u, v, k); });
}

}  // namespace ml
