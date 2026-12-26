"use strict";
/* ===== Números complexos em «Calcular expressão»: contas e equações com i ===== */
const Cx = (() => {
  const c = (re, im = 0) => ({ re, im });
  const clean = v => Math.abs(v - Math.round(v)) < 1e-9 ? Math.round(v) + 0 : v;
  const add = (a, b) => c(a.re + b.re, a.im + b.im), sub = (a, b) => c(a.re - b.re, a.im - b.im);
  const mul = (a, b) => c(a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re);
  const div = (a, b) => { const d = b.re * b.re + b.im * b.im; return d < 1e-24 ? c(NaN, NaN) : c((a.re * b.re + a.im * b.im) / d, (a.im * b.re - a.re * b.im) / d); };
  const abs = a => Math.hypot(a.re, a.im), arg = a => Math.atan2(a.im, a.re);
  const exp = a => c(Math.exp(a.re) * Math.cos(a.im), Math.exp(a.re) * Math.sin(a.im));
  const ln = a => c(Math.log(abs(a)), arg(a));
  const sqrt = a => { const r = abs(a); return c(Math.sqrt((r + a.re) / 2), (a.im < 0 ? -1 : 1) * Math.sqrt(Math.max(0, (r - a.re) / 2))); };
  const pow = (a, b) => {
    if (!b.im && Number.isInteger(b.re) && Math.abs(b.re) <= 64) { let r = c(1); for (let k = 0; k < Math.abs(b.re); k++) r = mul(r, a); return b.re < 0 ? div(c(1), r) : r; }
    return abs(a) < 1e-15 ? c(b.re > 0 ? 0 : NaN) : exp(mul(b, ln(a)));
  };
  /* parte real e imaginária escritas como no caderno */
  function tex(z) {
    const re = clean(z.re), im = clean(z.im), one = Math.abs(Math.abs(im) - 1) < 1e-9;
    if (!im) return CAS.nice(re);
    const i = `${one ? "" : CAS.nice(Math.abs(im))}${one ? "" : "\\,"}i`;
    return !re ? (im < 0 ? "-" : "") + i : `${CAS.nice(re)} ${im < 0 ? "-" : "+"} ${i}`;
  }
  const uses = n => !!n && ((n.t === "const" && n.n === "i") || uses(n.a) || uses(n.b));
  function ev(n, x) {
    switch (n.t) {
      case "num": return c(n.v);
      case "z": return n.z;
      case "x": return x;
      case "const": return n.n === "i" ? c(0, 1) : c(n.n === "e" ? Math.E : Math.PI);
      case "neg": { const a = ev(n.a, x); return c(-a.re, -a.im); }
      case "add": return add(ev(n.a, x), ev(n.b, x));
      case "sub": return sub(ev(n.a, x), ev(n.b, x));
      case "mul": return mul(ev(n.a, x), ev(n.b, x));
      case "div": return div(ev(n.a, x), ev(n.b, x));
      case "pow": return pow(ev(n.a, x), ev(n.b, x));
      case "fn": {
        const a = ev(n.a, x);
        if (n.n === "sqrt") return sqrt(a);
        if (n.n === "abs") return c(abs(a));
        if (n.n === "ln") return ln(a);
        if (Math.abs(a.im) < 1e-12) return c(CAS.ev({ ...n, a: { t: "num", v: a.re } }, 0));
        throw new Error(tr("Com números complexos só sei calcular somas, produtos, divisões, potências, raízes quadradas, módulos e ln."));
      }
      default: { const a = ev(n.a, x), b = ev(n.b, x); return c(a.im || b.im ? NaN : CAS.ev({ ...n, a: { t: "num", v: a.re }, b: { t: "num", v: b.re } }, 0)); }
    }
  }
  const finite = z => isFinite(z.re) && isFinite(z.im);
  /* uma operação de cada vez, a começar pelas de dentro */
  function steps(node) {
    const lines = [CAS.tex(node)];
    let cur = node;
    const value = n => n.t === "num" || n.t === "z" || n.t === "const";
    const reduce = n => {
      if (value(n)) return null;
      for (const k of ["a", "b"]) if (n[k]) { const r = reduce(n[k]); if (r) return { ...n, [k]: r }; }
      const z = ev(n);
      return finite(z) ? { t: "z", z: c(clean(z.re), clean(z.im)) } : null;
    };
    for (let k = 0; k < 40; k++) { const r = reduce(cur); if (!r) break; cur = r; const t = CAS.tex(cur); if (t !== lines[lines.length - 1]) lines.push(t); }
    return lines;
  }
  /* equação até ao 2.º grau com coeficientes complexos: os coeficientes saem de três valores */
  function solve(lhs, rhs) {
    const f = x => sub(ev(lhs, x), ev(rhs, x));
    const f0 = f(c(0)), f1 = f(c(1)), fm = f(c(-1)), half = c(.5);
    const qa = sub(mul(add(f1, fm), half), f0), qb = mul(sub(f1, fm), half), qc = f0;
    for (const x of [c(2), c(.5, 1.5), c(-3, -.7)]) {
      const want = add(add(mul(qa, mul(x, x)), mul(qb, x)), qc), got = f(x);
      if (!(abs(sub(want, got)) <= 1e-7 * Math.max(1, abs(got)))) return null;
    }
    const zero = z => abs(z) < 1e-10, par = z => z.re && z.im ? `(${tex(z)})` : tex(z);
    const steps = [];
    if (zero(qa) && zero(qb)) return { sols: [], steps: [zero(qc) ? tr("É verdade para qualquer $x$.") : tr("Não há soluções.")] };
    if (zero(qa)) {
      const x = div(c(-qc.re, -qc.im), qb);
      steps.push(`$${par(qb)}\\,x = ${tex(c(-qc.re, -qc.im))}$`, `$x = ${tex(x)}$`);
      return { sols: [x], steps };
    }
    const D = sub(mul(qb, qb), mul(c(4), mul(qa, qc))), r = sqrt(D), two = mul(c(2), qa), mb = c(-qb.re, -qb.im);
    const sols = zero(D) ? [div(mb, two)] : [div(add(mb, r), two), div(sub(mb, r), two)];
    steps.push(`$a = ${tex(qa)}, \\quad b = ${tex(qb)}, \\quad c = ${tex(qc)}$`, `$\\Delta = b^2 - 4ac = ${tex(D)}$`, `$\\sqrt{\\Delta} = ${tex(r)}$`, `$x = \\dfrac{-b \\pm \\sqrt{\\Delta}}{2a}$`);
    return { sols, steps };
  }
  return { c, ev, tex, uses, steps, solve, abs, arg, finite, clean };
})();
