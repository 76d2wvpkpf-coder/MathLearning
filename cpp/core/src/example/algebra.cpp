// Exemplos de álgebra linear e progressões (os de web/algebra.js e web/sucessoes.js).
#include "common.h"

namespace ml::detail {
namespace {

using Matrix = std::vector<std::vector<double>>;

double det3(const Matrix& m) {
    return m[0][0] * m[1][1] * m[2][2] + m[0][1] * m[1][2] * m[2][0] + m[0][2] * m[1][0] * m[2][1] - m[0][2] * m[1][1] * m[2][0] -
           m[0][0] * m[1][2] * m[2][1] - m[0][1] * m[1][0] * m[2][2];
}

Matrix product(const Matrix& a, const Matrix& b) {
    return {{a[0][0] * b[0][0] + a[0][1] * b[1][0], a[0][0] * b[0][1] + a[0][1] * b[1][1]},
            {a[1][0] * b[0][0] + a[1][1] * b[1][0], a[1][0] * b[0][1] + a[1][1] * b[1][1]}};
}

Values randoms(const Ctx& c, const std::vector<const char*>& keys) {
    Values out;
    for (const char* k : keys) out[k] = num(c.rint(-5, 5));
    return out;
}

/// Os primeiros termos, para escrever numa fórmula.
std::string listed(const Ctx& c, const std::vector<double>& terms) {
    std::string out;
    for (std::size_t i = 0; i < terms.size() && i < 6; ++i) out += (i ? ",\\; " : "") + c.T(terms[i]);
    return out + (terms.size() > 6 ? ",\\; \\dots" : "");
}

/// Os termos como pontos (n, uₙ), com os valores encolhidos para caberem.
Sketch sequence(const std::vector<double>& terms) {
    const int n = static_cast<int>(terms.size());
    Sketch s{{}, {}};
    for (int i = 0; i < n; ++i) s.points.push_back({double(i + 1), terms[i]});
    const auto [low, high] = std::minmax_element(terms.begin(), terms.end());
    fitFree(s, 0, n + 1, std::min(0.0, *low), std::max(0.0, *high));
    return s;
}

std::vector<Field> matrixFields(const std::vector<std::pair<const char*, const char*>>& list, const std::vector<const char*>& values) {
    std::vector<Field> out;
    for (std::size_t i = 0; i < list.size(); ++i) out.push_back({list[i].first, list[i].second, values[i]});
    return out;
}

}  // namespace

void addAlgebraExamples(Examples& examples) {
    examples["vetores"] = {
        [](const Ctx&) { return std::vector<Field>{{"a", "u₁", "3"}, {"b", "u₂", "4"}, {"c", "v₁", "-4"}, {"d", "v₂", "3"}}; },
        [](const Ctx& c) { return randoms(c, {"a", "b", "c", "d"}); },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b"), d = in.number("c"), e = in.number("d");
            const double dot = a * d + b * e, nu = std::hypot(a, b), nv = std::hypot(d, e);
            Resolution r{{c.tr("Vetores: $\\vec u=(⟨0⟩;\\,⟨1⟩)$ e $\\vec v=(⟨2⟩;\\,⟨3⟩)$.", {c.T(a), c.T(b), c.T(d), c.T(e)}),
                          c.tr("Soma: $\\vec u+\\vec v=(⟨0⟩;\\,⟨1⟩)$. Diferença: $\\vec u-\\vec v=(⟨2⟩;\\,⟨3⟩)$.", {c.T(a + d), c.T(b + e), c.T(a - d), c.T(b - e)}),
                          c.tr("Normas: $\\|\\vec u\\|=\\sqrt{⟨0⟩}\\approx ⟨1⟩$ e $\\|\\vec v\\|=\\sqrt{⟨2⟩}\\approx ⟨3⟩$.",
                               {c.T(a * a + b * b), c.lang.T(nu, 2), c.T(d * d + e * e), c.lang.T(nv, 2)}),
                          c.tr("Produto escalar: $\\vec u\\cdot\\vec v=⟨0⟩\\cdot⟨1⟩+⟨2⟩\\cdot⟨3⟩=⟨4⟩$.", {c.P(a), c.P(d), c.P(b), c.P(e), c.T(dot)})}};
            if (nu != 0 && nv != 0) {
                const double angle = std::acos(std::clamp(dot / (nu * nv), -1.0, 1.0)) * 180 / pi;
                r.steps.push_back(c.tr("Ângulo: $\\theta=\\arccos\\dfrac{\\vec u\\cdot\\vec v}{\\|\\vec u\\|\\,\\|\\vec v\\|}\\approx ⟨0⟩^\\circ$.", {c.lang.T(angle, 1)}));
                r.steps.push_back(dot == 0 ? c.tr("Como o produto escalar é zero, os vetores são <strong>perpendiculares</strong>.")
                                  : std::fabs(a * e - b * d) < 1e-9 ? c.tr("Um é múltiplo do outro: os vetores são <strong>paralelos</strong>.")
                                                                    : c.tr("Não são perpendiculares nem paralelos."));
            }
            Sketch s{{}, {}};
            s.segments = {{0, 0, a, b, 0, true}, {0, 0, d, e, 2, true}, {0, 0, a + d, b + e, 1, true}};
            fit(s, std::min({0.0, a, d, a + d}), std::max({0.0, a, d, a + d}), std::min({0.0, b, e, b + e}), std::max({0.0, b, e, b + e}));
            r.graph = s;
            return r;
        }};

    examples["matrizes"] = {
        [](const Ctx&) {
            return matrixFields({{"a", "A₁₁"}, {"b", "A₁₂"}, {"c", "A₂₁"}, {"d", "A₂₂"}, {"e", "B₁₁"}, {"f", "B₁₂"}, {"g", "B₂₁"}, {"h", "B₂₂"}},
                                {"2", "1", "1", "3", "0", "1", "1", "0"});
        },
        [](const Ctx& c) { return randoms(c, {"a", "b", "c", "d", "e", "f", "g", "h"}); },
        [](const Ctx& c, const Input& in) {
            const double a = in.number("a"), b = in.number("b"), k = in.number("c"), d = in.number("d");
            const Matrix A{{a, b}, {k, d}}, B{{in.number("e"), in.number("f")}, {in.number("g"), in.number("h")}};
            const double det = a * d - b * k;
            const auto m = [&](const Matrix& x) { return c.lang.matrix(x); };
            return Resolution{{c.tr("Matrizes: $A=⟨0⟩$ e $B=⟨1⟩$.", {m(A), m(B)}),
                               c.tr("Soma: $A+B=⟨0⟩$.", {m({{a + B[0][0], b + B[0][1]}, {k + B[1][0], d + B[1][1]}})}),
                               c.tr("Produto, linha por coluna: $AB=⟨0⟩$.", {m(product(A, B))}), c.tr("Pela outra ordem: $BA=⟨0⟩$.", {m(product(B, A))}),
                               c.tr("Transposta: $A^T=⟨0⟩$.", {m({{a, k}, {b, d}})}),
                               c.tr("Determinante: $\\det A=⟨0⟩\\cdot⟨1⟩-⟨2⟩\\cdot⟨3⟩=⟨4⟩$.", {c.P(a), c.P(d), c.P(b), c.P(k), c.T(det)}),
                               det != 0 ? c.tr("Inversa: $A^{-1}=\\dfrac{1}{⟨0⟩}⟨1⟩$.", {c.T(det), m({{d, -b}, {-k, a}})})
                                        : c.tr("Como $\\det A=0$, a matriz não tem inversa.")}};
        }};

    examples["determinantes"] = {
        [](const Ctx&) {
            return matrixFields({{"a", "a₁₁"}, {"b", "a₁₂"}, {"c", "a₁₃"}, {"p", "b₁"}, {"d", "a₂₁"}, {"e", "a₂₂"}, {"f", "a₂₃"}, {"q", "b₂"},
                                 {"g", "a₃₁"}, {"h", "a₃₂"}, {"i", "a₃₃"}, {"r", "b₃"}},
                                {"2", "1", "-1", "8", "-3", "-1", "2", "-11", "-2", "1", "2", "-3"});
        },
        [](const Ctx& c) { return randoms(c, {"a", "b", "c", "p", "d", "e", "f", "q", "g", "h", "i", "r"}); },
        [](const Ctx& c, const Input& in) {
            const auto v = [&](const char* k) { return in.number(k); };
            const Matrix A{{v("a"), v("b"), v("c")}, {v("d"), v("e"), v("f")}, {v("g"), v("h"), v("i")}};
            const std::vector<double> rhs{v("p"), v("q"), v("r")};
            const double det = det3(A);
            const double plus[] = {A[0][0] * A[1][1] * A[2][2], A[0][1] * A[1][2] * A[2][0], A[0][2] * A[1][0] * A[2][1]};
            const double minus[] = {A[0][2] * A[1][1] * A[2][0], A[0][0] * A[1][2] * A[2][1], A[0][1] * A[1][0] * A[2][2]};
            const auto sum = [&](const double* t) { return c.P(t[0]) + "+" + c.P(t[1]) + "+" + c.P(t[2]); };
            Resolution r{{c.tr("Sistema $AX=B$ com $A=⟨0⟩$ e $B=⟨1⟩$.", {c.lang.matrix(A), c.lang.matrix({{rhs[0]}, {rhs[1]}, {rhs[2]}})}),
                          c.tr("Regra de Sarrus, diagonais principais: $⟨0⟩=⟨1⟩$.", {sum(plus), c.T(plus[0] + plus[1] + plus[2])}),
                          c.tr("Diagonais secundárias: $⟨0⟩=⟨1⟩$.", {sum(minus), c.T(minus[0] + minus[1] + minus[2])}),
                          c.tr("Determinante: $\\det A=⟨0⟩$.", {c.T(det)})}};
            if (det == 0) {
                r.steps.push_back(c.tr("Como $\\det A=0$, a regra de Cramer não se aplica: o sistema não tem solução única."));
                return r;
            }
            const char* names[] = {"x", "y", "z"};
            for (int k = 0; k < 3; ++k) {
                Matrix m = A;
                for (int i = 0; i < 3; ++i) m[i][k] = rhs[i];
                const double d = det3(m);
                const std::string exact = d == std::floor(d) && det == std::floor(det) ? c.lang.frac(int(d), int(det)) : c.T(d / det);
                r.steps.push_back(c.tr("Cramer: $⟨0⟩=\\dfrac{\\det A_⟨1⟩}{\\det A}=\\dfrac{⟨2⟩}{⟨3⟩}=⟨4⟩$.", {names[k], num(k + 1), c.T(d), c.T(det), exact}));
            }
            return r;
        }};

    examples["pa"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"u", c.tr("Primeiro termo u₁"), "3"}, {"r", c.tr("Razão r"), "4"}, {"n", c.tr("Número de termos n"), "10"}};
        },
        [](const Ctx& c) { return Values{{"u", num(c.rint(-9, 9))}, {"r", num(c.rnz(-6, 6))}, {"n", num(c.rint(5, 15))}}; },
        [](const Ctx& c, const Input& in) {
            const double u = in.number("u"), r = in.number("r"), raw = in.number("n");
            if (raw != std::floor(raw) || raw < 2 || raw > 30) complain(c.tr("n tem de ser um número inteiro entre 2 e 30."));
            const int n = static_cast<int>(raw);
            std::vector<double> terms;
            for (int i = 0; i < n; ++i) terms.push_back(u + i * r);
            const double last = terms.back();
            return Resolution{{c.tr("Primeiros termos: $⟨0⟩$.", {listed(c, terms)}),
                               c.tr("Termo geral: $u_n=u_1+(n-1)\\,r=⟨0⟩+(n-1)\\cdot ⟨1⟩$.", {c.T(u), c.P(r)}),
                               c.tr("Termo de ordem ⟨0⟩: $u_{⟨1⟩}=⟨2⟩+⟨3⟩\\cdot ⟨4⟩=⟨5⟩$.", {num(n), num(n), c.T(u), num(n - 1), c.P(r), c.T(last)}),
                               c.tr("Soma dos ⟨0⟩ primeiros termos: $S_{⟨1⟩}=\\dfrac{(u_1+u_{⟨2⟩})\\cdot ⟨3⟩}{2}=\\dfrac{(⟨4⟩+⟨5⟩)\\cdot ⟨6⟩}{2}=⟨7⟩$.",
                                    {num(n), num(n), num(n), num(n), c.T(u), c.P(last), num(n), c.T((u + last) * n / 2)})},
                              sequence(terms)};
        }};

    examples["pg"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"u", c.tr("Primeiro termo u₁"), "3"}, {"r", c.tr("Razão r"), "2"}, {"n", c.tr("Número de termos n"), "8"}};
        },
        [](const Ctx& c) {
            return Values{{"u", num(c.rnz(-5, 6))}, {"r", box(c, c.pick({2.0, 3.0, -2.0, 0.5}))}, {"n", num(c.rint(4, 9))}};
        },
        [](const Ctx& c, const Input& in) {
            const double u = in.number("u"), r = in.number("r"), raw = in.number("n");
            if (raw != std::floor(raw) || raw < 2 || raw > 30) complain(c.tr("n tem de ser um número inteiro entre 2 e 30."));
            if (std::fabs(r) > 10) complain(c.tr("A razão tem de estar entre −10 e 10."));
            const int n = static_cast<int>(raw);
            std::vector<double> terms;
            for (int i = 0; i < n; ++i) terms.push_back(u * std::pow(r, i));
            const double sum = r == 1 ? n * u : u * (1 - std::pow(r, n)) / (1 - r);
            const std::string R = r < 0 ? "(" + c.T(r) + ")" : c.T(r);
            Resolution out{{c.tr("Primeiros termos: $⟨0⟩$.", {listed(c, terms)}),
                            c.tr("Termo geral: $u_n=u_1\\,r^{\\,n-1}=⟨0⟩\\cdot ⟨1⟩^{\\,n-1}$.", {c.T(u), R}),
                            c.tr("Termo de ordem ⟨0⟩: $u_{⟨1⟩}=⟨2⟩\\cdot ⟨3⟩^{⟨4⟩}=⟨5⟩$.", {num(n), num(n), c.T(u), R, num(n - 1), c.T(terms.back())}),
                            r == 1 ? c.tr("Como $r=1$, a soma é $S_{⟨0⟩}=⟨1⟩\\cdot ⟨2⟩=⟨3⟩$.", {num(n), num(n), c.P(u), c.T(sum)})
                                   : c.tr("Soma dos ⟨0⟩ primeiros termos: $S_{⟨1⟩}=u_1\\,\\dfrac{1-r^{⟨2⟩}}{1-r}=⟨3⟩\\cdot\\dfrac{1-⟨4⟩^{⟨5⟩}}{1-⟨6⟩}=⟨7⟩$.",
                                          {num(n), num(n), num(n), c.T(u), R, num(n), c.P(r), c.T(sum)})}};
            if (std::fabs(r) < 1) out.steps.push_back(c.tr("Como $|r|\\lt1$, a soma de todos os termos existe: $\\dfrac{u_1}{1-r}=⟨0⟩$.", {c.T(u / (1 - r))}));
            out.graph = sequence(terms);
            return out;
        }};
}

}  // namespace ml::detail
