"use strict";
/* Derivadas, primitivas e integrais, limites e somatórios escritos no campo da calculadora. */
const OPS = (() => {
  const tokens = latex => (String(latex).replace(/\\differentialD/g, "d").replace(/\\(?:mathrm|operatorname)\{d\}/g, "d")
    .match(/\\[a-zA-Z]+|\\.|[^\s]/g) || []).filter(t => !["\\,", "\\;", "\\!", "\\:", "\\left", "\\right", "\\mleft", "\\mright", "\\limits", "\\displaystyle"].includes(t));
  /* lê um grupo {…} ou um só símbolo */
  const group = (tk, i) => {
    if (tk[i] !== "{") return [[tk[i]], i + 1];
    let depth = 0, j = i;
    for (; j < tk.length; j++) { if (tk[j] === "{") depth++; else if (tk[j] === "}" && !--depth) break; }
    return [tk.slice(i + 1, j), j + 1];
  };
  const join = tk => tk.map(t => /^\\[a-zA-Z]/.test(t) ? t + " " : t).join("");
  const body = (tk, what) => { if (!tk.length || tk.join("") === "()" || tk.includes("\\placeholder")) throw new Error( tr`Falta ${what}.`); return CAS.parseExpr(latexToText(join(tk))); };
  /* um limite de integração ou de somatório: número ou ±∞ */
  const bound = (tk, what) => {
    const s = tk.join("");
    if (/^\+?\\infty$/.test(s)) return Infinity;
    if (/^-\\infty$/.test(s)) return -Infinity;
    const n = body(tk, what);
    if (CAS.hasX(n)) throw new Error( tr`${what[0].toUpperCase() + what.slice(1)} tem de ser um número.`);
    const v = CAS.ev(n, 0);
    if (!isFinite(v)) throw new Error( tr`Não consigo calcular ${what}.`);
    return v;
  };

  function parse(latex) {
    const tk = tokens(latex), s = tk.join("");
    /* d/dx */
    let m = /^\\[dt]?frac\{d\}\{dx\}/.exec(s);
    if (m) { const [, i] = group(tk, 1), [, j] = group(tk, i); return { type: "deriv", f: body(tk.slice(j),  tr("a função a derivar")) }; }
    if (tk[0] === "\\int") {
      let i = 1; const lim = {};
      while (tk[i] === "_" || tk[i] === "^") { const [g, j] = group(tk, i + 1); lim[tk[i]] = g; i = j; }
      let rest = tk.slice(i);
      if (rest[rest.length - 2] === "d" && rest[rest.length - 1] === "x") rest = rest.slice(0, -2);
      const f = body(rest,  tr("a função a integrar"));
      if (!lim._ && !lim["^"]) return { type: "int", f };
      return { type: "defint", f, a: bound(lim._ || [],  tr("o limite inferior")), b: bound(lim["^"] || [],  tr("o limite superior")) };
    }
    if (tk[0] === "\\lim") {
      if (tk[1] !== "_") throw new Error( tr("Falta dizer para onde tende o x, por baixo de «lim»."));
      const [g, j] = group(tk, 2);
      const arrow = g.findIndex(t => t === "\\to" || t === "\\rightarrow");
      if (arrow < 0 || g[0] !== "x") throw new Error( tr("Escreve o limite como x → a."));
      let to = g.slice(arrow + 1), side = 0;
      const k = to.lastIndexOf("^");
      if (k > 0) { const [e] = group(to, k + 1); if (e.join("") === "+" || e.join("") === "-") { side = e[0] === "+" ? 1 : -1; to = to.slice(0, k); } }
      return { type: "lim", f: body(tk.slice(j),  tr("a função do limite")), a: bound(to,  tr("o valor para onde x tende")), side };
    }
    if (tk[0] === "\\sum") {
      let i = 1; const lim = {};
      while (tk[i] === "_" || tk[i] === "^") { const [g, j] = group(tk, i + 1); lim[tk[i]] = g; i = j; }
      const low = lim._ || [], eq = low.indexOf("="), v = low[0];
      if (eq !== 1 || !/^[a-z]$/.test(v) || v === "e") throw new Error( tr("Por baixo do Σ escreve, por exemplo, n = 1."));
      /* a letra do somatório passa a x para o motor de cálculo */
      const f = body(tk.slice(i).map(t => t === v ? "x" : t),  tr("o termo do somatório"));
      const a = bound(low.slice(2),  tr("o primeiro índice")), b = bound(lim["^"] || [],  tr("o último índice"));
      if (!Number.isInteger(a) || (b !== Infinity && !Number.isInteger(b))) throw new Error( tr("Os índices do somatório têm de ser inteiros."));
      return { type: "sum", f, a, b, v };
    }
    if (/\\int|\\lim|\\sum|\\[dt]?frac\{d\}\{dx\}/.test(s)) throw new Error( tr("A derivada, o integral, o limite e o somatório têm de ser escritos sozinhos, no início."));
    return null;
  }

  /* ---------- primitivas ---------- */
  const num = v => ({ t: "num", v }), X = { t: "x" };
  const bin = (t, a, b) => ({ t, a, b }), fn = (n, a) => ({ t: "fn", n, a });
  const scale = (k, n) => k === 1 ? n : CAS.simp(bin("mul", num(k), n));
  const over = (n, k) => k === 1 ? n : k === -1 ? { t: "neg", a: n } : bin("div", n, num(k));
  /* u = a·x + b */
  const linear = u => { const p = CAS.toPoly(u); return p && p.length === 2 ? { a: p[0], b: p[1] } : null; };
  const lnAbs = u => fn("ln", fn("abs", u));
  function prim(n, rules) {
    const use = r => { if (!rules.includes(r)) rules.push(r); };
    if (!CAS.hasX(n)) { use("\\int k\\,dx = kx"); return bin("mul", n, X); }
    if (n.t === "x") { use("\\int x^{n}dx = \\tfrac{x^{n+1}}{n+1}"); return bin("div", bin("pow", X, num(2)), num(2)); }
    if (n.t === "neg") { const a = prim(n.a, rules); return a && { t: "neg", a }; }
    if (n.t === "add" || n.t === "sub") { const a = prim(n.a, rules), b = a && prim(n.b, rules); use("\\int (u \\pm v) = \\int u \\pm \\int v"); return b && bin(n.t, a, b); }
    if (n.t === "mul" && (!CAS.hasX(n.a) || !CAS.hasX(n.b))) { const [k, u] = CAS.hasX(n.a) ? [n.b, n.a] : [n.a, n.b]; const F = prim(u, rules); use("\\int k\\,u = k\\int u"); return F && bin("mul", k, F); }
    if (n.t === "div" && !CAS.hasX(n.b)) { const F = prim(n.a, rules); return F && bin("div", F, n.b); }
    if (n.t === "div" && !CAS.hasX(n.a)) {
      const den = n.b, l = linear(den);
      if (l) { use("\\int \\tfrac{1}{x}dx = \\ln|x|"); return bin("mul", n.a, over(lnAbs(den), l.a)); }
      if (den.t === "pow" && !CAS.hasX(den.b)) return prim(bin("mul", n.a, bin("pow", den.a, num(-CAS.ev(den.b, 0)))), rules);
      if (den.t === "fn" && den.n === "sqrt" && linear(den.a)) return prim(bin("mul", n.a, bin("pow", den.a, num(-.5))), rules);
      const p = CAS.toPoly(den);
      if (p && p.length === 3 && p[1] === 0 && p[0] > 0 && p[2] > 0) { use("\\int \\tfrac{dx}{a x^2 + b} = \\tfrac{1}{\\sqrt{ab}}\\arctan\\left(x\\sqrt{a/b}\\right)"); const r = Math.sqrt(p[0] / p[2]); return bin("mul", n.a, bin("div", fn("atan", scale(r, X)), num(Math.sqrt(p[0] * p[2])))); }
    }
    if (n.t === "pow") {
      if (!CAS.hasX(n.b)) {
        const l = linear(n.a), k = CAS.ev(n.b, 0);
        if (l && k === -1) { use("\\int \\tfrac{1}{x}dx = \\ln|x|"); return over(lnAbs(n.a), l.a); }
        if (l) { use("\\int x^{n}dx = \\tfrac{x^{n+1}}{n+1}"); return over(bin("div", bin("pow", n.a, num(k + 1)), num(k + 1)), l.a); }
        if (n.a.t === "fn" && linear(n.a.a) && k === 2) {
          const u = n.a.a, a = linear(u).a, twice = fn("sin", scale(2, u));
          if (n.a.n === "sin") { use("\\sin^2 u = \\tfrac{1-\\cos 2u}{2}"); return bin("sub", bin("div", X, num(2)), bin("div", twice, num(4 * a))); }
          if (n.a.n === "cos") { use("\\cos^2 u = \\tfrac{1+\\cos 2u}{2}"); return bin("add", bin("div", X, num(2)), bin("div", twice, num(4 * a))); }
        }
        if (n.a.t === "fn" && linear(n.a.a) && k === -2 && n.a.n === "cos") { use("\\int \\tfrac{dx}{\\cos^2 x} = \\tan x"); return over(fn("tan", n.a.a), linear(n.a.a).a); }
      } else if (!CAS.hasX(n.a)) {
        const l = linear(n.b), base = CAS.ev(n.a, 0);
        if (l && base > 0 && base !== 1) {
          use(n.a.t === "const" && n.a.n === "e" ? "\\int e^{x}dx = e^{x}" : "\\int a^{x}dx = \\tfrac{a^{x}}{\\ln a}");
          return n.a.t === "const" && n.a.n === "e" ? over(n, l.a) : bin("div", n, scale(l.a, fn("ln", n.a)));
        }
      }
    }
    if (n.t === "div" && n.a.t === "num" && n.b.t === "pow" && n.b.a.t === "fn" && n.b.a.n === "cos" && CAS.ev(n.b.b, 0) === 2 && linear(n.b.a.a)) { use("\\int \\tfrac{dx}{\\cos^2 x} = \\tan x"); return bin("mul", n.a, over(fn("tan", n.b.a.a), linear(n.b.a.a).a)); }
    if (n.t === "fn") {
      const l = linear(n.a), u = n.a;
      if (!l) return null;
      const table = {
        sin: ["\\int \\sin x = -\\cos x", () => ({ t: "neg", a: fn("cos", u) })],
        cos: ["\\int \\cos x = \\sin x", () => fn("sin", u)],
        tan: ["\\int \\tan x = -\\ln|\\cos x|", () => ({ t: "neg", a: lnAbs(fn("cos", u)) })],
        cot: ["\\int \\cot x = \\ln|\\sin x|", () => lnAbs(fn("sin", u))],
        sinh: ["\\int \\sinh x = \\cosh x", () => fn("cosh", u)],
        cosh: ["\\int \\cosh x = \\sinh x", () => fn("sinh", u)],
        tanh: ["\\int \\tanh x = \\ln\\cosh x", () => fn("ln", fn("cosh", u))],
        sqrt: ["\\int \\sqrt{x}\\,dx = \\tfrac{2}{3}x^{3/2}", () => bin("div", bin("mul", num(2), bin("pow", u, bin("div", num(3), num(2)))), num(3))],
        cbrt: ["\\int \\sqrt[3]{x}\\,dx = \\tfrac{3}{4}x^{4/3}", () => bin("div", bin("mul", num(3), bin("pow", u, bin("div", num(4), num(3)))), num(4))],
        ln: ["\\int \\ln x = x\\ln x - x", () => bin("sub", bin("mul", u, fn("ln", u)), u)]
      }[n.n];
      if (!table) return null;
      use(table[0]);
      return over(table[1](), l.a);
    }
    /* por partes: polinómio × (eˣ, sin x, cos x) */
    if (n.t === "mul") {
      for (const [p, g] of [[n.a, n.b], [n.b, n.a]]) {
        const poly = CAS.toPoly(p);
        if (!poly || poly.length > 4) continue;
        const exp = g.t === "pow" && g.a.t === "const" && g.a.n === "e" && linear(g.b);
        const trig = g.t === "fn" && (g.n === "sin" || g.n === "cos") && linear(g.a);
        if (!exp && !trig) continue;
        const G = prim(g, rules), dp = CAS.simp(CAS.derive(p));
        const rest = G && prim(CAS.simp(bin("mul", dp, G)), rules);
        if (!rest) continue;
        use("\\int u\\,v' = uv - \\int u'v \\quad\\text{(por partes)}");
        return bin("sub", bin("mul", p, G), rest);
      }
    }
    /* produto ou potência de polinómios: desenvolve primeiro */
    const whole = CAS.toPoly(n);
    if (whole) {
      use("\\int x^{n}dx = \\tfrac{x^{n+1}}{n+1}");
      return whole.map((c, i) => { const g = whole.length - i; return c ? bin("div", bin("mul", num(c), g === 1 ? X : bin("pow", X, num(g))), num(g)) : null; }).filter(Boolean).reduce((s, t) => bin("add", s, t), num(0));
    }
    return null;
  }
  /* só aceita a primitiva se a sua derivada der a função */
  function antiderivative(f) {
    const rules = [], raw = prim(CAS.simp(f), rules);
    if (!raw) return null;
    const F = CAS.simp(raw);
    let checked = 0;
    for (const x of [.23, .71, 1.37, 2.9, -1.6, -.4, 4.4]) {
      const v = CAS.ev(f, x), h = 1e-5, d = (CAS.ev(F, x + h) - CAS.ev(F, x - h)) / (2 * h);
      if (!isFinite(v) || !isFinite(d)) continue;
      if (Math.abs(v - d) > 1e-4 * Math.max(1, Math.abs(v))) return null;
      checked++;
    }
    return checked ? { F, rules } : null;
  }

  /* ---------- limites ---------- */
  const fmtV = v => v === Infinity ? "+\\infty" : v === -Infinity ? "-\\infty" : CAS.nice(v);
  const exactish = v => isFinite(v) && Math.abs(v - Math.round(v * 1e4) / 1e4) < 2e-5 ? Math.round(v * 1e4) / 1e4 : v;
  /* aproxima-se por um lado: devolve o valor, ±∞, ou null se não estabiliza */
  function approach(f, a, side) {
    const xs = isFinite(a) ? [1e-2, 1e-3, 1e-4, 1e-5, 1e-6].map(h => a + side * h * Math.max(1, Math.abs(a))) : [1e2, 1e3, 1e4, 1e5, 1e6].map(v => Math.sign(a) * v);
    const v = xs.map(f);
    const [p, q, r] = v.slice(-3);
    if ([p, q, r].some(Number.isNaN)) return v.slice(0, 3).every(Number.isNaN) ? undefined : null;
    if (r === Infinity || r === -Infinity) return r;
    if (Math.abs(r) > 8 && Math.abs(r) > Math.abs(q) * 1.15 && Math.abs(q) > Math.abs(p) * 1.15 && Math.sign(r) === Math.sign(q)) return r > 0 ? Infinity : -Infinity;
    const d1 = Math.abs(q - p), d2 = Math.abs(r - q);
    if (d2 < 1e-4 * Math.max(1, Math.abs(r)) || (d2 < d1 * .5 && d2 < 1e-2)) return d2 < 1e-9 ? r : r + (r - q) * (d2 / Math.max(d1 - d2, 1e-300) < 1 ? d2 / (d1 - d2) : 0);
    /* cresce devagar mas sempre (ex.: ln x) */
    if (Math.abs(r) > 8 && v.every((x, i) => !i || (Math.abs(x) > Math.abs(v[i - 1]) && Math.abs(x - v[i - 1]) > .5))) return r > 0 ? Infinity : -Infinity;
    return null;
  }
  const same = (u, v) => u === v || (isFinite(u) && isFinite(v) && Math.abs(u - v) < 2e-3 * Math.max(1, Math.abs(u)));
  function limit(f, a, side) {
    const F = x => CAS.ev(f, x), S = CAS.simp(f), steps = [];
    const target = isFinite(a) ? CAS.nice(a) + (side ? `^{${side > 0 ? "+" : "-"}}` : "") : fmtV(a);
    const head = `\\displaystyle\\lim_{x\\to ${target}}`;
    steps.push( tr`Queremos $${head}${CAS.tex(f)}$.`);
    const right = isFinite(a) ? approach(F, a, 1) : approach(F, a, 1), left = isFinite(a) ? approach(F, a, -1) : right;
    const num_ = side > 0 ? right : side < 0 ? left : !isFinite(a) ? right : right === undefined ? left : left === undefined ? right : same(left, right) ? right : null;
    const value = isFinite(a) ? F(a) : NaN;
    let exact = null;
    if (isFinite(value) && num_ !== null && same(value, num_)) { exact = value; steps.push( tr`Basta <strong>substituir</strong>: $f(${CAS.nice(a)})=${CAS.nice(value)}$, e a função é contínua aí.`); }
    else if (S.t === "div") {
      let top = S.a, bot = S.b;
      const at = n => { if (isFinite(a)) return CAS.ev(n, a); const v = approach(x => CAS.ev(n, x), a, 1); return v === null || v === undefined ? NaN : v; };
      const p = CAS.toPoly(top), q = CAS.toPoly(bot);
      if (!isFinite(a) && p && q) {
        const dp = p.length - 1, dq = q.length - 1;
        steps.push( tr`É um quociente de polinómios no infinito: mandam os termos de maior grau, $\\dfrac{${CAS.polyTex([p[0], ...Array(dp).fill(0)])}}{${CAS.polyTex([q[0], ...Array(dq).fill(0)])}}$.`);
        exact = dp < dq ? 0 : dp === dq ? p[0] / q[0] : Math.sign(p[0] / q[0]) * (a < 0 && (dp - dq) % 2 ? -1 : 1) * Infinity;
      } else for (let k = 0; k < 4; k++) {
        const u = at(top), v = at(bot);
        const zero = Math.abs(u) < 1e-9 && Math.abs(v) < 1e-9, inf = Math.abs(u) === Infinity && Math.abs(v) === Infinity;
        if (!zero && !inf) {
          if (k && isFinite(u) && isFinite(v) && Math.abs(v) > 1e-9) { exact = u / v; steps.push( tr`Agora já se pode substituir: $\\dfrac{${fmtV(u)}}{${fmtV(v)}}=${CAS.nice(exact)}$.`); }
          else if (!k && Math.abs(v) < 1e-9 && Math.abs(u) > 1e-9) steps.push( tr`O numerador tende para $${CAS.nice(u)}$ e o denominador para $0$: a função cresce sem limite, e o sinal decide se é $+\\infty$ ou $-\\infty$.`);
          break;
        }
        const du = CAS.simp(CAS.tidy(CAS.derive(top))), dv = CAS.simp(CAS.tidy(CAS.derive(bot)));
        steps.push( tr`Dá uma indeterminação $\\tfrac{${zero ? "0" : "\\infty"}}{${zero ? "0" : "\\infty"}}$. Pela <strong>regra de L'Hôpital</strong>, derivamos em cima e em baixo: $${head}\\dfrac{${CAS.tex(du)}}{${CAS.tex(dv)}}$.`);
        top = du; bot = dv;
      }
    }
    let result;
    if (num_ === undefined) return { steps: [...steps,  tr("A função não está definida perto desse ponto.")], answer:  tr("não existe"), value: null };
    if (exact !== null && (num_ === null ? false : same(exact, num_))) result = exact;
    else if (num_ !== null) {
      result = exactish(num_);
      const xs = isFinite(a) ? [.1, .001, .00001].map(h => a + (side || 1) * h) : [10, 1000, 100000].map(v => Math.sign(a) * v);
      steps.push( tr`Calculamos valores cada vez mais perto: ${xs.map(x => `$f(${T(x, 5)})\\approx ${isFinite(F(x)) ? T(F(x), 5) : fmtV(F(x))}$`).join(", ")}.`);
    } else {
      if (isFinite(a) && !side && left !== null && right !== null) { steps.push( tr`Os limites laterais são diferentes: pela esquerda $${fmtV(exactish(left))}$, pela direita $${fmtV(exactish(right))}$.`); }
      else steps.push( tr("Os valores não se aproximam de nenhum número (por exemplo, a função oscila)."));
      return { steps: [...steps,  tr("<strong>Solução:</strong> o limite não existe.")], answer:  tr("o limite não existe"), value: null };
    }
    const isE = Math.abs(result - Math.E) < 1e-4;
    const equals = isE ? "=e\\approx 2{,}71828" : !isFinite(result) || CAS.isExact(result) ? `=${fmtV(result)}` : `\\approx ${fmtV(result)}`;
    const answer = `$${head}${CAS.tex(f)}${equals}$`;
    steps.push( tr`<strong>Solução:</strong> ${answer}.`);
    return { steps, answer, value: result };
  }

  /* ---------- somatórios ---------- */
  function sum(f, a, b, v) {
    const F = x => CAS.ev(f, x), steps = [], term = CAS.tex(f).replace(/(?<![a-zA-Z\\])x(?![a-zA-Z])/g, v);
    const head = `\\displaystyle\\sum_{${v}=${a}}^{${b === Infinity ? "\\infty" : b}}`;
    steps.push( tr`Queremos $${head}${term}$.`);
    if (b !== Infinity) {
      if (b < a) return { steps: [...steps,  tr("O último índice é menor que o primeiro: a soma é vazia e vale 0.")], answer: `$${head}${term}=0$` };
      if (b - a > 100000) throw new Error( tr("O somatório tem demasiados termos (o máximo é 100 000)."));
      const values = []; for (let n = a; n <= b; n++) { const y = F(n); if (!isFinite(y)) throw new Error( tr`O termo com ${v} = ${n} não está definido.`); values.push(y); }
      const total = values.reduce((s, y) => s + y, 0);
      const shown = values.length <= 8 ? values.map(CAS.nice) : [...values.slice(0, 4).map(CAS.nice), "\\dots", ...values.slice(-2).map(CAS.nice)];
      steps.push( tr`São ${values.length} termos. Substituímos $${v}$ por $${a}, ${a + 1 <= b ? a + 1 : a}, \\dots, ${b}$: $${shown.join("+").replace(/\+-/g, "-")}$.`);
      const result = `$${head}${term}=${CAS.nice(total)}$${CAS.isExact(total) && Number.isInteger(total) ? "" : ` $\\;\\approx ${T(total, 6)}$`}`;
      return { steps: [...steps,  tr`<strong>Solução:</strong> ${result}.`], answer: result };
    }
    const first = [0, 1, 2, 3, 4, 5].map(k => F(a + k));
    if (first.some(y => !isFinite(y))) throw new Error( tr("Há um termo que não está definido."));
    const r = first[1] / first[0];
    if (first[0] && first.every((y, i) => !i || Math.abs(y - first[i - 1] * r) < 1e-10 * Math.abs(first[i - 1])) && Math.abs(F(a + 30) - first[0] * r ** 30) < 1e-10) {
      if (Math.abs(r) < 1) {
        const total = first[0] / (1 - r), result = `$${head}${term}=${CAS.nice(total)}$`;
        steps.push( tr`É uma <strong>série geométrica</strong> com primeiro termo $${CAS.nice(first[0])}$ e razão $r=${CAS.nice(r)}$. Como $|r|\\lt 1$, soma $\\dfrac{a_1}{1-r}$.`,  tr`<strong>Solução:</strong> ${result}.`);
        return { steps, answer: result };
      }
      return { steps: [...steps,  tr`É uma série geométrica com razão $${CAS.nice(r)}$, com $|r|\\ge 1$.`,  tr("<strong>Solução:</strong> a série diverge.")], answer:  tr("a série diverge") };
    }
    let total = 0, last = 0;
    const N = 100000;
    for (let n = a; n < a + N; n++) { last = F(n); if (!isFinite(last)) break; total += last; }
    if (isFinite(last) && Math.abs(last) * N < 1e-3 * Math.max(1, Math.abs(total)) * 10) {
      const result = `$${head}${term}\\approx ${T(total, 4)}$`;
      return { steps: [...steps,  tr`Somámos os primeiros $100\\,000$ termos; os seguintes já são muito pequenos, por isso o valor é <strong>aproximado</strong>.`,  tr`<strong>Solução:</strong> ${result}.`], answer: result };
    }
    const grows = Math.abs(last) > 1e-9;
    /* termos do tamanho de c/n somam como a série harmónica, que diverge */
    const p1 = F(a + N) * (a + N), p2 = F(a + 10 * N) * (a + 10 * N);
    if (Math.abs(p1) > 1e-6 && Math.abs(p1 - p2) < 1e-2 * Math.abs(p1)) return { steps: [...steps,  tr("Para $n$ grande, os termos são do tamanho de $\\tfrac{c}{n}$: comportam-se como a <strong>série harmónica</strong>."),  tr("<strong>Solução:</strong> a série diverge.")], answer:  tr("a série diverge") };
    return { steps: [...steps, Math.abs(F(a + N)) > 1e-3 ?  tr("Os termos não tendem para zero, por isso a série <strong>diverge</strong>.") : grows ?  tr("Os termos encolhem devagar demais: não consigo confirmar que a série converge.") :  tr("Não consigo confirmar que a série converge.")], answer: Math.abs(F(a + N)) > 1e-3 ?  tr("a série diverge") :  tr("não consigo confirmar que converge") };
  }
  return { parse, antiderivative, limit, sum };
})();
