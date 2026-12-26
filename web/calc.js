"use strict";
/* Calculadora gráfica: teclado matemático, resolução passo a passo e gráfico. */
const CALC_COLORS = ["--coral", "--blue", "--green"];
let calcState = { exprs: ["x² − 2x − 3"] };
try { const s = JSON.parse(localStorage.getItem("mathlearning.calc") || "null"); if (s && Array.isArray(s.exprs) && s.exprs.length) calcState.exprs = s.exprs.slice(0, 3).map(String); } catch (e) {}

/* [texto no botão, texto a inserir, recuo do cursor, descrição] */
const KEYS = [
  { title: "Números e operações", cls: "nums", keys: [["7"], ["8"], ["9"], ["÷"], ["("], [")"], ["4"], ["5"], ["6"], ["×"], ["x", "x", 0, "variável x"], ["^", "^", 0, "elevado a"], ["1"], ["2"], ["3"], ["−"], ["π", "π", 0, "pi"], ["e", "e", 0, "número e"], ["0"], [","], ["="], ["+"], ["<"], [">"]] },
  { title: "Potências, raízes e módulo", keys: [["x²", "²", 0, "ao quadrado"], ["x³", "³", 0, "ao cubo"], ["xⁿ", "^()", 1, "potência"], ["x⁻¹", "⁻¹", 0, "inverso"], ["√", "√()", 1, "raiz quadrada"], ["∛", "∛()", 1, "raiz cúbica"], ["|x|", "||", 1, "módulo"], ["a⁄b", "()/()", 4, "fração"], ["eˣ", "e^()", 1, "exponencial"], ["10ˣ", "10^()", 1, "potência de 10"], ["°", "°", 0, "graus"], ["≤"], ["≥"]] },
  { title: "Funções", keys: [["ln", "ln()", 1], ["log", "log()", 1], ["log₂", "log₂()", 1], ["sin", "sin()", 1], ["cos", "cos()", 1], ["tan", "tan()", 1], ["sin⁻¹", "sin⁻¹()", 1], ["cos⁻¹", "cos⁻¹()", 1], ["tan⁻¹", "tan⁻¹()", 1]] }
];
const CALC_EXAMPLES = [["Parábola", "x² − 2x − 3"], ["Δ negativo", "x² − 2x + 5 = 0"], ["Polinómio", "x³ − 2x² − 5x + 6"], ["Fração", "(x + 1)/(x − 2)"], ["Módulo", "|2x − 3| = 5"], ["Exponencial", "3·2^(x) − 1 = 23"], ["Logaritmo", "ln(x − 1) = 2"], ["Raiz", "√(x + 4)"], ["Trigonometria", "sin(x) = 1/2"], ["Inequação", "x² − 4 ≤ 0"], ["Conta", "(2 + 3)² × 4 − √(81)"]];

/* janela do gráfico à volta dos pontos importantes */
function calcView(fs, points) {
  const xs = points.map(p => p.x).filter(v => isFinite(v) && Math.abs(v) < 40);
  let lo = Math.min(-4, ...xs), hi = Math.max(4, ...xs);
  const cx = (lo + hi) / 2, span = Math.max(12, (hi - lo) * 1.35);
  /* também entram alguns valores da própria curva, para não ficar fora da janela quando não há pontos especiais */
  const curve = fs.flatMap(f => [0, cx - 2, cx, cx + 2].map(f)).filter(v => Math.abs(v) <= 15);
  const ys = [...points.map(p => p.y).filter(v => isFinite(v) && Math.abs(v) < 60), ...curve];
  let y0 = Math.min(-2, ...ys), y1 = Math.max(2, ...ys);
  const cy = (y0 + y1) / 2, need = Math.max(10, (y1 - y0) * 1.35);
  return { cx, span, cy, fitY: need };
}

function analyse(node) {
  const f = x => CAS.ev(node, x), S = CAS.simp(node), sections = [], points = [];
  const dom = CAS.domain(node);
  const poly = CAS.toPoly(S), rat = poly ? null : CAS.toRat(S);
  const has = names => (function walk(n) { return (n.t === "fn" && names.includes(n.n)) || [n.a, n.b].some(k => k && walk(k)); })(S);
  const expo = (function walk(n) { return (n.t === "pow" && CAS.hasX(n.b)) || [n.a, n.b].some(k => k && walk(k)); })(S);
  const kind = poly ? (poly.length <= 1 ? "constante" : poly.length === 2 ? "polinomial do 1.º grau (reta)" : poly.length === 3 ? "polinomial do 2.º grau (parábola)" : `polinomial de grau ${poly.length - 1}`)
    : rat ? "racional (quociente de polinómios)" : has(["sin", "cos", "tan"]) ? "trigonométrica" : expo ? "exponencial" : has(["ln", "log", "logb"]) ? "logarítmica" : has(["sqrt", "cbrt"]) ? "com radicais" : has(["abs"]) ? "com módulo" : "composta";
  const sym = (() => {
    let even = true, odd = true, n = 0;
    for (const x of [.37, 1.13, 2.71, 4.9, 7.3]) { const a = f(x), b = f(-x); if (isFinite(a) !== isFinite(b)) return "nem par nem ímpar"; if (!isFinite(a)) continue; n++; const tol = 1e-8 * Math.max(1, Math.abs(a)); if (Math.abs(a - b) > tol) even = false; if (Math.abs(a + b) > tol) odd = false; }
    return !n ? "nem par nem ímpar" : even ? "par (simétrica em relação ao eixo y)" : odd ? "ímpar (simétrica em relação à origem)" : "nem par nem ímpar";
  })();

  /* 1. a expressão */
  const s1 = [`Função: $f(x)=${CAS.tex(node)}$.`];
  if (CAS.tex(S) !== CAS.tex(node)) s1.push(`Simplificando: $f(x)=${CAS.tex(S)}$.`);
  if (poly && poly.length > 1 && CAS.polyTex(poly) !== CAS.tex(S)) s1.push(`Desenvolvida e ordenada: $f(x)=${CAS.polyTex(poly)}$.`);
  s1.push(`É uma função <strong>${kind}</strong>, ${sym}.`);
  sections.push(["A expressão", s1, true]);

  /* 2. domínio */
  sections.push(["Domínio", dom.conds.length ? [`Restrições: ${dom.conds.map(c => `$${c.tex}$`).join(", ")}.`, `Domínio: $D=${dom.tex}$.`] : ["Não há divisões por zero, raízes de negativos nem logaritmos de não positivos.", "Domínio: $D=\\mathbb{R}$."], true]);

  /* 3. cortes com os eixos */
  const y0 = f(0);
  const zs = CAS.solve(node, { t: "num", v: 0 });
  zs.sols.slice(0, 12).forEach(x => points.push({ x, y: 0, color: "--green" }));
  if (isFinite(y0)) points.push({ x: 0, y: y0, color: "--gold" });
  sections.push(["Zeros: resolver f(x) = 0", zs.steps, true]);
  sections.push(["Corte com o eixo y", [isFinite(y0) ? `Substituímos $x$ por 0: $f(0)=${CAS.nice(y0)}$. Ponto $(0;\\,${CAS.nice(y0)})$.` : "$x=0$ não pertence ao domínio, por isso o gráfico não corta o eixo $y$."]]);

  /* 4. assíntotas */
  const asym = [], vlines = [], hlines = [];
  if (!dom.periodic) for (const b of dom.breaks) {
    const l = f(b - 1e-7), r = f(b + 1e-7);
    const big = v => isFinite(v) && Math.abs(v) > 12, l2 = f(b - 1e-10), r2 = f(b + 1e-10);
    if (big(l) && Math.abs(l2) > Math.abs(l) * 1.2 || big(r) && Math.abs(r2) > Math.abs(r) * 1.2) { vlines.push(b); asym.push(`Assíntota vertical $x=${CAS.nice(b)}$: perto desse ponto a função cresce sem limite.`); }
    else if (isFinite(l) && isFinite(r) && Math.abs(l - r) < 1e-4 && !isFinite(f(b))) { asym.push(`Em $x=${CAS.nice(b)}$ há um <strong>buraco</strong>: a função não está definida, mas aproxima-se de $${CAS.nice(Math.round((l + r) / 2 * 1e4) / 1e4)}$.`); points.push({ x: b, y: (l + r) / 2, hollow: true, color: "--coral" }); }
  }
  const limit = s => { const a = f(s * 1e5), b = f(s * 1e6), c = f(s * 1e7); if (![a, b, c].every(isFinite)) return null; if (Math.abs(c - b) < 1e-3 && Math.abs(b - a) < 1e-2) return Math.round(c * 1e4) / 1e4; return null; };
  if (!poly) for (const [s, name] of [[1, "+\\infty"], [-1, "-\\infty"]]) {
    const L = limit(s);
    if (L !== null) { asym.push(`Quando $x\\to ${name}$, $f(x)\\to ${CAS.nice(L)}$: assíntota horizontal $y=${CAS.nice(L)}$.`); if (!hlines.includes(L)) hlines.push(L); }
  }
  /* divisão exata (ex.: (x²−1)/(x−1)) não dá assíntota, só um buraco */
  const exact = rat && rat.p.length >= rat.q.length && (() => { let r = rat.p.slice(); while (r.length >= rat.q.length) { const k = r[0] / rat.q[0]; rat.q.forEach((c, i) => r[i] -= k * c); r.shift(); } return r.every(v => Math.abs(v) < 1e-9); })();
  if (rat && !exact && rat.p.length === rat.q.length + 1) {
    const m = rat.p[0] / rat.q[0], g = x => f(x) - m * x, b = Math.round(g(1e6) * 1e3) / 1e3;
    if (isFinite(b)) { asym.push(`O numerador tem mais um grau que o denominador: assíntota oblíqua $y=${CAS.polyTex([m, b])}$.`); }
  }
  if (asym.length) sections.push(["Assíntotas e descontinuidades", asym]);

  /* 5. derivada, monotonia e extremos */
  const log = [], d = CAS.simp(CAS.tidy(CAS.derive(S, log))), df = x => CAS.ev(d, x);
  const ds = [`Derivamos $f(x)=${CAS.tex(S)}$.`];
  const used = new Set();
  log.slice(-8).forEach(r => { const key = r.name + r.from; if (used.has(key)) return; used.add(key); ds.push(`<em>${r.name}</em>, $${r.rule}$: a derivada de $${r.from}$ é $${r.to}$.`); });
  const dp = CAS.toPoly(d);
  ds.push(`<strong>$f'(x)=${dp ? CAS.polyTex(dp) : CAS.tex(d)}$</strong>`);
  const dr = dp ? null : CAS.toRat(d);
  if (dr && dr.q.length > 1) ds.push(`Desenvolvendo: $f'(x)=\\dfrac{${CAS.polyTex(dr.p)}}{${CAS.polyTex(dr.q)}}$.`);
  sections.push(["Derivada, passo a passo", ds]);

  const periodic = dom.periodic || has(["sin", "cos", "tan"]);
  const window_ = periodic ? [-10, 10] : [-60, 60];
  const scanD = g => { const p = CAS.toRat(g); if (p && p.p.length > 1) return CAS.solvePoly(p.p, []).sols; if (p) return []; return CAS.scan(x => CAS.ev(g, x), window_[0], window_[1], 12000); };
  const signTable = (g, breaks) => {
    const zeros = scanD(g).filter(x => isFinite(f(x)));
    const crit = CAS.uniq([...zeros, ...breaks]);
    const edges = [-Infinity, ...crit, Infinity];
    const rows = edges.slice(1).map((b, i) => { const a = edges[i], m = !isFinite(a) && !isFinite(b) ? .1234 : !isFinite(a) ? b - .7531 : !isFinite(b) ? a + .7531 : (a + b) / 2; const v = CAS.ev(g, m); return { a, b, s: !isFinite(f(m)) || !isFinite(v) ? null : Math.abs(v) < 1e-10 ? 0 : Math.sign(v) }; });
    return { zeros, rows };
  };
  const nb = v => v === -Infinity ? "-\\infty" : v === Infinity ? "+\\infty" : CAS.nice(v);
  const table = (rows, pos, negt, zero) => `<div class="tablewrap"><table><tr><th>Intervalo</th><th>Sinal</th><th>Função</th></tr>${rows.filter(r => r.s !== null).map(r => `<tr><td>$\\left]${nb(r.a)};\\,${nb(r.b)}\\right[$</td><td>${r.s > 0 ? "+" : r.s < 0 ? "−" : "0"}</td><td>${r.s > 0 ? pos : r.s < 0 ? negt : zero}</td></tr>`).join("")}</table></div>`;
  const corners = has(["abs"]) ? CAS.scan(x => { const v = df(x); return isFinite(v) ? 1 : 0; }, window_[0], window_[1], 12000).filter(x => isFinite(f(x))) : [];
  const mono = signTable(d, [...dom.breaks, ...corners]);
  if (poly && poly.length <= 1) sections.push(["Monotonia e extremos", ["A função é constante: não sobe nem desce."]]);
  else if (mono.rows.length <= 14) {
    const ms = [`Os candidatos a máximo ou mínimo são onde $f'(x)=0$: ${mono.zeros.length ? mono.zeros.map(x => `$${CAS.eqs(x)}$`).join(", ") : "nenhum"}.`, `Sinal de $f'$:${table(mono.rows, "crescente ↗", "decrescente ↘", "constante →")}`];
    const found = [];
    for (const x of CAS.uniq([...mono.zeros, ...corners])) {
      const a = df(x - 1e-4), b = df(x + 1e-4), y = f(x);
      if (!(a * b < 0) || !isFinite(y)) continue;
      const k = a > 0 ? "Máximo" : "Mínimo";
      found.push(`${k} local em $(${CAS.nice(x)};\\,${CAS.nice(y)})$`);
      points.push({ x, y, label: k.slice(0, 3).toLowerCase() + ".", color: "--blue" });
    }
    ms.push(found.length ? found.join("; ") + "." : "Não há máximos nem mínimos locais.");
    sections.push(["Monotonia e extremos", ms]);
  } else sections.push(["Monotonia e extremos", [`A função oscila muitas vezes. Extremos onde $f'(x)=0$, por exemplo ${mono.zeros.filter(x => Math.abs(x) < 7).slice(0, 6).map(x => `$${CAS.eqs(x)}$`).join(", ")}.`]]);

  /* 6. concavidade */
  const d2 = CAS.simp(CAS.tidy(CAS.derive(d))), d2p = CAS.toPoly(d2);
  const conc = signTable(d2, dom.breaks);
  const cs = [`Segunda derivada: $f''(x)=${d2p ? CAS.polyTex(d2p) : CAS.tex(d2)}$.`];
  if (poly && poly.length <= 2) cs.push("É nula: o gráfico é uma reta, sem concavidade.");
  else if (conc.rows.length <= 14) {
    cs.push(`Sinal de $f''$:${table(conc.rows, "concavidade para cima ∪", "concavidade para baixo ∩", "reta")}`);
    const infl = conc.zeros.filter(x => CAS.ev(d2, x - 1e-4) * CAS.ev(d2, x + 1e-4) < 0 && isFinite(f(x)));
    infl.forEach(x => points.push({ x, y: f(x), label: "infl.", color: "--muted" }));
    cs.push(infl.length ? `Pontos de inflexão: ${infl.map(x => `$(${CAS.nice(x)};\\,${CAS.nice(f(x))})$`).join(", ")}.` : "Não há pontos de inflexão.");
  } else cs.push("A concavidade muda muitas vezes (a função oscila).");
  sections.push(["Concavidade e inflexão", cs]);

  return { sections, points, vlines, hlines, d, dom };
}

function calculator() {
  main.innerHTML = `<h1>Calculadora gráfica</h1><p>Escreve uma função, uma equação, uma inequação ou uma conta. Carrega em <strong>Resolver</strong> para veres o gráfico e a resolução passo a passo.</p>
  <div class="card"><form id="cf" novalidate><div id="rows"></div>
  <div class="row"><button type="submit" class="primary">Resolver</button><button type="button" id="addf">+ Comparar outra função</button><button type="button" data-act="left" aria-label="Mover cursor para a esquerda">←</button><button type="button" data-act="right" aria-label="Mover cursor para a direita">→</button><button type="button" data-act="back" aria-label="Apagar">⌫</button><button type="button" data-act="clear">Limpar</button></div></form>
  <div id="kb">${KEYS.map(g => `<div class="kgroup ${g.cls || ""}"><h3>${g.title}</h3><div class="keys">${g.keys.map(([label, ins, back, desc]) => `<button type="button" data-ins="${(ins ?? label).replace(/</g, "&lt;")}" data-back="${back || 0}" ${desc ? `aria-label="${desc}" title="${desc}"` : ""}>${label.replace(/</g, "&lt;")}</button>`).join("")}</div></div>`).join("")}</div>
  <div class="row chips"><span>Exemplos:</span></div></div>
  <div id="out" aria-live="polite"></div>`;
  const $ = s => main.querySelector(s), rows = $("#rows"), out = $("#out");
  let active = null;
  const inputs = () => [...rows.querySelectorAll("input")];
  const save = () => { calcState.exprs = inputs().map(i => i.value); try { localStorage.setItem("mathlearning.calc", JSON.stringify(calcState)); } catch (e) {} };
  const preview = inp => {
    const box = inp.closest(".crow").querySelector(".preview");
    if (!inp.value.trim()) { box.textContent = ""; box.classList.remove("bad"); return; }
    try {
      const p = CAS.parse(inp.value), op = { "=": "=", "<": "\\lt", ">": "\\gt", "≤": "\\le", "≥": "\\ge" }[p.op];
      const t = p.kind === "eq" || p.kind === "ineq" ? `${CAS.tex(p.lhs)} ${op} ${CAS.tex(p.rhs)}` : p.kind === "fun" ? `f(x)=${CAS.tex(p.lhs)}` : CAS.tex(p.lhs);
      box.classList.remove("bad"); box.textContent = `$${t}$`; tex(box);
    } catch (e) { box.classList.add("bad"); box.textContent = e.message; }
  };
  const addRow = value => {
    const n = inputs().length;
    const row = el(`<div class="crow"><div class="cline"><i class="dot" style="background:var(${CALC_COLORS[n]})"></i><input type="text" autocomplete="off" autocapitalize="off" spellcheck="false" aria-label="Expressão ${n + 1}" placeholder="por exemplo x² − 4">${n ? `<button type="button" aria-label="Remover esta expressão">✕</button>` : ""}</div><div class="preview"></div></div>`);
    rows.appendChild(row);
    const inp = row.querySelector("input"); inp.value = value;
    inp.onfocus = () => { active = inp; }; inp.oninput = () => { preview(inp); save(); };
    const rm = row.querySelector(".cline button");
    if (rm) rm.onclick = () => { row.remove(); active = inputs()[0]; rows.querySelectorAll(".dot").forEach((d, i) => d.style.background = `var(${CALC_COLORS[i]})`); $("#addf").disabled = false; save(); run(); };
    preview(inp); $("#addf").disabled = inputs().length >= 3;
    return inp;
  };
  const type = (text, back) => {
    const i = active || inputs()[0]; const a = i.selectionStart ?? i.value.length, b = i.selectionEnd ?? a, sel = i.value.slice(a, b);
    /* com texto selecionado, a função envolve a seleção */
    const ins = sel && back ? text.slice(0, text.length - back) + sel + text.slice(text.length - back) : text;
    i.value = i.value.slice(0, a) + ins + i.value.slice(b);
    const pos = a + ins.length - (sel ? 0 : back);
    i.focus({ preventScroll: true }); i.setSelectionRange(pos, pos); preview(i); save();
  };
  /* os botões não roubam o foco ao campo, para o teclado do telemóvel não saltar */
  $("#kb").onpointerdown = e => { if (e.target.closest("button")) e.preventDefault(); };
  $("#kb").onclick = e => { const b = e.target.closest("button[data-ins]"); if (b) type(b.dataset.ins, Number(b.dataset.back)); };
  main.querySelectorAll("[data-act]").forEach(b => b.onclick = () => {
    const i = active || inputs()[0], act = b.dataset.act; let a = i.selectionStart ?? i.value.length, z = i.selectionEnd ?? a;
    if (act === "clear") { i.value = ""; a = 0; }
    else if (act === "back") { if (a === z && a) a--; i.value = i.value.slice(0, a) + i.value.slice(z); }
    else a = act === "left" ? Math.max(0, a - 1) : Math.min(i.value.length, z + 1);
    i.focus({ preventScroll: true }); i.setSelectionRange(a, a); preview(i); save();
  });
  $("#addf").onclick = () => { active = addRow(""); active.focus(); save(); };
  CALC_EXAMPLES.forEach(([name, src]) => { const b = el(`<button type="button">${name}</button>`); b.title = src; b.onclick = () => { const i = inputs()[0]; i.value = src; active = i; preview(i); show(); }; $(".chips").appendChild(b); });

  const list = (title, steps, open) => {
    const d = el(`<details class="card"><summary>${title}</summary><ol class="steps">${steps.map(s => `<li>${s}</li>`).join("")}</ol></details>`);
    d.open = !!open; out.appendChild(d); tex(d); return d;
  };
  const graph = (data, view, label) => {
    const card = el(`<div class="card"><h2>Gráfico</h2><div></div></div>`); out.appendChild(card);
    const plot = new Plot(card.lastElementChild, { cx: view.cx, cy: view.cy, span: view.span, fitY: view.fitY, height: 420, label });
    plot.set(data); return { card, plot };
  };
  const dashes = (vl, hl) => api => {
    api.ctx.setLineDash([7, 5]);
    vl.forEach(x => api.line(api.X(x), 0, api.X(x), api.h, css("--muted"), 1.4));
    hl.forEach(y => api.line(0, api.Y(y), api.w, api.Y(y), css("--muted"), 1.4));
    api.ctx.setLineDash([]);
  };
  const error = msg => { const c = el(`<div class="card"><p class="error" role="alert"></p></div>`); c.firstElementChild.textContent = msg; out.appendChild(c); };
  const answer = html => { const a = el(`<div class="card answer"><b>Resposta</b><div>${html}</div></div>`); out.appendChild(a); tex(a); };

  function run() {
    PLOTS.forEach(p => p.ro.disconnect()); PLOTS.clear(); out.innerHTML = "";
    const parsed = [];
    for (const [n, i] of inputs().entries()) {
      if (!i.value.trim()) continue;
      try { parsed.push({ ...CAS.parse(i.value), color: CALC_COLORS[n], src: i.value }); }
      catch (e) { error(`Expressão ${n + 1}: ${e.message}`); }
    }
    if (!parsed.length) { if (!out.children.length) error("Escreve uma expressão primeiro."); return; }
    try { solveAll(parsed); } catch (e) { console.error(e); error("Não consegui resolver esta expressão. Experimenta escrevê-la de outra forma."); }
  }
  function solveAll(parsed) {
    const p = parsed[0];
    if (p.kind === "expr") {
      const r = CAS.calculate(p.lhs);
      if (!isFinite(r.value)) return error("Esta conta não tem um resultado real (por exemplo, dividir por zero ou raiz de um negativo).");
      answer(`$${CAS.nice(r.value)}$${CAS.isExact(r.value) && Number.isInteger(r.value) ? "" : ` $\\;\\approx ${T(r.value, 6)}$`}`);
      list("Passo a passo", r.lines.map((l, i) => `$${i ? "=" : ""}${l}$`), true);
    } else if (p.kind === "eq" || p.kind === "ineq") {
      const r = p.kind === "eq" ? CAS.solve(p.lhs, p.rhs) : CAS.solveIneq(p.lhs, p.rhs, p.op);
      answer(r.answer);
      list("Passo a passo", r.steps, true);
      const f = x => CAS.ev(p.lhs, x), g = x => CAS.ev(p.rhs, x);
      const zeroRight = !CAS.hasX(p.rhs) && CAS.ev(p.rhs, 0) === 0;
      const pts = r.sols.filter(x => Math.abs(x) < 40).slice(0, 20).map(x => ({ x, y: g(x), color: "--green" }));
      const view = calcView([f], pts);
      const under = p.kind === "ineq" ? api => { api.ctx.fillStyle = css("--green"); api.ctx.globalAlpha = .12; r.list.forEach(s => { const a = Math.max(s.a, api.x0), b = Math.min(s.b, api.x1); if (b > a) api.ctx.fillRect(api.X(a), 0, api.X(b) - api.X(a), api.h); }); api.ctx.globalAlpha = 1; } : undefined;
      const { card } = graph({ fns: [{ f }, ...(zeroRight ? [] : [{ f: g, color: "--blue" }])], points: pts, under }, view, "Gráfico da equação");
      card.appendChild(el(`<p>${zeroRight ? "As soluções são onde a curva cruza o eixo x." : "Coral: lado esquerdo. Azul: lado direito. As soluções são onde se cruzam."}${p.kind === "ineq" ? " A verde, a zona que respeita a inequação." : ""}</p>`));
    } else {
      const a = analyse(p.lhs), funs = parsed.filter(q => q.kind === "fun");
      const fns = funs.map(q => ({ f: x => CAS.ev(q.lhs, x), color: q.color }));
      const inter = [], points = a.points.slice();
      for (let i = 0; i < funs.length; i++) for (let j = i + 1; j < funs.length; j++) {
        const r = CAS.solve(funs[i].lhs, funs[j].lhs);
        const names = `${"fgh"[i]} e ${"fgh"[j]}`;
        r.sols.slice(0, 10).forEach(x => points.push({ x, y: CAS.ev(funs[i].lhs, x), color: "--gold" }));
        inter.push([`Interseções entre ${names}`, [...r.steps, ...(r.sols.length ? [`Pontos: ${r.sols.slice(0, 10).map(x => `$(${CAS.nice(x)};\\,${CAS.nice(CAS.ev(funs[i].lhs, x))})$`).join(", ")}.`] : [])]]);
      }
      const extra = { d: false, area: null };
      const view = calcView(fns.map(q => q.f), points);
      const data = () => ({
        fns: [...fns, ...(extra.d ? [{ f: x => CAS.ev(a.d, x), color: "--gold", width: 1.8, dash: [3, 3] }] : [])], points,
        under: api => { if (extra.area) rects(fns[0].f, extra.area[0], extra.area[1], 30)(api); dashes(a.vlines, a.hlines)(api); }
      });
      const { card, plot } = graph(data(), view, "Gráfico da função");
      const tools = el(`<div><div class="row" style="margin-top:12px"><label><input type="checkbox" class="showd"> Mostrar a derivada f ′ (tracejado)</label></div>
        <div class="fields"><label>Área de a<input class="ia" value="0"></label><label>até b<input class="ib" value="2"></label><label>&nbsp;<button type="button" class="area">Calcular área</button></label></div><div class="areaout"></div></div>`);
      card.appendChild(tools);
      tools.querySelector(".showd").onchange = e => { extra.d = e.target.checked; plot.set(data()); };
      tools.querySelector(".area").onclick = () => {
        const box = tools.querySelector(".areaout"), lo = parseNum(tools.querySelector(".ia").value), hi = parseNum(tools.querySelector(".ib").value);
        extra.area = null;
        if (!isFinite(lo) || !isFinite(hi)) box.textContent = "Os limites a e b têm de ser números.";
        else {
          let bad = a.dom.breaks.some(x => x >= Math.min(lo, hi) && x <= Math.max(lo, hi));
          for (let k = 0; k <= 400; k++) { const y = fns[0].f(lo + (hi - lo) * k / 400); if (!isFinite(y)) bad = true; }
          if (bad) box.textContent = "Não calculado: a função não está definida em todo o intervalo.";
          else { const v = simpson(fns[0].f, lo, hi); extra.area = [lo, hi]; box.innerHTML = `$\\displaystyle\\int_{${CAS.nice(lo)}}^{${CAS.nice(hi)}} f(x)\\,dx\\approx ${T(v, 5)}$ (as partes abaixo do eixo contam como negativas)`; tex(box); }
        }
        plot.set(data());
      };
      a.sections.forEach(([t, s, open]) => list(funs.length > 1 ? `f: ${t}` : t, s, open));
      inter.forEach(([t, s]) => list(t, s, true));
      /* tabela de valores */
      const det = el(`<details class="card"><summary>Tabela de valores</summary><div class="fields"><label>Começa em<input class="t0" value="-5"></label><label>Passo<input class="tp" value="1"></label></div><div class="tablewrap"></div></details>`);
      out.appendChild(det);
      const fill = () => {
        const t0 = parseNum(det.querySelector(".t0").value), tp = parseNum(det.querySelector(".tp").value), box = det.querySelector(".tablewrap");
        if (!isFinite(t0) || !isFinite(tp) || !tp) { box.textContent = "Escreve um início e um passo diferente de 0."; return; }
        box.innerHTML = `<table><tr><th>x</th>${fns.map((_, i) => `<th>${"fgh"[i]}(x)</th>`).join("")}</tr>${Array.from({ length: 11 }, (_, k) => { const x = t0 + k * tp; return `<tr><td>${fmt(x)}</td>${fns.map(q => `<td>${isFinite(q.f(x)) ? fmt(q.f(x), 4) : "—"}</td>`).join("")}</tr>`; }).join("")}</table>`;
      };
      det.querySelectorAll("input").forEach(i => i.oninput = fill); fill();
      const skipped = parsed.length - funs.length;
      if (skipped) error("Para comparar, as expressões extra têm de ser funções (sem =, < ou >).");
    }
  }
  const show = () => { save(); run(); out.scrollIntoView({ behavior: "smooth", block: "start" }); };
  $("#cf").onsubmit = e => { e.preventDefault(); document.activeElement.blur(); show(); };
  calcState.exprs.forEach(addRow); active = inputs()[0];
  run();
}
