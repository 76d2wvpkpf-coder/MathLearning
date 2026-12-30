// Números complexos: contas e equações até ao 2.º grau com i.
#include <algorithm>
#include <cmath>
#include <limits>

#include "engine.h"

namespace ml::cas {
namespace {

using C = std::complex<double>;
constexpr double pi = 3.14159265358979323846;
constexpr double nan_ = std::numeric_limits<double>::quiet_NaN();

double snap(double v) { return std::fabs(v - std::round(v)) < 1e-9 ? std::round(v) + 0.0 : v; }
C snap(C z) { return {snap(z.real()), snap(z.imag())}; }
bool finite(C z) { return std::isfinite(z.real()) && std::isfinite(z.imag()); }

C divide(C a, C b) { return std::norm(b) < 1e-24 ? C(nan_, nan_) : a / b; }

C root(C a) {
    const double r = std::abs(a);
    return {std::sqrt((r + a.real()) / 2), (a.imag() < 0 ? -1 : 1) * std::sqrt(std::max(0.0, (r - a.real()) / 2))};
}

C power(C a, C b) {
    if (b.imag() == 0 && b.real() == std::floor(b.real()) && std::fabs(b.real()) <= 64) {
        C r = 1;
        for (int k = 0; k < std::fabs(b.real()); ++k) r *= a;
        return b.real() < 0 ? divide(1, r) : r;
    }
    return std::abs(a) < 1e-15 ? C(b.real() > 0 ? 0 : nan_) : std::exp(b * std::log(a));
}

}  // namespace

C Engine::evalComplex(const Expr& n, C x) const {
    switch (n->kind) {
        case Kind::Num: return n->v;
        case Kind::Complex: return n->z;
        case Kind::X: return x;
        case Kind::Const: return n->name == "i" ? C(0, 1) : C(n->name == "e" ? std::exp(1.0) : pi);
        case Kind::Neg: return -evalComplex(n->a, x);
        case Kind::Add: return evalComplex(n->a, x) + evalComplex(n->b, x);
        case Kind::Sub: return evalComplex(n->a, x) - evalComplex(n->b, x);
        case Kind::Mul: return evalComplex(n->a, x) * evalComplex(n->b, x);
        case Kind::Div: return divide(evalComplex(n->a, x), evalComplex(n->b, x));
        case Kind::Pow: return power(evalComplex(n->a, x), evalComplex(n->b, x));
        case Kind::Fn: {
            const C a = evalComplex(n->a, x);
            if (n->name == "sqrt") return root(a);
            if (n->name == "abs") return std::abs(a);
            if (n->name == "ln") return std::log(a);
            if (std::fabs(a.imag()) < 1e-12) return eval(fn(n->name, num(a.real()), n->v), 0);
            fail(tr("Com números complexos só sei calcular somas, produtos, divisões, potências, raízes quadradas, módulos e ln."));
        }
        case Kind::Comb: {
            const C a = evalComplex(n->a, x), b = evalComplex(n->b, x);
            if (a.imag() != 0 || b.imag() != 0) return nan_;
            return eval(bin(Kind::Comb, num(a.real()), num(b.real())), 0);
        }
    }
    return nan_;
}

void Engine::solveComplex(const Input& in, Calculation& out) const {
    using Type = Input::Type;
    const auto show = [&](C z) { return tex(value(snap(z))); };
    // no plano complexo cada número é uma seta a partir da origem
    const auto plane = [&](const std::vector<C>& zs) {
        Sketch s{{}, {}};
        double size = 3;
        for (const C& z : zs) {
            if (!finite(z) || std::abs(z) >= 60) continue;
            s.segments.push_back({0, 0, z.real(), z.imag(), 1, true});
            s.points.push_back({z.real(), z.imag()});
            size = std::max({size, std::fabs(z.real()), std::fabs(z.imag())});
        }
        if (s.points.empty()) return;
        s.span = size * 3;
        out.plane = s;
    };
    if (in.type == Type::Function) fail(tr("Com i não há gráfico de uma função: escreve uma conta ou uma equação."));
    if (in.type == Type::Inequation) fail(tr("Os números complexos não se ordenam, por isso não há inequações com i."));
    if (in.type == Type::Expression) {
        const C z = evalComplex(in.lhs);
        if (!finite(z)) fail(tr("Esta conta não tem resultado (por exemplo, dividir por zero)."));
        // uma operação de cada vez, a começar pelas de dentro
        std::vector<std::string> lines{tex(in.lhs)};
        std::function<Expr(const Expr&)> reduce = [&](const Expr& n) -> Expr {
            if (n->kind == Kind::Num || n->kind == Kind::Complex || n->kind == Kind::Const) return nullptr;
            if (n->a)
                if (Expr r = reduce(n->a)) return std::make_shared<const Node>(Node{n->kind, n->v, n->name, n->z, r, n->b});
            if (n->b)
                if (Expr r = reduce(n->b)) return std::make_shared<const Node>(Node{n->kind, n->v, n->name, n->z, n->a, r});
            const C w = evalComplex(n);
            return finite(w) ? cas::value(snap(w)) : nullptr;
        };
        Expr current = in.lhs;
        for (int k = 0; k < 40; ++k) {
            const Expr r = reduce(current);
            if (!r) break;
            current = r;
            const std::string written = tex(current);
            if (written != lines.back()) lines.push_back(written);
        }
        for (std::size_t i = 0; i < lines.size(); ++i) lines[i] = std::string("$") + (i ? "=" : "") + lines[i] + "$";
        out.sections.push_back({tr("Passo a passo"), lines, true});
        out.answer = "$" + show(z) + "$";
        const double r = std::abs(z);
        if (r > 1e-12)
            out.answer += "<br>" + tr("Módulo") + ": $" + nice(snap(r)) + "$ · " + tr("argumento") + ": $" +
                          T(std::arg(z) * 180 / pi, 4) + "^{\\circ}$ · " + tr("conjugado") + ": $" + show(std::conj(z)) + "$";
        plane({z});
        return;
    }
    // equação até ao 2.º grau com coeficientes complexos: saem de três valores
    const auto f = [&](C x) { return evalComplex(in.lhs, x) - evalComplex(in.rhs, x); };
    const C f0 = f(0), f1 = f(1), fm = f(-1);
    const C qa = (f1 + fm) * C(.5) - f0, qb = (f1 - fm) * C(.5), qc = f0;
    for (const C x : {C(2), C(.5, 1.5), C(-3, -.7)}) {
        const C want = qa * x * x + qb * x + qc, got = f(x);
        if (!(std::abs(want - got) <= 1e-7 * std::max(1.0, std::abs(got)))) fail(tr("Com i só resolvo equações até ao 2.º grau em x."));
    }
    const auto zero = [](C z) { return std::abs(z) < 1e-10; };
    const auto par = [&](C z) { return z.real() != 0 && z.imag() != 0 ? "(" + show(z) + ")" : show(z); };
    std::vector<std::string> steps;
    std::vector<C> sols;
    if (zero(qa) && zero(qb)) steps.push_back(zero(qc) ? tr("É verdade para qualquer $x$.") : tr("Não há soluções."));
    else if (zero(qa)) {
        const C x = divide(-qc, qb);
        steps = {"$" + par(qb) + "\\,x = " + show(-qc) + "$", "$x = " + show(x) + "$"};
        sols = {x};
    } else {
        const C D = qb * qb - C(4) * qa * qc, r = root(D), two = C(2) * qa;
        sols = zero(D) ? std::vector<C>{divide(-qb, two)} : std::vector<C>{divide(-qb + r, two), divide(-qb - r, two)};
        steps = {"$a = " + show(qa) + ", \\quad b = " + show(qb) + ", \\quad c = " + show(qc) + "$",
                 "$\\Delta = b^2 - 4ac = " + show(D) + "$", "$\\sqrt{\\Delta} = " + show(r) + "$",
                 "$x = \\dfrac{-b \\pm \\sqrt{\\Delta}}{2a}$"};
    }
    out.sections.push_back({tr("Passo a passo"), steps, true});
    std::string answer;
    for (std::size_t i = 0; i < sols.size(); ++i)
        answer += (i ? ", &nbsp; " : "") + std::string("$x") + (sols.size() > 1 ? "_" + std::to_string(i + 1) : "") + " = " + show(sols[i]) + "$";
    out.answer = answer;
    plane(sols);
}

}  // namespace ml::cas
