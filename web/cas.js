"use strict";
/* Motor simbólico: lê expressões, escreve-as em LaTeX, simplifica, deriva e resolve passo a passo. */
const CAS = (() => {
  const num = v => ({ t: "num", v });
  const X = { t: "x" };
  const bin = (t, a, b) => ({ t, a, b });
  const add = (a, b) => bin("add", a, b), sub = (a, b) => bin("sub", a, b), mul = (a, b) => bin("mul", a, b), div = (a, b) => bin("div", a, b), pow = (a, b) => bin("pow", a, b);
  const neg = a => ({ t: "neg", a });
  const fn = (n, a, base) => ({ t: "fn", n, a, base });
  const E = { t: "const", n: "e" }, PI = { t: "const", n: "pi" }, I = { t: "const", n: "i" };

  /* ---------- leitura ---------- */
  const SUP = "⁰¹²³⁴⁵⁶⁷⁸⁹", SUB = "₀₁₂₃₄₅₆₇₈₉";
  const NAMES = ["comb", "sinh", "senh", "cosh", "tanh", "tgh", "cosec", "cotg", "cot", "sec", "csc", "arcsin", "arccos", "arctan", "arcsen", "arctg", "asin", "acos", "atan", "sqrt", "cbrt", "raiz", "sin", "sen", "cos", "tan", "tg", "log", "ln", "abs", "exp", "pi"];
  const ALIAS = { arcsin: "asin", arcsen: "asin", arccos: "acos", arctan: "atan", arctg: "atan", raiz: "sqrt", sen: "sin", tg: "tan", senh: "sinh", tgh: "tanh", cosec: "csc", cotg: "cot" };
  function normalize(src) {
    return String(src).trim().toLowerCase()
      .replace(/sin⁻¹|sen⁻¹/g, "asin").replace(/cos⁻¹/g, "acos").replace(/tan⁻¹|tg⁻¹/g, "atan")
      .replace(/[−–]/g, "-").replace(/π/g, "pi").replace(/[·×∙]/g, "*").replace(/[÷:]/g, "/").replace(/√/g, "sqrt").replace(/∛/g, "cbrt")
      .replace(/<=/g, "≤").replace(/>=/g, "≥")
      .replace(/(\d),(\d)/g, "$1.$2")
      .replace(/[₀-₉]+/g, m => "_" + [...m].map(c => SUB.indexOf(c)).join(""))
      .replace(/⁻?[⁰¹²³⁴⁵⁶⁷⁸⁹ⁿˣ]+/g, m => "^(" + [...m].map(c => c === "⁻" ? "-" : c === "ˣ" ? "x" : c === "ⁿ" ? "n" : SUP.indexOf(c)).join("") + ")");
  }
  function tokenize(s) {
    const out = []; let i = 0;
    while (i < s.length) {
      const c = s[i];
      if (/\s/.test(c)) { i++; continue; }
      const n = /^(\d+\.?\d*|\.\d+)/.exec(s.slice(i));
      if (n) { out.push({ k: "num", v: Number(n[1]) }); i += n[1].length; continue; }
      const name = NAMES.find(w => s.startsWith(w, i));
      if (name) { out.push({ k: name === "pi" ? "const" : "fn", v: ALIAS[name] || name }); i += name.length; continue; }
      if (c === "x") { out.push({ k: "x" }); i++; continue; }
      if (c === "e" || c === "i") { out.push({ k: "const", v: c }); i++; continue; }
      if ("+-*/^()|_°!".includes(c)) { out.push({ k: c }); i++; continue; }
      if (c === "y" || c === "t") throw new Error( tr("Usa x como variável."));
      throw new Error( tr`Não reconheço «${s.slice(i, i + 6)}».`);
    }
    return out;
  }
  function parseExpr(src) {
    const tk = tokenize(normalize(src));
    if (!tk.length) throw new Error( tr("Escreve uma expressão, por exemplo x² − 4."));
    let i = 0, bars = 0, depth = 0;
    const peek = () => tk[i] && tk[i].k;
    const close = k => { if (peek() === k) i++; else if (i < tk.length || k === "|") throw new Error( tr`Falta «${k}».`); };
    const starts = () => ["num", "x", "const", "fn", "("].includes(peek()) || (peek() === "|" && !bars);
    const expr = () => { let a = term(); while (peek() === "+" || peek() === "-") { const op = tk[i++].k; a = op === "+" ? add(a, term()) : sub(a, term()); } return a; };
    const term = () => {
      let a = unary();
      for (;;) {
        if (peek() === "*") { i++; a = mul(a, unary()); }
        else if (peek() === "/") { i++; a = div(a, unary()); }
        else if (starts()) a = mul(a, power());
        else return a;
      }
    };
    const unary = () => { if (peek() === "-") { i++; return neg(unary()); } if (peek() === "+") { i++; return unary(); } return power(); };
    const power = () => {
      let b = primary();
      while (peek() === "°" || peek() === "!") b = tk[i++].k === "!" ? fn("fact", b) : div(mul(b, PI), num(180));
      if (peek() === "^") { i++; return pow(b, unary()); }
      return b;
    };
    const primary = () => {
      const t = tk[i++];
      if (!t) throw new Error( tr("A expressão está incompleta."));
      if (++depth > 200) throw new Error( tr("A expressão é demasiado complicada."));
      let r;
      if (t.k === "num") r = num(t.v);
      else if (t.k === "x") r = X;
      else if (t.k === "const") r = t.v === "e" ? E : t.v === "i" ? I : PI;
      else if (t.k === "(") { r = expr(); close(")"); }
      else if (t.k === "|") { bars++; r = fn("abs", expr()); close("|"); bars--; }
      else if (t.k === "fn" && t.v === "comb") {
        const arg = () => { if (peek() !== "(") throw new Error( tr("Falta um dos números da combinação.")); i++; const r = expr(); close(")"); return r; };
        const a = arg(); r = bin("comb", a, arg());
      } else if (t.k === "fn") {
        let name = t.v, base, exp;
        if (name === "log" && peek() === "_") { i++; const b = tk[i++]; if (!b || b.k !== "num" || b.v <= 0 || b.v === 1) throw new Error( tr("A base do logaritmo tem de ser um número positivo diferente de 1.")); name = "logb"; base = b.v; }
        if (peek() === "^") { i++; exp = primary(); }
        let arg;
        if (peek() === "(") { i++; arg = expr(); close(")"); }
        else if (starts()) arg = power();
        else throw new Error( tr("Falta o que vai dentro da função."));
        r = name === "exp" ? pow(E, arg) : fn(name, arg, base);
        if (exp) r = pow(r, exp);
      } else throw new Error( tr`«${t.k}» está num sítio inesperado.`);
      depth--;
      return r;
    };
    const f = expr();
    if (i < tk.length) throw new Error( tr`Sobra «${tk[i].v ?? tk[i].k}» no fim.`);
    return f;
  }
  /* devolve {kind: "expr"|"fun"|"eq"|"ineq", lhs, rhs, op} */
  function parse(src) {
    let s = normalize(src).replace(/^\s*(f\s*\(\s*x\s*\)|g\s*\(\s*x\s*\)|h\s*\(\s*x\s*\)|y)\s*=/, "");
    const parts = s.split(/(=|<|>|≤|≥)/);
    if (parts.length > 3) throw new Error( tr("Usa apenas um sinal =, <, >, ≤ ou ≥."));
    if (parts.length === 3) {
      if (!parts[0].trim() || !parts[2].trim()) throw new Error( tr("Falta um dos lados."));
      const lhs = parseExpr(parts[0]), rhs = parseExpr(parts[2]);
      return { kind: parts[1] === "=" ? "eq" : "ineq", op: parts[1], lhs, rhs };
    }
    const lhs = parseExpr(s);
    return { kind: hasX(lhs) ? "fun" : "expr", lhs };
  }

  /* ---------- fatorial e combinações (só inteiros não negativos) ---------- */
  const fact = n => { if (!Number.isInteger(n) || n < 0 || n > 170) return NaN; let r = 1; for (let k = 2; k <= n; k++) r *= k; return r; };
  const comb = (n, k) => { if (!Number.isInteger(n) || !Number.isInteger(k) || k < 0 || n < 0 || k > n || n > 1000) return NaN; let r = 1; for (let i = 1; i <= Math.min(k, n - k); i++) r = r * (n - i + 1) / i; return Math.round(r); };

  /* ---------- avaliar ---------- */
  function ev(n, x) {
    switch (n.t) {
      case "num": return n.v;
      case "x": return x;
      case "const": return n.n === "e" ? Math.E : n.n === "i" ? NaN : Math.PI;
      case "neg": return -ev(n.a, x);
      case "add": return ev(n.a, x) + ev(n.b, x);
      case "sub": return ev(n.a, x) - ev(n.b, x);
      case "mul": return ev(n.a, x) * ev(n.b, x);
      case "div": { const b = ev(n.b, x); return Math.abs(b) < 1e-13 ? NaN : ev(n.a, x) / b; }
      case "comb": return comb(ev(n.a, x), ev(n.b, x));
      case "pow": {
        const a = ev(n.a, x), b = ev(n.b, x);
        if (a < 0 && !Number.isInteger(b)) { const q = ratio(b, 99); return q && q[1] % 2 ? (q[0] % 2 ? -1 : 1) * Math.pow(-a, b) : NaN; }
        if (a === 0 && b <= 0) return NaN;
        return Math.pow(a, b);
      }
      case "fn": {
        const a = ev(n.a, x);
        switch (n.n) {
          case "sqrt": return Math.sqrt(a);
          case "cbrt": return Math.cbrt(a);
          case "abs": return Math.abs(a);
          case "ln": return a > 0 ? Math.log(a) : NaN;
          case "log": return a > 0 ? Math.log10(a) : NaN;
          case "logb": return a > 0 ? Math.log(a) / Math.log(n.base) : NaN;
          case "sin": return Math.sin(a);
          case "cos": return Math.cos(a);
          case "tan": return Math.abs(Math.cos(a)) < 1e-12 ? NaN : Math.tan(a);
          case "asin": return Math.asin(a);
          case "acos": return Math.acos(a);
          case "atan": return Math.atan(a);
          case "cot": return Math.abs(Math.sin(a)) < 1e-12 ? NaN : Math.cos(a) / Math.sin(a);
          case "sec": return Math.abs(Math.cos(a)) < 1e-12 ? NaN : 1 / Math.cos(a);
          case "csc": return Math.abs(Math.sin(a)) < 1e-12 ? NaN : 1 / Math.sin(a);
          case "sinh": return Math.sinh(a);
          case "cosh": return Math.cosh(a);
          case "tanh": return Math.tanh(a);
          case "fact": return fact(a);
        }
      }
    }
    return NaN;
  }
  const kids = n => n.a === undefined ? [] : n.b === undefined ? [n.a] : [n.a, n.b];
  const hasX = n => n.t === "x" || kids(n).some(hasX);
  const countX = n => n.t === "x" ? 1 : kids(n).reduce((s, k) => s + countX(k), 0);
  const some = (n, p) => p(n) || kids(n).some(k => some(k, p));

  /* ---------- números bonitos ---------- */
  function ratio(v, maxQ = 1000) {
    if (!isFinite(v) || Math.abs(v) > 1e9) return null;
    for (let q = 1; q <= maxQ; q++) { const p = Math.round(v * q); if (Math.abs(v - p / q) < 1e-11 * Math.max(1, Math.abs(v))) return [p, q]; }
    return null;
  }
  /* valor exato quando é fração, múltiplo de π ou raiz; senão decimal */
  function nice(v) {
    if (Math.abs(v) < 1e-10) return "0";
    const r = ratio(v, 200);
    if (r) return r[1] === 1 ? T(r[0]) : frac(r[0], r[1]);
    const p = ratio(v / Math.PI, 24);
    if (p && Math.abs(p[0]) <= 400) { const [a, q] = p, top = `${Math.abs(a) === 1 ? "" : Math.abs(a)}\\pi`; return `${a < 0 ? "-" : ""}${q === 1 ? top : `\\frac{${top}}{${q}}`}`; }
    const s = ratio(v * v, 50);
    if (s && s[0] <= 10000) {
      const [c, m] = surd(s[0] * s[1]), g = gcd(c, s[1]);
      const top = `${c / g === 1 ? "" : c / g}\\sqrt{${m}}`, q = s[1] / g;
      return `${v < 0 ? "-" : ""}${q === 1 ? top : `\\frac{${top}}{${q}}`}`;
    }
    return T(v, 4);
  }
  const isExact = v => Math.abs(v) < 1e-10 || !!ratio(v, 200) || !!ratio(v / Math.PI, 24) || !!(ratio(v * v, 50) && ratio(v * v, 50)[0] <= 10000);
  /* √n = c√m */
  function surd(n) { let c = 1; for (let d = 2; d * d <= n; d++) while (n % (d * d) === 0) { n /= d * d; c *= d; } return [c, n]; }
  const eqs = (v, name = "x") => `${name}${isExact(v) ? "=" : "\\approx "}${nice(v)}`;

  /* ---------- escrita em LaTeX ---------- */
  const PREC = { add: 1, sub: 1, neg: 2, mul: 2, div: 4, pow: 3 };
  const prec = n => n.t === "z" ? (n.z.re && n.z.im ? 1 : n.z.im ? (n.z.im === 1 ? 9 : 2) : n.z.re < 0 ? 2 : 9) : n.t === "num" ? (n.v < 0 ? 2 : 9) : PREC[n.t] ?? 9;
  const wrap = s => `\\left(${s}\\right)`;
  function tex(n) {
    const par = (k, min) => prec(k) < min ? wrap(tex(k)) : tex(k);
    switch (n.t) {
      case "num": { const r = Number.isInteger(n.v) ? null : ratio(n.v, 100); if (r && String(n.v).length > 6) return frac(r[0], r[1]); const p = Number.isInteger(n.v) ? null : ratio(n.v / Math.PI, 12); return p ? nice(n.v) : T(n.v, 6); }
      case "x": return "x";
      case "const": return n.n === "pi" ? "\\pi" : n.n;
      case "z": return Cx.tex(n.z);
      case "neg": return "-" + par(n.a, 2);
      case "add": return n.b.t === "neg" || (n.b.t === "num" && n.b.v < 0) ? `${tex(n.a)} - ${par(n.b.t === "neg" ? n.b.a : num(-n.b.v), 2)}` : `${tex(n.a)} + ${tex(n.b)}`;
      case "sub": return `${tex(n.a)} - ${n.b.t === "neg" ? wrap(tex(n.b)) : par(n.b, 2)}`;
      case "mul": {
        const a = par(n.a, 2), b = par(n.b, n.b.t === "neg" ? 3 : 2);
        const dot = /^[\d-]/.test(b) || (n.b.t === "div" && n.a.t === "num");
        return dot ? `${a}\\cdot ${b}` : `${a}${n.a.t === "num" || b.startsWith("\\left") ? "" : "\\,"}${b}`;
      }
      case "div": return `\\dfrac{${tex(n.a)}}{${tex(n.b)}}`;
      case "comb": return `\\dbinom{${tex(n.a)}}{${tex(n.b)}}`;
      case "pow": {
        const b = n.a.t === "fn" && n.a.n !== "abs" && n.a.n !== "sqrt" || prec(n.a) < 9 ? wrap(tex(n.a)) : tex(n.a);
        return `${b}^{${tex(n.b)}}`;
      }
      case "fn": {
        const a = tex(n.a);
        if (n.n === "sqrt") return `\\sqrt{${a}}`;
        if (n.n === "cbrt") return `\\sqrt[3]{${a}}`;
        if (n.n === "abs") return `\\left|${a}\\right|`;
        if (n.n === "fact") return `${prec(n.a) < 9 ? wrap(a) : a}!`;
        const name = { sin: "\\sin", cos: "\\cos", tan: "\\tan", ln: "\\ln", log: "\\log", asin: "\\arcsin", acos: "\\arccos", atan: "\\arctan", cot: "\\cot", sec: "\\sec", csc: "\\csc", sinh: "\\sinh", cosh: "\\cosh", tanh: "\\tanh" }[n.n] || `\\log_{${T(n.base)}}`;
        return `${name}${wrap(a)}`;
      }
    }
    return "";
  }

  /* ---------- simplificar ---------- */
  const isN = (n, v) => n.t === "num" && (v === undefined || Math.abs(n.v - v) < 1e-12);
  const clean = v => { const r = Math.round(v * 1e12) / 1e12; return Object.is(r, -0) ? 0 : r; };
  function coefTerm(n) {
    if (n.t === "num") return [n.v, null];
    if (n.t === "neg") { const [c, u] = coefTerm(n.a); return [-c, u]; }
    if (n.t === "mul" && n.a.t === "num") { const [c, u] = coefTerm(n.b); return [n.a.v * c, u]; }
    if (n.t === "mul" && n.b.t === "num") { const [c, u] = coefTerm(n.a); return [n.b.v * c, u]; }
    return [1, n];
  }
  const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
  const times = (c, u) => u === null ? num(c) : c === 0 ? num(0) : c === 1 ? u : c === -1 ? neg(u) : mul(num(c), u);
  function simp(n) {
    if (!n.a) return n;
    const a = simp(n.a), b = n.b ? simp(n.b) : undefined;
    const r = n.t === "fn" ? fn(n.n, a, n.base) : n.t === "neg" ? neg(a) : bin(n.t, a, b);
    if (!hasX(r) && !some(r, k => k.t === "const")) {
      const v = ev(r, 0);
      if (isFinite(v) && Math.abs(v) < 1e12 && Math.abs(v * 1000 - Math.round(v * 1000)) < 1e-8) return num(clean(v));
    }
    switch (r.t) {
      case "neg": return a.t === "neg" ? a.a : a.t === "num" ? num(-a.v) : a.t === "mul" && a.a.t === "num" ? times(-a.a.v, a.b) : r;
      case "add": case "sub": {
        const s = r.t === "add" ? 1 : -1;
        if (isN(b, 0)) return a;
        if (isN(a, 0)) return s === 1 ? b : simp(neg(b));
        const [c1, u1] = coefTerm(a), [c2, u2] = coefTerm(b);
        if (same(u1, u2)) return times(clean(c1 + s * c2), u1);
        if (c2 < 0) return bin(s === 1 ? "sub" : "add", a, times(-c2, u2));
        return r;
      }
      case "mul": {
        if (isN(a, 0) || isN(b, 0)) return num(0);
        const [c1, u1] = coefTerm(a), [c2, u2] = coefTerm(b), c = clean(c1 * c2);
        if (u1 === null) return times(c, u2);
        if (u2 === null) return times(c, u1);
        let u;
        const base = w => w.t === "pow" && isN(w.b) ? [w.a, w.b.v] : [w, 1];
        const [p, m] = base(u1), [q, k] = base(u2);
        u = same(p, q) ? (m + k === 0 ? num(1) : m + k === 1 ? p : pow(p, num(m + k))) : mul(u1, u2);
        return u.t === "num" ? num(clean(c * u.v)) : times(c, u);
      }
      case "div": {
        if (isN(a, 0) && !isN(b, 0)) return num(0);
        if (isN(b, 1)) return a;
        if (isN(b, -1)) return simp(neg(a));
        const [c1, u1] = coefTerm(a);
        if (b.t === "num" && b.v !== 0 && u1 !== null && Number.isInteger(clean(c1 / b.v))) return times(clean(c1 / b.v), u1);
        return r;
      }
      case "pow": return isN(b, 1) ? a : isN(b, 0) ? num(1) : isN(a, 1) ? num(1) : r;
      default: return r;
    }
  }

  /* arruma o resultado de uma derivada: u·(1/v) = u/v e u/u = 1 */
  function tidy(n) {
    if (!n.a) return n;
    const r = { ...n, a: tidy(n.a) }; if (n.b) r.b = tidy(n.b);
    if (r.t === "mul" && r.b.t === "div" && isN(r.b.a, 1)) return same(r.a, r.b.b) ? num(1) : div(r.a, r.b.b);
    return r;
  }

  /* ---------- derivar (regista as regras usadas) ---------- */
  function derive(n, log) {
    const note = (name, rule, result) => { if (log) log.push({ name, rule, from: tex(n), to: tex(result) }); return result; };
    if (!hasX(n)) return num(0);
    if (n.t === "comb" || (n.t === "fn" && n.n === "fact")) throw new Error( tr("Os fatoriais e as combinações só existem em números inteiros: não se derivam."));
    switch (n.t) {
      case "x": return num(1);
      case "neg": return simp(neg(derive(n.a, log)));
      case "add": case "sub": {
        const r = simp(bin(n.t, derive(n.a, log), derive(n.b, log)));
        return note( tr("Soma"), "(u \\pm v)' = u' \\pm v'", r);
      }
      case "mul": {
        if (!hasX(n.a)) return note( tr("Constante vezes função"), "(k\\,u)' = k\\,u'", simp(mul(n.a, derive(n.b, log))));
        if (!hasX(n.b)) return note( tr("Constante vezes função"), "(k\\,u)' = k\\,u'", simp(mul(n.b, derive(n.a, log))));
        return note( tr("Produto"), "(uv)' = u'v + uv'", simp(add(simp(mul(derive(n.a, log), n.b)), simp(mul(n.a, derive(n.b, log))))));
      }
      case "div": {
        if (!hasX(n.b)) return note( tr("Dividir por constante"), "\\left(\\tfrac{u}{k}\\right)' = \\tfrac{u'}{k}", simp(div(derive(n.a, log), n.b)));
        const top = simp(sub(simp(mul(derive(n.a, log), n.b)), simp(mul(n.a, derive(n.b, log)))));
        return note( tr("Quociente"), "\\left(\\tfrac{u}{v}\\right)' = \\tfrac{u'v - uv'}{v^2}", div(top, pow(n.b, num(2))));
      }
      case "pow": {
        const u = n.a, v = n.b;
        if (!hasX(v)) {
          const du = derive(u, log), e1 = simp(sub(v, num(1)));
          return note(u.t === "x" ?  tr("Potência") :  tr("Potência (regra da cadeia)"), "(u^{k})' = k\\,u^{k-1}u'", simp(mul(simp(mul(v, simp(pow(u, e1)))), du)));
        }
        if (!hasX(u)) {
          const k = u.t === "const" && u.n === "e" ? num(1) : fn("ln", u);
          return note( tr("Exponencial"), "(a^{u})' = a^{u}\\ln a\\,u'", simp(mul(simp(mul(n, k)), derive(v, log))));
        }
        const inner = simp(add(mul(derive(v, log), fn("ln", u)), div(mul(v, derive(u, log)), u)));
        return note( tr("Potência com x em cima e em baixo"), "(u^v)' = u^v\\left(v'\\ln u + \\tfrac{v u'}{u}\\right)", simp(mul(n, inner)));
      }
      case "fn": {
        const u = n.a, du = derive(u, log);
        const chain = d => simp(mul(d, du));
        const over = d => isN(du, 1) ? div(num(1), d) : div(du, d);
        const table = {
          sin: ["(\\sin u)' = u'\\cos u", () => chain(fn("cos", u))],
          cos: ["(\\cos u)' = -u'\\sin u", () => simp(neg(chain(fn("sin", u))))],
          tan: ["(\\tan u)' = \\tfrac{u'}{\\cos^2 u}", () => over(pow(fn("cos", u), num(2)))],
          ln: ["(\\ln u)' = \\tfrac{u'}{u}", () => over(u)],
          log: ["(\\log u)' = \\tfrac{u'}{u\\ln 10}", () => over(mul(u, fn("ln", num(10))))],
          logb: ["(\\log_b u)' = \\tfrac{u'}{u\\ln b}", () => over(mul(u, fn("ln", num(n.base))))],
          sqrt: ["(\\sqrt{u})' = \\tfrac{u'}{2\\sqrt{u}}", () => over(mul(num(2), n))],
          cbrt: ["(\\sqrt[3]{u})' = \\tfrac{u'}{3\\sqrt[3]{u^2}}", () => over(mul(num(3), fn("cbrt", pow(u, num(2)))))],
          abs: ["(|u|)' = \\tfrac{u}{|u|}\\,u'", () => simp(mul(div(u, n), du))],
          asin: ["(\\arcsin u)' = \\tfrac{u'}{\\sqrt{1-u^2}}", () => over(fn("sqrt", sub(num(1), pow(u, num(2)))))],
          acos: ["(\\arccos u)' = -\\tfrac{u'}{\\sqrt{1-u^2}}", () => neg(over(fn("sqrt", sub(num(1), pow(u, num(2))))))],
          atan: ["(\\arctan u)' = \\tfrac{u'}{1+u^2}", () => over(add(num(1), pow(u, num(2))))],
          cot: ["(\\cot u)' = -\\tfrac{u'}{\\sin^2 u}", () => neg(over(pow(fn("sin", u), num(2))))],
          sec: ["(\\sec u)' = u'\\sec u\\tan u", () => chain(mul(fn("sec", u), fn("tan", u)))],
          csc: ["(\\csc u)' = -u'\\csc u\\cot u", () => simp(neg(chain(mul(fn("csc", u), fn("cot", u)))))],
          sinh: ["(\\sinh u)' = u'\\cosh u", () => chain(fn("cosh", u))],
          cosh: ["(\\cosh u)' = u'\\sinh u", () => chain(fn("sinh", u))],
          tanh: ["(\\tanh u)' = \\tfrac{u'}{\\cosh^2 u}", () => over(pow(fn("cosh", u), num(2)))]
        }[n.n];
        return note( tr("Função composta"), table[0], table[1]());
      }
    }
    return num(0);
  }

  /* ---------- polinómios e frações algébricas (coeficientes do grau maior para o menor) ---------- */
  const trim = p => { let i = 0; while (i < p.length - 1 && Math.abs(p[i]) < 1e-10) i++; return p.slice(i).map(clean); };
  const padd = (a, b, s = 1) => { const n = Math.max(a.length, b.length), r = []; for (let i = 0; i < n; i++) r.push((a[i - n + a.length] || 0) + s * (b[i - n + b.length] || 0)); return trim(r); };
  const pmul = (a, b) => { const r = Array(a.length + b.length - 1).fill(0); a.forEach((x, i) => b.forEach((y, j) => r[i + j] += x * y)); return trim(r); };
  function toPoly(n) {
    if (!hasX(n)) { const v = ev(n, 0); return isFinite(v) ? [v] : null; }
    if (n.t === "x") return [1, 0];
    if (n.t === "neg") { const a = toPoly(n.a); return a && a.map(v => -v); }
    if (n.t === "add" || n.t === "sub" || n.t === "mul") { const a = toPoly(n.a), b = toPoly(n.b); if (!a || !b || a.length + b.length > 22) return null; return n.t === "mul" ? pmul(a, b) : padd(a, b, n.t === "add" ? 1 : -1); }
    if (n.t === "div" && !hasX(n.b)) { const a = toPoly(n.a), k = ev(n.b, 0); return a && k ? trim(a.map(v => v / k)) : null; }
    if (n.t === "pow" && !hasX(n.b)) {
      const a = toPoly(n.a), k = ev(n.b, 0);
      if (!a || !Number.isInteger(k) || k < 0 || k > 10 || (a.length - 1) * k > 12) return null;
      let r = [1]; for (let i = 0; i < k; i++) r = pmul(r, a); return r;
    }
    return null;
  }
  function toRat(n) {
    const p = toPoly(n); if (p) return { p, q: [1] };
    if (n.t === "neg") { const a = toRat(n.a); return a && { p: a.p.map(v => -v), q: a.q }; }
    if (n.a === undefined || n.b === undefined) return null;
    const a = toRat(n.a); if (!a) return null;
    if (n.t === "pow") { if (hasX(n.b)) return null; const k = ev(n.b, 0); if (!Number.isInteger(k) || Math.abs(k) > 6) return null; let p2 = [1], q2 = [1]; for (let i = 0; i < Math.abs(k); i++) { p2 = pmul(p2, a.p); q2 = pmul(q2, a.q); } return k < 0 ? { p: q2, q: p2 } : { p: p2, q: q2 }; }
    const b = toRat(n.b); if (!b || a.p.length + a.q.length + b.p.length + b.q.length > 24) return null;
    if (n.t === "mul") return { p: pmul(a.p, b.p), q: pmul(a.q, b.q) };
    if (n.t === "div") return b.p.every(v => !v) ? null : { p: pmul(a.p, b.q), q: pmul(a.q, b.p) };
    if (same(a.q, b.q)) return { p: padd(a.p, b.p, n.t === "add" ? 1 : -1), q: a.q };
    return { p: padd(pmul(a.p, b.q), pmul(b.p, a.q), n.t === "add" ? 1 : -1), q: pmul(a.q, b.q) };
  }
  function polyTex(p) {
    const n = p.length - 1; let out = "";
    p.forEach((c, i) => {
      if (Math.abs(c) < 1e-10) return;
      const g = n - i, a = Math.abs(c), coef = Math.abs(a - 1) < 1e-10 && g > 0 ? "" : nice(a), v = g === 0 ? "" : g === 1 ? "x" : `x^{${g}}`;
      out += (out ? (c < 0 ? " - " : " + ") : c < 0 ? "-" : "") + coef + v;
    });
    return out || "0";
  }
  const pval = (p, x) => p.reduce((s, c) => s * x + c, 0);
  const pdiv = (p, r) => { const q = [p[0]]; for (let i = 1; i < p.length - 1; i++) q.push(p[i] + q[i - 1] * r); return q; };

  /* ---------- zeros numéricos ---------- */
  function scan(f, lo = -60, hi = 60, n = 24000) {
    const out = [], h = (hi - lo) / n;
    const push = z => { if (Math.abs(z - Math.round(z * 1000) / 1000) < 1e-7) z = Math.round(z * 1000) / 1000; if (!out.some(o => Math.abs(o - z) < 1e-5)) out.push(clean(z)); };
    let x0 = lo, a = f(lo), prev = NaN;
    for (let i = 1; i <= n && out.length < 60; i++) {
      const x1 = lo + i * h, b = f(x1);
      if (a === 0) { if (b !== 0 && prev !== 0) push(x0); }
      else if (a * b < 0) {
        let l = x0, r = x1, fl = a;
        for (let k = 0; k < 60; k++) { const m = (l + r) / 2, fm = f(m); if (!isFinite(fm)) break; if (fl * fm <= 0) r = m; else { l = m; fl = fm; } }
        const z = (l + r) / 2;
        if (Math.abs(f(z)) < 1e-6 * Math.max(1, Math.abs(a), Math.abs(b))  && Math.abs(f(z)) <= Math.min(Math.abs(a), Math.abs(b))) push(z);
      } else if (isFinite(prev) && Math.abs(a) < Math.abs(prev) && Math.abs(a) < Math.abs(b) && a * prev > 0 && a * b > 0) {
        /* toca no eixo sem atravessar */
        let l = x0 - h, r = x1;
        for (let k = 0; k < 70; k++) { const m1 = l + (r - l) / 3, m2 = r - (r - l) / 3; if (Math.abs(f(m1)) < Math.abs(f(m2))) r = m2; else l = m1; }
        if (Math.abs(f((l + r) / 2)) < 1e-9) push((l + r) / 2);
      }
      prev = a; x0 = x1; a = b;
    }
    return out.sort((p, q) => p - q);
  }

  /* ---------- resolver um polinómio = 0 ---------- */
  function solvePoly(p, steps) {
    p = trim(p);
    const n = p.length - 1;
    if (n === 0) { const all = Math.abs(p[0]) < 1e-10; steps.push(all ?  tr("Fica $0=0$: é verdade para <strong>qualquer</strong> $x$.") :  tr`Fica $${nice(p[0])}=0$, que é falso: <strong>não há solução</strong>.`); return { sols: [], all }; }
    if (n === 1) { const [a, b] = p, x = -b / a; if (b) steps.push( tr`Passamos o termo sem $x$ para o outro lado: $${polyTex([a, 0])}=${nice(-b)}$.`); if (a !== 1) steps.push( tr`Dividimos por $${nice(a)}$: $${eqs(x)}$.`); else steps.push(`$${eqs(x)}$.`); return { sols: [x] }; }
    if (n === 2) {
      let [a, b, c] = p;
      const D = clean(b * b - 4 * a * c);
      steps.push( tr`Equação do 2.º grau com $a=${nice(a)}$, $b=${nice(b)}$, $c=${nice(c)}$.`, `Discriminante: $\\Delta=b^2-4ac=${b < 0 ? `(${nice(b)})` : nice(b)}^2-4\\cdot ${a < 0 ? `(${nice(a)})` : nice(a)}\\cdot ${c < 0 ? `(${nice(c)})` : nice(c)}=${nice(D)}$.`);
      const xv = -b / (2 * a);
      if (D < 0) {
        const im = Math.sqrt(-D) / (2 * Math.abs(a));
        steps.push( tr`Como $\\Delta\\lt0$, <strong>não há soluções reais</strong>.`,  tr`Nos complexos, com $i^2=-1$: $x=\\dfrac{-b\\pm i\\sqrt{-\\Delta}}{2a}$, ou seja, $x_1=${nice(xv)}+${nice(im)}\\,i$ e $x_2=${nice(xv)}-${nice(im)}\\,i$.`);
        return { sols: [], complex: [xv, im] };
      }
      if (D === 0) { steps.push( tr`Como $\\Delta=0$, há uma solução (dupla): $x=-\\dfrac{b}{2a}$, logo $${eqs(xv)}$.`); return { sols: [xv] }; }
      const x1 = (-b - Math.sqrt(D)) / (2 * a), x2 = (-b + Math.sqrt(D)) / (2 * a), s = [x1, x2].sort((u, v) => u - v);
      steps.push( tr`Como $\\Delta\\gt0$, há duas soluções: $x=\\dfrac{-b\\pm\\sqrt{\\Delta}}{2a}=\\dfrac{${nice(-b)}\\pm\\sqrt{${nice(D)}}}{${nice(2 * a)}}$.`);
      steps.push( tr`Logo $${surdRoot(a, b, D, s[0], "x_1")}$ e $${surdRoot(a, b, D, s[1], "x_2")}$.`);
      return { sols: s };
    }
    /* grau 3 ou mais */
    if (Math.abs(p[n]) < 1e-10) {
      steps.push( tr`Não há termo independente, por isso pomos $x$ em evidência: $x\\left(${polyTex(p.slice(0, -1))}\\right)=0$. Então $x=0$ ou o que está entre parênteses é zero.`);
      const r = solvePoly(p.slice(0, -1), steps);
      return { sols: uniq([0, ...r.sols]), complex: r.complex };
    }
    let cand = null;
    const lead = ratio(p[0], 100), last = ratio(p[n], 100);
    if (lead && last) {
      const den = p.reduce((m, c) => { const r = ratio(c, 100); return r ? m * r[1] / gcd(m, r[1]) : NaN; }, 1);
      if (isFinite(den) && den < 1e5) {
        const a0 = Math.round(Math.abs(p[n] * den)), an = Math.round(Math.abs(p[0] * den));
        const divs = m => { const d = []; for (let i = 1; i <= Math.min(m, 2000); i++) if (m % i === 0) d.push(i); return d; };
        outer: for (const u of divs(a0)) for (const v of divs(an)) for (const z of [u / v, -u / v]) if (Math.abs(pval(p, z)) < 1e-8) { cand = z; break outer; }
      }
    }
    if (cand !== null) {
      const q = trim(pdiv(p, cand));
      steps.push( tr`Testando divisores, $P(${nice(cand)})=0$. Pela regra de Ruffini: $${polyTex(p)}=\\left(x ${cand < 0 ? "+" : "-"} ${nice(Math.abs(cand))}\\right)\\left(${polyTex(q)}\\right)$.`);
      const r = solvePoly(q, steps);
      return { sols: uniq([cand, ...r.sols]), complex: r.complex };
    }
    const bound = 1 + Math.max(...p.slice(1).map(c => Math.abs(c / p[0])));
    const z = scan(x => pval(p, x), -Math.min(bound, 1e4), Math.min(bound, 1e4));
    steps.push( tr`O polinómio $${polyTex(p)}$ não tem uma fatorização simples, por isso procuramos os zeros <strong>numericamente</strong> (onde muda de sinal ou toca no eixo).`, z.length ?  tr`Obtemos ${z.map(v => `$x\\approx ${T(v, 4)}$`).join(", ")}.` :  tr("Não há zeros reais."));
    return { sols: z, numeric: true };
  }
  function surdRoot(a, b, D, v, name) {
    if (isExact(v)) return eqs(v, name);
    const d = ratio(D, 1), bb = ratio(b, 1), aa = ratio(a, 1);
    if (d && bb && aa) {
      let [c, m] = surd(d[0]), top = -bb[0], den = 2 * aa[0];
      const sign = (v - top / den) > 0 ? 1 : -1;
      const g = gcd(gcd(top, c), den); top /= g; c /= g; den /= g;
      if (den < 0) { den = -den; top = -top; }
      const rad = `${c === 1 ? "" : c}\\sqrt{${m}}`, s = sign > 0 ? "+" : "-";
      const body = top ? `${top} ${s} ${rad}` : `${sign > 0 ? "" : "-"}${rad}`;
      return `${name}=${den === 1 ? body : `\\dfrac{${body}}{${den}}`}\\approx ${T(v, 4)}`;
    }
    return `${name}\\approx ${T(v, 4)}`;
  }
  const uniq = a => a.slice().sort((p, q) => p - q).filter((v, i, s) => !i || Math.abs(v - s[i - 1]) > 1e-7);

  /* ---------- isolar x quando aparece uma só vez ---------- */
  function isolate(u, v, steps, state, depth = 0) {
    /* resolve u(x) = v, com v constante */
    const show = (a, b) => `${tex(a)}=${nice(b)}`;
    const val = n => ev(n, 0);
    const none = why => { steps.push(why +  tr(" Este caso não dá solução.")); return []; };
    const next = (a, b, how) => { steps.push(`${how}: $${show(a, b)}$.`); return isolate(a, b, steps, state, depth + 1); };
    if (u.t === "x") return [v];
    if (depth > 12) return null;
    if (u.t === "neg") return next(u.a, -v,  tr("Trocamos o sinal dos dois lados"));
    if (u.t === "add" || u.t === "sub" || u.t === "mul" || u.t === "div") {
      const left = hasX(u.a), w = left ? u.a : u.b, k = val(left ? u.b : u.a);
      if (!isFinite(k)) return null;
      if (u.t === "add") return next(w, v - k,  tr`Subtraímos $${nice(k)}$ aos dois lados`);
      if (u.t === "sub") return left ? next(w, v + k,  tr`Somamos $${nice(k)}$ aos dois lados`) : next(w, k - v,  tr("Passamos o termo com $x$ para um lado e o resto para o outro"));
      if (u.t === "mul") { if (!k) return null; return next(w, v / k,  tr`Dividimos os dois lados por $${nice(k)}$`); }
      if (left) { if (!k) return null; return next(w, v * k,  tr`Multiplicamos os dois lados por $${nice(k)}$`); }
      if (Math.abs(v) < 1e-12) return none( tr`Uma fração com numerador $${nice(k)}$ nunca é zero.`);
      if (!k) return null;
      return next(w, k / v,  tr("Trocamos o denominador com o resultado"));
    }
    if (u.t === "pow") {
      if (!hasX(u.b)) {
        const k = val(u.b);
        if (Number.isInteger(k) && k > 1) {
          if (k % 2 === 0) {
            if (v < -1e-12) return none( tr`Uma potência de expoente par nunca é negativa.`);
            const r = Math.pow(Math.max(v, 0), 1 / k);
            if (r < 1e-12) return next(u.a, 0,  tr("Aplicamos a raiz"));
            steps.push( tr`Expoente par: há o caso positivo e o negativo, $${tex(u.a)}=\\pm ${nice(r)}$.`);
            const a = isolate(u.a, r, steps, state, depth + 1), b = isolate(u.a, -r, steps, state, depth + 1);
            return a && b ? [...a, ...b] : null;
          }
          return next(u.a, Math.sign(v) * Math.pow(Math.abs(v), 1 / k),  tr`Aplicamos a raiz de índice ${k}`);
        }
        if (!k || v < 0) return null;
        return next(u.a, Math.pow(v, 1 / k),  tr`Elevamos os dois lados a $\\frac{1}{${nice(k)}}$`);
      }
      if (!hasX(u.a)) {
        const base = val(u.a);
        if (!(base > 0) || base === 1) return null;
        if (v <= 0) return none( tr("Uma exponencial é sempre positiva."));
        const w = clean(Math.log(v) / Math.log(base));
        steps.push( tr`Aplicamos logaritmo aos dois lados: $${tex(u.b)}=\\log_{${tex(u.a)}}${nice(v)}$, isto é, $${tex(u.b)}${isExact(w) ? "=" : "\\approx "}${nice(w)}$.`);
        return isolate(u.b, Math.log(v) / Math.log(base), steps, state, depth + 1);
      }
      return null;
    }
    if (u.t === "fn") {
      const a = u.a;
      switch (u.n) {
        case "sqrt": return v < 0 ? none( tr("Uma raiz quadrada nunca é negativa.")) : next(a, v * v,  tr("Elevamos os dois lados ao quadrado"));
        case "cbrt": return next(a, v ** 3,  tr("Elevamos os dois lados ao cubo"));
        case "abs": {
          if (v < 0) return none( tr("Um módulo nunca é negativo."));
          if (v === 0) return next(a, 0,  tr("O módulo só é zero se o que está dentro for zero"));
          steps.push( tr`Módulo: há dois casos, $${tex(a)}=${nice(v)}$ ou $${tex(a)}=${nice(-v)}$.`);
          const p = isolate(a, v, steps, state, depth + 1), q = isolate(a, -v, steps, state, depth + 1);
          return p && q ? [...p, ...q] : null;
        }
        case "ln": return next(a, Math.exp(v),  tr("Aplicamos a exponencial de base $e$"));
        case "log": return next(a, 10 ** v,  tr("Usamos a base 10 nos dois lados"));
        case "logb": return next(a, u.base ** v,  tr`Usamos a base ${fmt(u.base)} nos dois lados`);
        case "asin": case "acos": case "atan": {
          const ok = u.n === "asin" ? Math.abs(v) <= Math.PI / 2 : u.n === "acos" ? v >= 0 && v <= Math.PI : Math.abs(v) < Math.PI / 2;
          if (!ok) return none( tr("Esse valor está fora do que a função inversa pode dar."));
          return next(a, clean(u.n === "asin" ? Math.sin(v) : u.n === "acos" ? Math.cos(v) : Math.tan(v)),  tr("Aplicamos a função trigonométrica"));
        }
        case "sec": case "csc": case "cot": {
          if (v === 0) return u.n === "cot" ? isolate(fn("cos", a), 0, steps, state, depth + 1) : none( tr("Essa função nunca é zero."));
          const other = u.n === "sec" ? "cos" : u.n === "csc" ? "sin" : "tan";
          return next(fn(other, a), 1 / v,  tr("Usamos o inverso"));
        }
        case "sinh": return next(a, Math.asinh(v),  tr("Aplicamos a função inversa do seno hiperbólico"));
        case "tanh": return Math.abs(v) >= 1 ? none( tr("A tangente hiperbólica está sempre entre −1 e 1.")) : next(a, Math.atanh(v),  tr("Aplicamos a função inversa da tangente hiperbólica"));
        case "cosh": {
          if (v < 1) return none( tr("O cosseno hiperbólico nunca é menor que 1."));
          const w = Math.acosh(v);
          if (w < 1e-9) return next(a, 0,  tr("O mínimo do cosseno hiperbólico é em 0"));
          steps.push( tr`O cosseno hiperbólico é par: $${tex(a)}=\\pm ${nice(w)}$.`);
          const p = isolate(a, w, steps, state, depth + 1), q = isolate(a, -w, steps, state, depth + 1);
          return p && q ? [...p, ...q] : null;
        }
        case "sin": case "cos": case "tan": {
          const line = toPoly(a);
          if (!line || line.length !== 2 || depth > 0 && state.periodic) return null;
          if (u.n !== "tan" && Math.abs(v) > 1 + 1e-12) return none( tr("O seno e o cosseno estão sempre entre −1 e 1."));
          const w = Math.max(-1, Math.min(1, v));
          const angles = u.n === "tan" ? [Math.atan(v)] : u.n === "sin" ? [Math.asin(w), Math.PI - Math.asin(w)] : [Math.acos(w), -Math.acos(w)];
          const period = u.n === "tan" ? Math.PI : 2 * Math.PI;
          const list = angles.filter((t, i) => !i || Math.abs(Math.sin((t - angles[0]) / 2)) > 1e-9);
          steps.push( tr`Os ângulos que servem são $${tex(a)}=${list.map(nice).join("$ ou $" + tex(a) + "=")}$, repetindo-se de $${nice(period)}$ em $${nice(period)}$.`);
          const [m, b] = line, per = period / Math.abs(m);
          const bases = list.map(t => (((t - b) / m) % per + per) % per);
          state.periodic = state.periodic || { per, bases: [] };
          state.periodic.bases.push(...bases);
          steps.push( tr`Resolvendo em ordem a $x$, com $k$ inteiro: ${uniq(bases).map(z => `$x=${Math.abs(z) < 1e-10 ? "" : nice(z) + "+"}${nice(per)}\\,k$`).join(" ou ")}.`);
          return [-2, -1, 0, 1, 2].flatMap(k => bases.map(z => z + k * per));
        }
      }
    }
    return null;
  }

  /* ---------- resolver lhs = rhs ---------- */
  function solve(lhs, rhs) {
    const steps = [], state = {};
    const L = simp(lhs), R = simp(rhs), h = sub(L, R);
    const f = x => ev(L, x) - ev(R, x);
    steps.push( tr`Queremos resolver $${tex(L)}=${tex(R)}$.`);
    const conds = conditions(sub(lhs, rhs));
    if (conds.length) steps.push( tr`Condições para a equação fazer sentido: ${conds.map(c => `$${c.tex}$`).join(", ")}.`);
    let res = null;
    if (countX(h) === 1) {
      const [u, c] = hasX(L) ? [L, R] : [R, L];
      const mark = steps.length, s = isolate(u, ev(c, 0), steps, state);
      if (s) res = { sols: s }; else { steps.length = mark; delete state.periodic; }
    }
    if (!res && isN(R, 0) && L.t === "mul" && hasX(L.a) && hasX(L.b)) {
      steps.push( tr`Um produto é zero quando um dos fatores é zero: $${tex(L.a)}=0$ ou $${tex(L.b)}=0$.`);
      const a = solve(L.a, num(0)), b = solve(L.b, num(0));
      const own = s => !/^(Queremos|Condições|<strong>Solução)/.test(s);
      steps.push(...a.steps.filter(own), ...b.steps.filter(own));
      res = { sols: [...a.sols, ...b.sols], numeric: a.numeric || b.numeric, both: a.periodic || b.periodic ? `${a.answer} ou ${b.answer}` : null };
    }
    if (!res) {
      const p = toPoly(h);
      if (p) {
        if (!isN(R, 0) || polyTex(p) !== tex(L)) steps.push( tr`Passamos tudo para o primeiro membro e juntamos os termos semelhantes: $${polyTex(p)}=0$.`);
        res = solvePoly(p, steps);
      } else {
        const r = toRat(h);
        if (r && r.q.length > 1) {
          const whole = `\\dfrac{${polyTex(r.p)}}{${polyTex(r.q)}}`;
          if (whole !== tex(h.a) || !isN(R, 0)) steps.push( tr`Reduzimos tudo ao mesmo denominador: $${whole}=0$.`);
          steps.push( tr`Uma fração é zero quando o numerador é zero e o denominador não: resolvemos $${polyTex(r.p)}=0$.`);
          res = solvePoly(r.p, steps);
        }
      }
    }
    if (!res) {
      const z = scan(f);
      steps.push( tr("Esta equação não se resolve isolando o $x$ com as operações habituais. Procuramos então as soluções <strong>numericamente</strong>, entre −60 e 60."), z.length ?  tr`Encontrámos ${z.length > 12 ?  tr("muitas; as 12 mais próximas de zero são ") : ""}${z.slice().sort((a, b) => Math.abs(a) - Math.abs(b)).slice(0, 12).sort((a, b) => a - b).map(v => `$x\\approx ${T(v, 4)}$`).join(", ")}.` :  tr("Não encontrámos nenhuma solução real nesse intervalo."));
      res = { sols: z, numeric: true };
    }
    let sols = uniq(res.sols.filter(isFinite));
    if (res.both) { steps.push( tr`<strong>Solução:</strong> ${res.both}.`); return { steps, sols: sols.filter(x => Math.abs(f(x)) < 1e-5), answer: res.both, periodic: { per: 0, bases: [] }, numeric: res.numeric }; }
    const good = sols.filter(x => { const v = f(x); return isFinite(v) && Math.abs(v) < 1e-5 * Math.max(1, Math.abs(ev(L, x))); });
    const bad = sols.filter(x => !good.includes(x));
    if (bad.length && !state.periodic) steps.push( tr`Verificação: ${bad.map(v => `$x=${nice(v)}$`).join(", ")} não serve (não respeita as condições), por isso rejeitamos.`);
    sols = good;
    const periodic = state.periodic && sols.length ? { per: state.periodic.per, bases: uniq(state.periodic.bases) } : null;
    /* junta famílias igualmente espaçadas: 0 + 2πk e π + 2πk é o mesmo que πk */
    if (periodic && periodic.bases.length > 1) { const n = periodic.bases.length, step = periodic.per / n; if (periodic.bases.every((z, i) => Math.abs(z - periodic.bases[0] - i * step) < 1e-9)) { periodic.per = step; periodic.bases = [periodic.bases[0]]; } }
    const family = z => `$x=${Math.abs(z) < 1e-10 ? "" : nice(z) + "+"}${nice(periodic.per)}\\,k$`;
    let answer;
    if (res.all) answer =  tr("todos os números reais") + (conds.length ?  tr(" do domínio") : "");
    else if (periodic) answer = periodic.bases.map(family).join(" ou ") +  tr(", com $k$ inteiro");
    else if (sols.length) answer = sols.slice(0, 12).map(v => `$${eqs(v)}$`).join(" ; ") + (sols.length > 12 ? " …" : "");
    else if (res.complex) answer =  tr`sem soluções reais; complexas: $${nice(res.complex[0])}\\pm ${nice(res.complex[1])}\\,i$`;
    else answer =  tr("não há solução real");
    steps.push( tr`<strong>Solução:</strong> ${answer}.`);
    return { steps, sols, answer, periodic, numeric: res.numeric, all: res.all };
  }

  /* ---------- domínio ---------- */
  function conditions(n) {
    const out = [], seen = new Set();
    const put = (arg, op, texto) => { if (!hasX(arg) || seen.has(texto)) return; seen.add(texto); out.push({ arg, op, tex: texto }); };
    (function walk(k) {
      if (k.t === "div") put(k.b, "≠", `${tex(k.b)}\\neq 0`);
      if (k.t === "fn") {
        if (k.n === "sqrt") put(k.a, "≥", `${tex(k.a)}\\ge 0`);
        if (["ln", "log", "logb"].includes(k.n)) put(k.a, ">", `${tex(k.a)}\\gt 0`);
        if (k.n === "tan" || k.n === "sec") put(fn("cos", k.a), "≠", `\\cos\\left(${tex(k.a)}\\right)\\neq 0`);
        if (k.n === "cot" || k.n === "csc") put(fn("sin", k.a), "≠", `\\sin\\left(${tex(k.a)}\\right)\\neq 0`);
        if (k.n === "asin" || k.n === "acos") put(sub(num(1), fn("abs", k.a)), "≥", `-1\\le ${tex(k.a)}\\le 1`);
      }
      if (k.t === "pow") {
        if (!hasX(k.b)) { const e = ev(k.b, 0); if (!Number.isInteger(e)) { const q = ratio(e, 99); if (!q || q[1] % 2 === 0) put(k.a, e > 0 ? "≥" : ">", `${tex(k.a)}${e > 0 ? "\\ge" : "\\gt"} 0`); else if (e < 0) put(k.a, "≠", `${tex(k.a)}\\neq 0`); } else if (e < 0) put(k.a, "≠", `${tex(k.a)}\\neq 0`); }
        else if (hasX(k.a)) put(k.a, ">", `${tex(k.a)}\\gt 0`);
      }
      kids(k).forEach(walk);
    })(n);
    return out;
  }
  const test = (c, x) => { const v = ev(c.arg, x); return isFinite(v) && (c.op === "≠" ? Math.abs(v) > 1e-9 : c.op === ">" ? v > 0 : v >= -1e-12); };
  /* reta partida pelos pontos críticos, mantendo onde ok(x) */
  function intervals(points, ok) {
    const p = uniq(points), pieces = [];
    for (let i = 0; i <= p.length; i++) {
      const a = i ? p[i - 1] : -Infinity, b = i < p.length ? p[i] : Infinity;
      const m = !isFinite(a) && !isFinite(b) ? 0.1234 : !isFinite(a) ? b - 1.2345 : !isFinite(b) ? a + 1.2345 : (a + b) / 2;
      pieces.push({ a, b, in: ok(m) });
      if (i < p.length) pieces.push({ a: b, b, point: true, in: ok(b) });
    }
    const out = []; let cur = null;
    for (const s of pieces) {
      if (s.in) { if (!cur) cur = { a: s.a, b: s.b, ac: !!s.point, bc: !!s.point }; else { cur.b = s.b; cur.bc = !!s.point; } }
      else if (cur) { out.push(cur); cur = null; }
    }
    if (cur) out.push(cur);
    return out;
  }
  function intervalTex(list) {
    if (!list.length) return "\\varnothing";
    if (list.length === 1 && list[0].a === -Infinity && list[0].b === Infinity) return "\\mathbb{R}";
    const n = v => v === -Infinity ? "-\\infty" : v === Infinity ? "+\\infty" : nice(v);
    /* reta sem alguns pontos */
    if (list[0].a === -Infinity && list[list.length - 1].b === Infinity && list.every((s, i) => !i || (s.a === list[i - 1].b && !s.ac))) return `\\mathbb{R}\\setminus\\left\\{${list.slice(1).map(s => n(s.a)).join(";\\,")}\\right\\}`;
    return list.map(s => s.a === s.b ? `\\{${n(s.a)}\\}` : `${s.ac ? "[" : "\\,]"}${n(s.a)};\\,${n(s.b)}${s.bc ? "]" : "[\\,"}`).join("\\cup ");
  }
  function domain(node) {
    const conds = conditions(node);
    const ok = x => conds.every(c => test(c, x)) && isFinite(ev(node, x));
    if (!conds.length) return { conds, tex: "\\mathbb{R}", list: [{ a: -Infinity, b: Infinity }], breaks: [] };
    const periodic = conds.some(c => some(c.arg, k => k.t === "fn" && ["sin", "cos", "tan", "cot", "sec", "csc"].includes(k.n)));
    let breaks = [];
    for (const c of conds) { const p = toPoly(c.arg); breaks.push(...(p && p.length > 1 ? solvePoly(p, []).sols : scan(x => ev(c.arg, x)))); }
    breaks = uniq(breaks);
    if (periodic) return { conds, periodic, breaks, tex: `\\{x\\in\\mathbb{R}: ${conds.map(c => c.tex).join(",\\ ")}\\}` };
    const list = intervals(breaks, ok);
    return { conds, list, breaks, tex: intervalTex(list) };
  }

  /* ---------- inequações ---------- */
  function solveIneq(lhs, rhs, op) {
    const L = simp(lhs), R = simp(rhs), opTex = { "<": "\\lt", ">": "\\gt", "≤": "\\le", "≥": "\\ge" }[op];
    const f = x => ev(L, x) - ev(R, x), h = sub(L, R);
    const steps = [ tr`Queremos resolver $${tex(L)}${opTex}${tex(R)}$.`];
    const inner = solve(L, R);
    const dom = domain(sub(lhs, rhs));
    if (dom.conds.length) steps.push( tr`Condições: ${dom.conds.map(c => `$${c.tex}$`).join(", ")}.`);
    steps.push( tr`Primeiro descobrimos onde os dois lados são <strong>iguais</strong>: ${inner.answer}.`);
    const periodic = !!inner.periodic || dom.periodic;
    const zeros = periodic ? scan(f, -10, 10, 4000) : inner.sols;
    const crit = uniq([...zeros, ...(periodic ? scan(x => { const v = 1 / f(x); return Math.abs(v) < 1e-7 ? 0 : v; }, -10, 10, 4000) : dom.breaks)]);
    const holds = x => { let v = f(x); if (!isFinite(v)) return false; if (Math.abs(v) < 1e-8) v = 0; return op === "<" ? v < 0 : op === ">" ? v > 0 : op === "≤" ? v <= 0 : v >= 0; };
    const list = intervals(crit, holds);
    if (crit.length && crit.length <= 8) {
      const edges = [-Infinity, ...crit, Infinity], n = v => v === -Infinity ? "-\\infty" : v === Infinity ? "+\\infty" : nice(v);
      const rows = edges.slice(1).map((b, i) => { const a = edges[i], m = !isFinite(a) ? b - 1.2345 : !isFinite(b) ? a + 1.2345 : (a + b) / 2, v = f(m); return `<tr><td>$\\left]${n(a)};\\,${n(b)}\\right[$</td><td>${!isFinite(v) ?  tr("não definida") : v > 0 ? "+" : v < 0 ? "−" : "0"}</td></tr>`; }).join("");
      steps.push( tr`Depois vemos o sinal de $${tex(simp(h))}$ em cada intervalo:<div class="tablewrap"><table><tr><th>Intervalo</th><th>Sinal</th></tr>${rows}</table></div>`);
    } else steps.push( tr("Depois testamos um ponto em cada intervalo entre essas soluções."));
    const answer = periodic ?  tr`$${intervalTex(list.filter(s => s.b > -10 && s.a < 10).map(s => ({ a: Math.max(s.a, -10), b: Math.min(s.b, 10), ac: s.a < -10 || s.ac, bc: s.b > 10 || s.bc })))}$ (mostrado apenas entre −10 e 10, porque repete-se)` : `$x\\in ${intervalTex(list)}$`;
    steps.push( tr`<strong>Solução:</strong> ${answer}.`);
    return { steps, answer, list, sols: zeros };
  }

  /* ---------- contas sem x, passo a passo ---------- */
  function calculate(node) {
    const lines = [tex(node)];
    let cur = node;
    const isAtom = n => n.t === "num";
    const reduce = n => {
      if (n.t === "num") return null;
      if (n.t === "const") return null;
      for (const key of ["a", "b"]) if (n[key]) { const r = reduce(n[key]); if (r) return { ...n, [key]: r }; }
      if (kids(n).every(k => isAtom(k) || k.t === "const")) {
        if (n.t === "neg") return n.a.t === "num" ? num(-n.a.v) : null;
        const v = ev(n, 0);
        return isFinite(v) ? num(clean(v)) : null;
      }
      return null;
    };
    for (let k = 0; k < 40; k++) { const r = reduce(cur); if (!r) break; cur = r; const t = tex(cur); if (t.replace(/dfrac/g, "frac") !== lines[lines.length - 1].replace(/dfrac/g, "frac")) lines.push(t); }
    return { lines, value: ev(node, 0) };
  }

  return { parse, parseExpr, ev, tex, simp, tidy, derive, toPoly, toRat, polyTex, scan, solve, solveIneq, solvePoly, domain, conditions, calculate, intervals, intervalTex, nice, isExact, eqs, hasX, uniq };
})();
