// Derivar, registando as regras usadas.
#include <cmath>

#include "engine.h"

namespace ml::cas {

Expr Engine::derive(const Expr& n, std::vector<RuleUse>* log) const {
    const auto note = [&](const std::string& name, const std::string& rule, const Expr& result) {
        if (log) log->push_back({name, rule, tex(n), tex(result)});
        return result;
    };
    if (!hasX(n)) return num(0);
    if (n->kind == Kind::Comb || (n->kind == Kind::Fn && n->name == "fact"))
        fail(tr("Os fatoriais e as combinações só existem em números inteiros: não se derivam."));
    const auto add = [](Expr a, Expr b) { return bin(Kind::Add, a, b); };
    const auto sub = [](Expr a, Expr b) { return bin(Kind::Sub, a, b); };
    const auto mul = [](Expr a, Expr b) { return bin(Kind::Mul, a, b); };
    const auto div = [](Expr a, Expr b) { return bin(Kind::Div, a, b); };
    const auto pow = [](Expr a, Expr b) { return bin(Kind::Pow, a, b); };
    const auto S = [](const Expr& e) { return simplify(e); };
    switch (n->kind) {
        case Kind::X: return num(1);
        case Kind::Neg: return S(neg(derive(n->a, log)));
        case Kind::Add:
        case Kind::Sub: {
            const Expr left = derive(n->a, log);
            const Expr r = S(bin(n->kind, left, derive(n->b, log)));
            return note(tr("Soma"), "(u \\pm v)' = u' \\pm v'", r);
        }
        case Kind::Mul: {
            if (!hasX(n->a)) return note(tr("Constante vezes função"), "(k\\,u)' = k\\,u'", S(mul(n->a, derive(n->b, log))));
            if (!hasX(n->b)) return note(tr("Constante vezes função"), "(k\\,u)' = k\\,u'", S(mul(n->b, derive(n->a, log))));
            const Expr du = derive(n->a, log);
            const Expr dv = derive(n->b, log);
            return note(tr("Produto"), "(uv)' = u'v + uv'", S(add(S(mul(du, n->b)), S(mul(n->a, dv)))));
        }
        case Kind::Div: {
            if (!hasX(n->b)) return note(tr("Dividir por constante"), "\\left(\\tfrac{u}{k}\\right)' = \\tfrac{u'}{k}", S(div(derive(n->a, log), n->b)));
            const Expr du = derive(n->a, log);
            const Expr dv = derive(n->b, log);
            const Expr top = S(sub(S(mul(du, n->b)), S(mul(n->a, dv))));
            return note(tr("Quociente"), "\\left(\\tfrac{u}{v}\\right)' = \\tfrac{u'v - uv'}{v^2}", div(top, pow(n->b, num(2))));
        }
        case Kind::Pow: {
            const Expr u = n->a, v = n->b;
            if (!hasX(v)) {
                const Expr du = derive(u, log), lower = S(sub(v, num(1)));
                return note(u->kind == Kind::X ? tr("Potência") : tr("Potência (regra da cadeia)"), "(u^{k})' = k\\,u^{k-1}u'",
                            S(mul(S(mul(v, S(pow(u, lower)))), du)));
            }
            if (!hasX(u)) {
                const Expr k = u->kind == Kind::Const && u->name == "e" ? num(1) : fn("ln", u);
                return note(tr("Exponencial"), "(a^{u})' = a^{u}\\ln a\\,u'", S(mul(S(mul(n, k)), derive(v, log))));
            }
            const Expr dv = derive(v, log);
            const Expr du = derive(u, log);
            const Expr inner = S(add(mul(dv, fn("ln", u)), div(mul(v, du), u)));
            return note(tr("Potência com x em cima e em baixo"), "(u^v)' = u^v\\left(v'\\ln u + \\tfrac{v u'}{u}\\right)", S(mul(n, inner)));
        }
        case Kind::Fn: break;
        default: return num(0);
    }
    const Expr u = n->a, du = derive(u, log);
    const auto chain = [&](Expr d) { return S(mul(d, du)); };
    const auto over = [&](Expr d) { return du->kind == Kind::Num && du->v == 1 ? div(num(1), d) : div(du, d); };
    const auto one = [&](const Expr& k) { return sub(num(1), pow(k, num(2))); };
    const auto squared = [&](const std::string& f) { return pow(fn(f, u), num(2)); };
    const std::string& f = n->name;
    std::string rule;
    Expr result;
    if (f == "sin") rule = "(\\sin u)' = u'\\cos u", result = chain(fn("cos", u));
    else if (f == "cos") rule = "(\\cos u)' = -u'\\sin u", result = S(neg(chain(fn("sin", u))));
    else if (f == "tan") rule = "(\\tan u)' = \\tfrac{u'}{\\cos^2 u}", result = over(squared("cos"));
    else if (f == "ln") rule = "(\\ln u)' = \\tfrac{u'}{u}", result = over(u);
    else if (f == "log") rule = "(\\log u)' = \\tfrac{u'}{u\\ln 10}", result = over(mul(u, fn("ln", num(10))));
    else if (f == "logb") rule = "(\\log_b u)' = \\tfrac{u'}{u\\ln b}", result = over(mul(u, fn("ln", num(n->v))));
    else if (f == "sqrt") rule = "(\\sqrt{u})' = \\tfrac{u'}{2\\sqrt{u}}", result = over(mul(num(2), n));
    else if (f == "cbrt") rule = "(\\sqrt[3]{u})' = \\tfrac{u'}{3\\sqrt[3]{u^2}}", result = over(mul(num(3), fn("cbrt", pow(u, num(2)))));
    else if (f == "abs") rule = "(|u|)' = \\tfrac{u}{|u|}\\,u'", result = S(mul(div(u, n), du));
    else if (f == "asin") rule = "(\\arcsin u)' = \\tfrac{u'}{\\sqrt{1-u^2}}", result = over(fn("sqrt", one(u)));
    else if (f == "acos") rule = "(\\arccos u)' = -\\tfrac{u'}{\\sqrt{1-u^2}}", result = neg(over(fn("sqrt", one(u))));
    else if (f == "atan") rule = "(\\arctan u)' = \\tfrac{u'}{1+u^2}", result = over(add(num(1), pow(u, num(2))));
    else if (f == "cot") rule = "(\\cot u)' = -\\tfrac{u'}{\\sin^2 u}", result = neg(over(squared("sin")));
    else if (f == "sec") rule = "(\\sec u)' = u'\\sec u\\tan u", result = chain(mul(fn("sec", u), fn("tan", u)));
    else if (f == "csc") rule = "(\\csc u)' = -u'\\csc u\\cot u", result = S(neg(chain(mul(fn("csc", u), fn("cot", u)))));
    else if (f == "sinh") rule = "(\\sinh u)' = u'\\cosh u", result = chain(fn("cosh", u));
    else if (f == "cosh") rule = "(\\cosh u)' = u'\\sinh u", result = chain(fn("sinh", u));
    else if (f == "tanh") rule = "(\\tanh u)' = \\tfrac{u'}{\\cosh^2 u}", result = over(squared("cosh"));
    else return num(0);
    return note(tr("Função composta"), rule, result);
}

}  // namespace ml::cas
