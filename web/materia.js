"use strict";
/* Temas descritos como dados (m-*.js): o exemplo, o «Explorar» e o teste saem da mesma descrição,
   que a versão C++ também lê (cpp/content/materia-*.json). O motor de C++ está em cpp/core/src/material.cpp.
   Nos textos, ⟨expressão⟩ é substituído pelo seu valor. */
const MATERIA = (() => {
  const gcd = (a, b) => { a = Math.abs(Math.round(a)); b = Math.abs(Math.round(b)); while (b) [a, b] = [b, a % b]; return a; };
  const isprime = n => { if (n < 2 || n !== Math.floor(n)) return 0; for (let d = 2; d * d <= n; d++) if (n % d === 0) return 0; return 1; };
  const num = (v, math, comma) => {
    if (!isFinite(v)) return "?";
    let r = Math.round(v * 10000) / 10000; if (r === 0) r = 0;
    let s = String(r);
    if (comma) s = s.replace(".", math ? "{,}" : ",");
    return math ? s : s.replace("-", "−");
  };
  const FUN = {
    abs: Math.abs, sqrt: Math.sqrt, floor: Math.floor, ceil: Math.ceil, round: x => Math.floor(x + .5), min: Math.min, max: Math.max,
    sin: d => Math.sin(d * Math.PI / 180), cos: d => Math.cos(d * Math.PI / 180),
    gcd, lcm: (a, b) => a && b ? Math.abs(a * b) / gcd(a, b) : 0, isprime,
    fr: (p, q) => { if (!q) return "?"; const g = gcd(p, q) || 1, s = q < 0 ? -1 : 1; p = s * p / g; q = s * q / g; return q === 1 ? String(p) : `${p < 0 ? "-" : ""}\\frac{${Math.abs(p)}}{${q}}`; },
    primes: n => { const out = []; for (let d = 2; n > 1 && d <= n; d++) { let k = 0; while (n % d === 0) { n /= d; k++; } if (k) out.push(k > 1 ? `${d}^{${k}}` : `${d}`); } return out.join(" \\cdot ") || "1"; },
    divs: n => { const out = []; for (let d = 1; d <= n && out.length < 40; d++) if (n % d === 0) out.push(d); return out.join(",\\ "); },
    mults: (n, k) => Array.from({ length: Math.min(12, k) }, (_, i) => n * (i + 1)).join(",\\ ")
  };
  /* uma expressão pequena: ?:, ||, &&, comparações, + - * / %, ^, funções e nomes */
  const cache = new Map();
  function parse(text) {
    let found = cache.get(text); if (found) return found;
    const tokens = text.match(/\d+(\.\d+)?|[A-Za-z_]\w*|'[^']*'|==|!=|<=|>=|\|\||&&|\S/g) || [];
    let i = 0;
    const eat = t => tokens[i] === t && ++i;
    const need = t => { if (!eat(t)) throw new Error(`expressão: falta ${t} em «${text}»`); };
    const level = (ops, next) => () => { let a = next(); while (ops.includes(tokens[i])) { const op = tokens[i++], l = a, r = next(); a = e => bin(op, l(e), r(e)); } return a; };
    const bin = (op, a, b) => op === "+" ? a + b : op === "-" ? a - b : op === "*" ? a * b : op === "/" ? a / b : op === "%" ? a % b
      : +(op === "==" ? a === b : op === "!=" ? a !== b : op === "<" ? a < b : op === ">" ? a > b : op === "<=" ? a <= b : op === ">=" ? a >= b : op === "&&" ? !!(a && b) : !!(a || b));
    const ternary = () => { const c = or(); if (!eat("?")) return c; const a = ternary(); need(":"); const b = ternary(); return e => c(e) ? a(e) : b(e); };
    const unary = () => { if (eat("!")) { const a = unary(); return e => +!a(e); } if (eat("-")) { const a = unary(); return e => -a(e); } return power(); };
    const power = () => { const a = primary(); if (!eat("^")) return a; const b = unary(); return e => Math.pow(a(e), b(e)); };
    const primary = () => {
      const t = tokens[i++];
      if (t === "(") { const a = ternary(); need(")"); return a; }
      if (/^\d/.test(t)) { const v = +t; return () => v; }
      if (t[0] === "'") { const v = t.slice(1, -1); return () => v; }
      if (t === "pi") return () => Math.PI;
      if (eat("(")) {
        const args = [];
        if (!eat(")")) { do args.push(ternary()); while (eat(",")); need(")"); }
        const f = FUN[t]; if (!f) throw new Error(`expressão: função ${t}`);
        return e => f(...args.map(a => a(e)));
      }
      return e => { if (!(t in e)) throw new Error(`expressão: falta o valor de ${t}`); return e[t]; };
    };
    const product = level(["*", "/", "%"], unary), sum = level(["+", "-"], product), compare = level(["==", "!=", "<", ">", "<=", ">="], sum);
    const and = level(["&&"], compare), or = level(["||"], and);
    found = ternary();
    if (i < tokens.length) throw new Error(`expressão: sobra «${tokens[i]}» em «${text}»`);
    cache.set(text, found); return found;
  }
  const value = (text, env) => parse(String(text))(env);
  /* o texto com os valores; dentro de $…$ os números escrevem-se para LaTeX */
  function fill(template, env, comma) {
    let math = false;
    return String(template).replace(/\$|⟨([^⟩]*)⟩/g, (m, expr) => {
      if (m === "$") { math = !math; return m; }
      const v = value(expr, env);
      return typeof v === "string" ? v : num(v, math, comma);
    });
  }
  function environment(start, defs) {
    const env = { ...start };
    for (const [name, expr] of defs || []) env[name] = value(expr, env);
    return env;
  }

  /* uma pergunta: números ao acaso até a condição se cumprir e haver três erradas diferentes */
  function question(q, random, comma) {
    for (let tries = 0; tries < 300; tries++) {
      const start = {};
      for (const [name, lo, hi] of q.v) start[name] = lo + Math.floor(random() * (hi - lo + 1));
      const env = environment(start, q.def);
      if (q.if && !value(q.if, env)) continue;
      const right = fill(q.a, env, comma), wrong = [];
      for (const w of q.w) { const s = fill(w, env, comma); if (s !== right && !wrong.includes(s) && wrong.length < 3) wrong.push(s); }
      if (wrong.length < 3) continue;
      return { q: fill(q.q, env, comma), right, wrong, why: fill(q.why, env, comma) };
    }
    throw new Error("pergunta sem números que sirvam: " + q.q);
  }

  /* os passos, a fórmula de cabeça, os factos e o desenho para uns valores */
  function solve(topic, values, comma) {
    const env = environment(values, topic.def);
    for (const [expr, message] of topic.check || []) if (!value(expr, env)) throw new Error(fill(message, env, comma));
    const out = { env, eq: topic.eq ? fill(`$${topic.eq}$`, env, comma).slice(1, -1) : "", steps: topic.steps.map(s => fill(s, env, comma)), facts: (topic.facts || []).map(([k, v]) => [k, fill(v, env, comma)]) };
    const d = topic.draw;
    if (d) {
      const n = e => value(e, env);
      out.draw = {
        seg: (d.seg || []).map(([x0, y0, x1, y1, colour]) => [n(x0), n(y0), n(x1), n(y1), colour || 0]),
        fn: (d.fn || []).map(expr => x => value(expr, { ...env, x })),
        pt: (d.pt || []).map(([x, y, label]) => [n(x), n(y), label ? fill(label, env, comma) : ""]),
        view: d.view.map(n),
        square: !!d.square
      };
    }
    return out;
  }
  return { value, fill, environment, question, solve, num };
})();
if (typeof module !== "undefined") module.exports = MATERIA;

/* ---------- na página ---------- */
if (typeof document !== "undefined") {
  const COLOURS = ["--coral", "--blue", "--green", "--muted"];
  const comma = () => DECT !== ".";
  const sketch = d => {
    if (!d) return null;
    const [x0, x1, y0, y1] = d.view;
    return { view: { cx: (x0 + x1) / 2, cy: (y0 + y1) / 2, span: x1 - x0, spanY: y1 - y0 }, square: d.square, noMarks: true,
      fns: d.fn.map((f, i) => ({ f, color: COLOURS[i % 4] })), points: d.pt.map(([x, y, label]) => ({ x, y, label, color: "--blue" })),
      under: api => d.seg.forEach(([a, b, c, e, colour]) => api.line(api.X(a), api.Y(b), api.X(c), api.Y(e), css(COLOURS[colour]), 2.5)) };
  };
  /* nas figuras geométricas os dois eixos têm a mesma escala (w/h é a proporção do desenho);
     nos gráficos cada eixo ajusta-se à sua janela */
  const fitted = (s, ratio = 1.6) => {
    const { view } = s;
    if (s.square) return { ...s, view: { cx: view.cx, cy: view.cy, span: Math.max(view.span, view.spanY * ratio) } };
    const k = Math.max(view.span / 1.6, view.spanY);
    return { ...s, view: { ...view, span: k * 1.6, spanY: k } };
  };
  let added = 0;
  window.materia = topic => {
    const inputs = topic.in;
    const lab = host => {
      let plot = null;
      painel(host, inputs.map(([k, label, val, min, max, step]) => [k, label, min, max, step || 1, val]), v => {
        let r;
        try { r = MATERIA.solve(topic, v, comma()); } catch (e) { if (plot) plot.cv.parentNode.hidden = true; steps.innerHTML = ""; return { facts: [["!", e.message]] }; }
        steps.innerHTML = `<ol class="steps">${r.steps.map(s => `<li>${s}</li>`).join("")}</ol>`; tex(steps);
        if (plot) {
          plot.cv.parentNode.hidden = false;
          const s = fitted(sketch(r.draw), (plot.cv.clientWidth || 520) / 320); plot.opt.free = !s.square;
          plot.home = { ...s.view }; plot.view = { ...s.view }; plot.set(s);
        }
        return { eq: r.eq, facts: r.facts };
      }, g => { if (topic.draw) plot = new Plot(g, { height: 320, label: topic.title, noDetail: !topic.draw.fn }); return g; });
      steps = host.appendChild(el(`<div class="manual"></div>`));
      host.querySelector("input[type=range]")?.dispatchEvent(new Event("input"));
    };
    let steps = document.createElement("div");
    const def = {
      id: topic.id, group: topic.group, title: topic.title, sub: topic.sub, sym: topic.sym, nograph: !topic.draw, lab, materia: topic,
      example: {
        fields: inputs.map(([k, label, val]) => [k, label, String(val)]),
        rand: () => {
          for (let tries = 0; tries < 200; tries++) {
            const v = {};
            for (const [k, , , min, max, step = 1] of inputs) v[k] = min + Math.floor(Math.random() * (Math.floor((max - min) / step) + 1)) * step;
            try { MATERIA.solve(topic, v, comma()); return Object.fromEntries(Object.entries(v).map(([k, x]) => [k, String(x)])); } catch (e) {}
          }
          return Object.fromEntries(inputs.map(([k, , val]) => [k, String(val)]));
        },
        make(v) {
          for (const [k, label, , min, max, step = 1] of inputs)
            if (v[k] < min || v[k] > max || (Number.isInteger(step) && !Number.isInteger(v[k]))) throw new Error(L(`«${label}» tem de estar entre ${min} e ${max}.`, `«${label}» must be between ${min} and ${max}.`, `«${label}» tiene que estar entre ${min} y ${max}.`));
          const r = MATERIA.solve(topic, v, comma()), s = r.draw ? fitted(sketch(r.draw)) : {};
          return { ...s, steps: r.steps };
        }
      },
      quiz: topic.quiz.map(q => () => { const x = MATERIA.question(q, Math.random, comma()); return Q(x.q, x.right, x.wrong, x.why); })
    };
    window.INTRO[topic.id] = topic.intro; window.TEORIA[topic.id] = topic.theory;
    tema({ intro: topic.intro, ...def });
    /* a matéria de base fica à frente, pela ordem em que se estuda */
    TOPICS.splice(added++, 0, TOPICS.pop());
  };
}
