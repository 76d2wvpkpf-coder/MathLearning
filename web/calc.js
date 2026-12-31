"use strict";
/* Calcular expressão: teclado matemático, resolução passo a passo e gráfico. */
const CALC_COLORS = ["--coral", "--blue", "--green"];
let calcState = { exprs: ["x² − 2x − 3"] };
try { const s = JSON.parse(localStorage.getItem("mathlearning.calc") || "null"); if (s && Array.isArray(s.latex) && s.latex.length) { calcState.latex = s.latex.slice(0, 3).map(String); if (Array.isArray(s.src)) calcState.src = s.src.slice(0, 3); } else if (s && Array.isArray(s.exprs) && s.exprs.length) calcState.exprs = s.exprs.slice(0, 3).map(String); } catch (e) {}

/* [texto no botão, LaTeX a inserir, descrição]; #@ = o que está antes, #0 = a seleção */
const KEYS = [
  { title:  tr("Números e operações"), cls: "nums", keys: [["7"], ["8"], ["9"], ["÷", "\\div "], ["(", "("], [")", ")"], ["4"], ["5"], ["6"], ["×", "\\times "], ["x", "x",  tr("variável x")], ["^", "#@^{#?}",  tr("elevado a")], ["1"], ["2"], ["3"], ["−", "-"], ["π", "\\pi ", "pi"], ["e", "e",  tr("número e")], ["i", "i",  tr("unidade imaginária: i² = −1")], ["0"], [DEC, DECT], ["="], ["+"], ["<"], [">"]] },
  { title:  tr("Frações, potências e raízes"), keys: [["a⁄b", "\\frac{#@}{#?}",  tr("fração")], ["x²", "#@^{2}",  tr("ao quadrado")], ["x³", "#@^{3}",  tr("ao cubo")], ["xⁿ", "#@^{#?}",  tr("potência")], ["x⁻¹", "#@^{-1}",  tr("inverso")], ["√", "\\sqrt{#0}",  tr("raiz quadrada")], ["∛", "\\sqrt[3]{#0}",  tr("raiz cúbica")], ["|x|", "\\left|#0\\right|",  tr("módulo")], ["eˣ", "e^{#?}", "exponencial"], ["10ˣ", "10^{#?}",  tr("potência de 10")], ["°", "^{\\circ}",  tr("graus")], ["≤", "\\le "], ["≥", "\\ge "]] },
  { title:  tr("Funções"), keys: [["ln", "\\ln\\left(#0\\right)"], ["log", "\\log\\left(#0\\right)"], ["log₂", "\\log_{2}\\left(#0\\right)"], ["sin", "\\sin\\left(#0\\right)"], ["cos", "\\cos\\left(#0\\right)"], ["tan", "\\tan\\left(#0\\right)"], ["sin⁻¹", "\\arcsin\\left(#0\\right)"], ["cos⁻¹", "\\arccos\\left(#0\\right)"], ["tan⁻¹", "\\arctan\\left(#0\\right)"]] },
  { title:  tr("Mais trigonometria"), keys: [["cot", "\\cot\\left(#0\\right)",  tr("cotangente")], ["sec", "\\sec\\left(#0\\right)",  tr("secante")], ["cosec", "\\csc\\left(#0\\right)",  tr("cossecante")], ["sinh", "\\sinh\\left(#0\\right)",  tr("seno hiperbólico")], ["cosh", "\\cosh\\left(#0\\right)",  tr("cosseno hiperbólico")], ["tanh", "\\tanh\\left(#0\\right)",  tr("tangente hiperbólica")]] },
  { title:  tr("Cálculo"), keys: [["d⁄dx", "\\frac{d}{dx}\\left(#0\\right)",  tr("derivada")], ["∫", "\\int #0\\,dx",  tr("primitiva")], ["∫ₐᵇ", "\\int_{#?}^{#?}#?\\,dx",  tr("integral definido")], ["lim", "\\lim_{x\\to #?}\\left(#?\\right)",  tr("limite")], ["Σ", "\\sum_{n=#?}^{#?}#?",  tr("somatório")], ["n", "n",  tr("índice do somatório")], ["∞", "\\infty",  tr("infinito")]] },
  { title:  tr("Outras operações"), keys: [["n!", "#@!",  tr("fatorial")], ["Cⁿₖ", "\\binom{#?}{#?}",  tr("combinações")], ["ⁿ√", "\\sqrt[#?]{#?}",  tr("raiz de índice n")], ["logₙ", "\\log_{#?}\\left(#?\\right)",  tr("logaritmo de base n")]] }
];
const CALC_EXAMPLES = [[ tr("Parábola"), "x² − 2x − 3"], ["Δ negativo", "x² − 2x + 5 = 0"], [ tr("Polinómio"), "x³ − 2x² − 5x + 6"], [ tr("Fração"), "(x + 1)/(x − 2)"], [ tr("Módulo"), "|2x − 3| = 5"], [ tr("Exponencial"), "3·2^(x) − 1 = 23"], [ tr("Logaritmo"), "ln(x − 1) = 2"], [ tr("Raiz"), "√(x + 4)"], [ tr("Trigonometria"), "sin(x) = 1/2"], [ tr("Inequação"), "x² − 4 ≤ 0"], [ tr("Conta"), "(2 + 3)² × 4 − √(81)"], [ tr("Derivada"), null, "\\frac{d}{dx}\\left(x^{3}-3x\\right)"], [ tr("Integral"), null, "\\int_{0}^{2}x^{2}\\,dx"], [ tr("Limite"), null, "\\lim_{x\\to 0}\\left(\\frac{\\sin\\left(x\\right)}{x}\\right)"], [ tr("Somatório"), null, "\\sum_{n=1}^{5}n^{2}"], [ tr("Combinações"), null, "\\binom{5}{2}+4!"]];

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

/* vértices (parábola, V do módulo) e extremos de polinómios, para os destacar no gráfico */
function turns(node) {
  const f = x => CAS.ev(node, x);
  let xs = [];
  try {
    const S = CAS.simp(node), inner = S.t === "fn" && S.n === "abs" ? CAS.toPoly(S.a) : null;
    const poly = CAS.toPoly(S);
    if (inner && inner.length === 2) xs = [-inner[1] / inner[0]];
    else if (poly && poly.length >= 3 && poly.length <= 5) {
      const d = CAS.toPoly(CAS.simp(CAS.tidy(CAS.derive(S))));
      if (d) xs = CAS.solvePoly(d, []).sols.filter(x => (f(x - 1e-3) - f(x)) * (f(x + 1e-3) - f(x)) > 0);
    }
    const parabola = inner || (poly && poly.length === 3);
    return xs.filter(x => isFinite(f(x)) && Math.abs(x) < 40).map(x => ({ x, y: f(x), vertex: true, color: "--blue",
      label: parabola ? tr("vértice") : (f(x - 1e-3) < f(x) ? tr("Máximo") : tr("Mínimo")).slice(0, 3).toLowerCase() + "." }));
  } catch (e) { return []; }
}

function analyse(node) {
  const f = x => CAS.ev(node, x), S = CAS.simp(node), sections = [], points = [];
  const dom = CAS.domain(node);
  const poly = CAS.toPoly(S), rat = poly ? null : CAS.toRat(S);
  const has = names => (function walk(n) { return (n.t === "fn" && names.includes(n.n)) || [n.a, n.b].some(k => k && walk(k)); })(S);
  const expo = (function walk(n) { return (n.t === "pow" && CAS.hasX(n.b)) || [n.a, n.b].some(k => k && walk(k)); })(S);
  const kind = poly ? (poly.length <= 1 ?  tr("constante") : poly.length === 2 ?  tr("polinomial do 1.º grau (reta)") : poly.length === 3 ?  tr("polinomial do 2.º grau (parábola)") :  tr`polinomial de grau ${poly.length - 1}`)
    : rat ?  tr("racional (quociente de polinómios)") : has(["sin", "cos", "tan", "cot", "sec", "csc"]) ?  tr("trigonométrica") : has(["sinh", "cosh", "tanh"]) ?  tr("hiperbólica") : expo ? "exponencial" : has(["ln", "log", "logb"]) ?  tr("logarítmica") : has(["sqrt", "cbrt"]) ?  tr("com radicais") : has(["abs"]) ?  tr("com módulo") :  tr("composta");
  const sym = (() => {
    let even = true, odd = true, n = 0;
    for (const x of [.37, 1.13, 2.71, 4.9, 7.3]) { const a = f(x), b = f(-x); if (isFinite(a) !== isFinite(b)) return  tr("nem par nem ímpar"); if (!isFinite(a)) continue; n++; const tol = 1e-8 * Math.max(1, Math.abs(a)); if (Math.abs(a - b) > tol) even = false; if (Math.abs(a + b) > tol) odd = false; }
    return !n ?  tr("nem par nem ímpar") : even ?  tr("par (simétrica em relação ao eixo y)") : odd ?  tr("ímpar (simétrica em relação à origem)") :  tr("nem par nem ímpar");
  })();

  /* 1. a expressão */
  const s1 = [ tr`Função: $f(x)=${CAS.tex(node)}$.`];
  if (CAS.tex(S) !== CAS.tex(node)) s1.push(`Simplificando: $f(x)=${CAS.tex(S)}$.`);
  if (poly && poly.length > 1 && CAS.polyTex(poly) !== CAS.tex(S)) s1.push( tr`Desenvolvida e ordenada: $f(x)=${CAS.polyTex(poly)}$.`);
  s1.push( tr`É uma função <strong>${kind}</strong>, ${sym}.`);
  sections.push([ tr("A expressão"), s1, true]);

  /* 2. domínio */
  sections.push([ tr("Domínio"), dom.conds.length ? [ tr`Restrições: ${dom.conds.map(c => `$${c.tex}$`).join(", ")}.`,  tr`Domínio: $D=${dom.tex}$.`] : [ tr("Não há divisões por zero, raízes de negativos nem logaritmos de não positivos."),  tr("Domínio: $D=\\mathbb{R}$.")], true]);

  /* 3. cortes com os eixos */
  const y0 = f(0);
  const zs = CAS.solve(node, { t: "num", v: 0 });
  zs.sols.slice(0, 12).forEach(x => points.push({ x, y: 0, color: "--green" }));
  if (isFinite(y0)) points.push({ x: 0, y: y0, color: "--gold" });
  sections.push([ tr("Zeros: resolver f(x) = 0"), zs.steps, true]);
  sections.push([ tr("Corte com o eixo y"), [isFinite(y0) ?  tr`Substituímos $x$ por 0: $f(0)=${CAS.nice(y0)}$. Ponto $(0;\\,${CAS.nice(y0)})$.` :  tr("$x=0$ não pertence ao domínio, por isso o gráfico não corta o eixo $y$.")]]);

  /* 4. assíntotas */
  const asym = [], vlines = [], hlines = [];
  if (!dom.periodic) for (const b of dom.breaks) {
    const l = f(b - 1e-7), r = f(b + 1e-7);
    const big = v => isFinite(v) && Math.abs(v) > 12, l2 = f(b - 1e-10), r2 = f(b + 1e-10);
    if (big(l) && Math.abs(l2) > Math.abs(l) * 1.2 || big(r) && Math.abs(r2) > Math.abs(r) * 1.2) { vlines.push(b); asym.push( tr`Assíntota vertical $x=${CAS.nice(b)}$: perto desse ponto a função cresce sem limite.`); }
    else if (isFinite(l) && isFinite(r) && Math.abs(l - r) < 1e-4 && !isFinite(f(b))) { asym.push( tr`Em $x=${CAS.nice(b)}$ há um <strong>buraco</strong>: a função não está definida, mas aproxima-se de $${CAS.nice(Math.round((l + r) / 2 * 1e4) / 1e4)}$.`); points.push({ x: b, y: (l + r) / 2, hollow: true, color: "--coral" }); }
  }
  const limit = s => { const a = f(s * 1e5), b = f(s * 1e6), c = f(s * 1e7); if (![a, b, c].every(isFinite)) return null; if (Math.abs(c - b) < 1e-3 && Math.abs(b - a) < 1e-2) return Math.round(c * 1e4) / 1e4; return null; };
  if (!poly) for (const [s, name] of [[1, "+\\infty"], [-1, "-\\infty"]]) {
    const L = limit(s);
    if (L !== null) { asym.push( tr`Quando $x\\to ${name}$, $f(x)\\to ${CAS.nice(L)}$: assíntota horizontal $y=${CAS.nice(L)}$.`); if (!hlines.includes(L)) hlines.push(L); }
  }
  /* divisão exata (ex.: (x²−1)/(x−1)) não dá assíntota, só um buraco */
  const exact = rat && rat.p.length >= rat.q.length && (() => { let r = rat.p.slice(); while (r.length >= rat.q.length) { const k = r[0] / rat.q[0]; rat.q.forEach((c, i) => r[i] -= k * c); r.shift(); } return r.every(v => Math.abs(v) < 1e-9); })();
  if (rat && !exact && rat.p.length === rat.q.length + 1) {
    const m = rat.p[0] / rat.q[0], g = x => f(x) - m * x, b = Math.round(g(1e6) * 1e3) / 1e3;
    if (isFinite(b)) { asym.push( tr`O numerador tem mais um grau que o denominador: assíntota oblíqua $y=${CAS.polyTex([m, b])}$.`); }
  }
  if (asym.length) sections.push([ tr("Assíntotas e descontinuidades"), asym]);

  /* 5. derivada, monotonia e extremos */
  const log = [], d = CAS.simp(CAS.tidy(CAS.derive(S, log))), df = x => CAS.ev(d, x);
  const ds = [`Derivamos $f(x)=${CAS.tex(S)}$.`];
  const used = new Set();
  log.slice(-8).forEach(r => { const key = r.name + r.from; if (used.has(key)) return; used.add(key); ds.push( tr`<em>${r.name}</em>, $${r.rule}$: a derivada de $${r.from}$ é $${r.to}$.`); });
  const dp = CAS.toPoly(d);
  ds.push(`<strong>$f'(x)=${dp ? CAS.polyTex(dp) : CAS.tex(d)}$</strong>`);
  const dr = dp ? null : CAS.toRat(d);
  if (dr && dr.q.length > 1) ds.push(`Desenvolvendo: $f'(x)=\\dfrac{${CAS.polyTex(dr.p)}}{${CAS.polyTex(dr.q)}}$.`);
  sections.push([ tr("Derivada, passo a passo"), ds]);

  const periodic = dom.periodic || has(["sin", "cos", "tan", "cot", "sec", "csc"]);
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
  const table = (rows, pos, negt, zero) =>  tr`<div class="tablewrap"><table><tr><th>Intervalo</th><th>Sinal</th><th>Função</th></tr>${rows.filter(r => r.s !== null).map(r => `<tr><td>$\\left]${nb(r.a)};\\,${nb(r.b)}\\right[$</td><td>${r.s > 0 ? "+" : r.s < 0 ? "−" : "0"}</td><td>${r.s > 0 ? pos : r.s < 0 ? negt : zero}</td></tr>`).join("")}</table></div>`;
  const corners = has(["abs"]) ? CAS.scan(x => { const v = df(x); return isFinite(v) ? 1 : 0; }, window_[0], window_[1], 12000).filter(x => isFinite(f(x))) : [];
  const mono = signTable(d, [...dom.breaks, ...corners]);
  if (poly && poly.length <= 1) sections.push([ tr("Monotonia e extremos"), [ tr("A função é constante: não sobe nem desce.")]]);
  else if (mono.rows.length <= 14) {
    const ms = [ tr`Os candidatos a máximo ou mínimo são onde $f'(x)=0$: ${mono.zeros.length ? mono.zeros.map(x => `$${CAS.eqs(x)}$`).join(", ") :  tr("nenhum")}.`,  tr`Sinal de $f'$:${table(mono.rows,  tr("crescente ↗"),  tr("decrescente ↘"),  tr("constante →"))}`];
    const found = [];
    for (const x of CAS.uniq([...mono.zeros, ...corners])) {
      const a = df(x - 1e-4), b = df(x + 1e-4), y = f(x);
      if (!(a * b < 0) || !isFinite(y)) continue;
      const k = a > 0 ?  tr("Máximo") :  tr("Mínimo");
      found.push( tr`${k} local em $(${CAS.nice(x)};\\,${CAS.nice(y)})$`);
      points.push({ x, y, vertex: true, label: poly && poly.length === 3 ? tr("vértice") : k.slice(0, 3).toLowerCase() + ".", color: "--blue" });
    }
    ms.push(found.length ? found.join("; ") + "." :  tr("Não há máximos nem mínimos locais."));
    sections.push([ tr("Monotonia e extremos"), ms]);
  } else sections.push([ tr("Monotonia e extremos"), [ tr`A função oscila muitas vezes. Extremos onde $f'(x)=0$, por exemplo ${mono.zeros.filter(x => Math.abs(x) < 7).slice(0, 6).map(x => `$${CAS.eqs(x)}$`).join(", ")}.`]]);

  /* 6. concavidade */
  const d2 = CAS.simp(CAS.tidy(CAS.derive(d))), d2p = CAS.toPoly(d2);
  const conc = signTable(d2, dom.breaks);
  const cs = [ tr`Segunda derivada: $f''(x)=${d2p ? CAS.polyTex(d2p) : CAS.tex(d2)}$.`];
  if (poly && poly.length <= 2) cs.push( tr("É nula: o gráfico é uma reta, sem concavidade."));
  else if (conc.rows.length <= 14) {
    cs.push( tr`Sinal de $f''$:${table(conc.rows,  tr("concavidade para cima ∪"),  tr("concavidade para baixo ∩"),  tr("reta"))}`);
    const infl = conc.zeros.filter(x => CAS.ev(d2, x - 1e-4) * CAS.ev(d2, x + 1e-4) < 0 && isFinite(f(x)));
    infl.forEach(x => points.push({ x, y: f(x), label:  tr("infl."), color: "--muted" }));
    cs.push(infl.length ?  tr`Pontos de inflexão: ${infl.map(x => `$(${CAS.nice(x)};\\,${CAS.nice(f(x))})$`).join(", ")}.` :  tr("Não há pontos de inflexão."));
  } else cs.push( tr("A concavidade muda muitas vezes (a função oscila)."));
  sections.push([ tr("Concavidade e inflexão"), cs]);

  return { sections, points, vlines, hlines, d, dom };
}

function calculator() {
  const tool = ABAS.open(route().tab);
  if (tool) return tool();
  if (!window.MathLive) {
    main.innerHTML = `${licao(tr("Exercícios"))}<h1>${tr("Calcular expressão")}</h1>`;
    loadMathLive().then(() => { if (route().id === "laboratorio" && !route().tab) calculator(); });
    return;
  }
  main.innerHTML =  tr`${licao( tr("Exercícios"))}<h1>Calcular expressão</h1><p>Escreve uma função, uma equação, uma inequação ou uma conta. Carrega em <strong>Resolver</strong> para veres o gráfico e a resolução passo a passo.</p>
  <div class="card"><form id="cf" novalidate><div id="rows"></div>
  <div class="row"><button type="submit" class="primary">Resolver</button><button type="button" id="addf">+ Comparar outra função</button></div><div class="row arrows"><button type="button" data-act="moveToPreviousChar" aria-label="Mover o cursor para a esquerda">←</button><button type="button" data-act="moveToNextChar" aria-label="Mover o cursor para a direita">→</button><button type="button" data-act="moveUp" aria-label="Subir (numerador)">↑</button><button type="button" data-act="moveDown" aria-label="Descer (denominador)">↓</button><button type="button" data-act="deleteBackward" aria-label="Apagar">⌫</button><button type="button" data-act="clear">Limpar</button></div></form>
  <p class="hint">Escreve como no caderno: <b>/</b> ou <b>a⁄b</b> abre uma fração, <b>^</b> sobe para o expoente e <b>→</b> sai de lá.</p>
  <div id="kb">${KEYS.map(g => `<div class="kgroup ${g.cls || ""}"><h3>${g.title}</h3><div class="keys">${g.keys.map(([label, ins, desc]) => `<button type="button" data-ins="${(ins ?? label).replace(/</g, "&lt;")}" ${desc ? `aria-label="${desc}" title="${desc}"` : ""}>${label.replace(/</g, "&lt;").replace("⁻¹", "<sup>−1</sup>")}</button>`).join("")}</div></div>`).join("")}</div>
  <div class="row chips"><span>Exemplos:</span></div></div>
  <div id="out" aria-live="polite"></div>`;
  main.querySelector(".hint").textContent = L("Escreve e a caixa transforma logo: x^3, raiz(x), 1/x, sen(x), x ao quadrado… Apagar recua pela ordem em que escreveste. Num expoente ou denominador com várias partes, usa parênteses. Vê tudo no Glossário.",
    "Type and the box turns it into notation: x^3, sqrt(x), 1/x, sin(x)… Delete steps back in the order you typed. For a longer exponent or denominator, use brackets. See the Glossary.",
    "Escribe y la caja lo transforma: x^3, raiz(x), 1/x, sen(x)… Borrar retrocede en el orden en que escribiste. En un exponente o denominador largo, usa paréntesis. Mira el Glosario.");
  /* o histórico e os separadores entram fora do tr: a chave da tradução não muda */
  main.querySelector("#out").insertAdjacentHTML("afterend", `<div id="hist"></div>`);
  main.querySelector("h1").insertAdjacentHTML("afterend", ABAS.bar(""));
  ABAS.wire();
  const $ = s => main.querySelector(s), rows = $("#rows"), out = $("#out");
  let active = null;
  const fields = () => [...rows.querySelectorAll("math-field")];
  const textOf = mf => latexToText(mf.value);
  const save = () => { calcState.latex = fields().map(f => f.value); calcState.src = fields().map(f => f.typed?.source() ?? null); try { localStorage.setItem("mathlearning.calc", JSON.stringify(calcState)); } catch (e) {} drawBar(); };
  let erasing = false;
  const show = () => {
    const go = () => { erasing = false; if (!out.isConnected) return; run(); if (!out.querySelector(".error")) record(); out.scrollIntoView({ behavior: "smooth", block: "start" }); };
    save();
    if (erasing) return;
    /* a resolução anterior apaga-se com a borracha antes de começar a nova */
    if (out.children.length) { erasing = true; out.reveal?.stop(); erase(out, go); } else go();
  };
  /* o histórico: o que se resolveu sem erros, do mais recente para o mais antigo */
  const HIST = "mathlearning.historico";
  const HIST_MAX = 10;
  const history = () => { try { const h = JSON.parse(localStorage.getItem(HIST) || "[]"); const list = Array.isArray(h) ? h.filter(x => Array.isArray(x?.l)) : [];
    /* só se guardam os HIST_MAX mais recentes: os mais antigos apagam-se, mesmo os que já lá estavam */
    if (list.length > HIST_MAX) localStorage.setItem(HIST, JSON.stringify(list.slice(0, HIST_MAX)));
    return list.slice(0, HIST_MAX); } catch (e) { return []; } };
  const keepHistory = h => { try { localStorage.setItem(HIST, JSON.stringify(h)); } catch (e) {} drawHistory(); };
  const record = () => {
    const used = fields().filter(f => f.value.trim());
    if (!used.length) return;
    const entry = { l: used.map(f => f.value), s: used.map(f => f.typed.source()) };
    keepHistory([entry, ...history().filter(x => x.l.join("\n") !== entry.l.join("\n"))].slice(0, HIST_MAX));
  };
  const reuse = entry => {
    rows.querySelectorAll(".crow").forEach((r, i) => { if (i) r.remove(); });
    entry.l.forEach((latex, i) => {
      const mf = i ? addRow("") : fields()[0];
      if (entry.s?.[i]) mf.typed.set(entry.s[i]); else { mf.value = latex; mf.typed.forget(); }
    });
    $("#addf").disabled = fields().length >= 3;
    active = fields()[0]; save(); active.scrollIntoView({ behavior: "smooth", block: "center" }); show();
  };
  let histOpen = false;
  function drawHistory() {
    const box = $("#hist"), h = history();
    if (!box) return;
    box.innerHTML = "";
    if (!h.length) return;
    const card = el(`<details class="card hist"><summary></summary><ul></ul><button type="button" class="limpar"></button></details>`);
    card.open = histOpen;
    card.ontoggle = () => { histOpen = card.open; };
    card.querySelector("summary").textContent = `${L("Histórico", "History", "Historial")} (${h.length})`;
    h.forEach((entry, i) => {
      const li = el(`<li><button type="button" class="usar"></button><button type="button" class="cp"></button><button type="button" class="tirar">✕</button></li>`);
      const [use, cp, del] = li.children;
      use.textContent = entry.l.map(x => `$${x}$`).join("  ;  ");
      cp.textContent = L("Copiar", "Copy", "Copiar");
      del.setAttribute("aria-label", L("Apagar do histórico", "Remove from history", "Borrar del historial"));
      use.onclick = () => reuse(entry);
      cp.onclick = () => { COPIAR.copy(entry.l.map(COPIAR.plain).join("\n")); cp.textContent = L("Copiado ✓", "Copied ✓", "Copiado ✓"); };
      del.onclick = () => keepHistory(history().filter((_, k) => k !== i));
      card.querySelector("ul").appendChild(li);
    });
    /* dois toques, para não se perder tudo sem querer */
    const wipe = card.querySelector(".limpar"), ask = L("Limpar histórico", "Clear history", "Borrar historial");
    wipe.textContent = ask;
    wipe.onclick = () => {
      if (wipe.dataset.sure) return keepHistory([]);
      wipe.dataset.sure = "1"; wipe.textContent = L("Tocar outra vez para apagar tudo", "Tap again to clear everything", "Toca otra vez para borrar todo");
      setTimeout(() => { delete wipe.dataset.sure; wipe.textContent = ask; }, 3000);
    };
    box.appendChild(card); tex(card);
  }

  /* ---------- por baixo da caixa: o teclado, o microfone e as sugestões ---------- */
  const TK = "mathlearning.teclado";
  const touch = document.documentElement.classList.contains("tk");
  const system = () => document.documentElement.classList.contains("tk-sys");
  if (touch) { let kind = null; try { kind = localStorage.getItem(TK); } catch (e) {} document.documentElement.classList.toggle("tk-sys", kind === "sistema"); }
  /* o que a caixa tem, em texto; null quando há coisas que só se editam como fórmula */
  const written = mf => {
    if (!mf.value) return "";
    const src = mf.typed.source();
    if (src !== null) return src;
    const plain = COPIAR.plain(mf.value);
    return /[∫Σ▢\[\]]|lim|_/.test(plain) ? null : plain;
  };
  const bar = document.createElement("div");
  bar.className = "sug";
  bar.onpointerdown = e => e.preventDefault(); /* não rouba o cursor à caixa */
  let barRow = null, micText = "";
  function drawBar() {
    const mf = active && active.isConnected ? active : fields()[0];
    if (!mf?.typed) return;
    const row = mf.closest(".crow");
    if (barRow !== row) { row.appendChild(bar); barRow = row; }
    const button = (cls, text, label, click) => {
      const b = document.createElement("button");
      b.type = "button"; b.className = cls; b.textContent = text; b.onclick = click;
      if (label) b.setAttribute("aria-label", b.title = label);
      return b;
    };
    const items = [];
    if (touch) items.push(button("modo", system() ? "ƒx" : "⌨︎", system() ? L("Teclado de expressões", "Expression keyboard", "Teclado de expresiones") : (/Android/.test(navigator.userAgent) ? L("Teclado do Android", "Android keyboard", "Teclado de Android") : L("Teclado do iPhone", "iPhone keyboard", "Teclado del iPhone")), () => switchKeyboard()));
    if (VOZ.available()) items.push(button(mic ? "mic ouve" : "mic", mic ? "■" : "🎤", L("Ditar a expressão", "Dictate the expression", "Dictar la expresión"), () => dictate(mf)));
    /* fotografar a fórmula: na app do iPhone e do iPad */
    if (FOTO.available()) {
      const cam = button("cam", "📷", L("Fotografar uma fórmula", "Photograph a formula", "Fotografiar una fórmula"), () => FOTO.pick(
        (text, ms) => { micText = text; drawBar(); if (ms) setTimeout(() => { if (micText === text) { micText = ""; drawBar(); } }, ms); },
        text => { if (!mf.isConnected) return; mf.typed.set(text.toLowerCase()); sync(mf); save(); }));
      items.push(cam);
    }
    if (micText) items.push(Object.assign(document.createElement("span"), { className: "ouvido", textContent: micText }));
    else {
      const src = written(mf);
      if (src !== null) SUGERIR.list(src, history().map(h => h.s?.length === 1 ? h.s[0] : null).filter(Boolean)).forEach(o => items.push(button("s", o.label, null, () => {
        mf.typed.set(o.next); sync(mf); save();
      })));
    }
    bar.replaceChildren(...items);
  }
  let mic = false;
  function dictate(mf) {
    if (mic) return VOZ.stop();
    const before = written(mf) ?? "";
    mic = true; micText = L("A ouvir…", "Listening…", "Escuchando…");
    VOZ.start((text, said) => { if (!mf.isConnected) return; micText = `«${said}»`; mf.typed.set(before + text); sync(mf); save(); },
      problem => {
        mic = false;
        micText = problem ? L("Não foi possível usar o microfone. Vê as permissões nas Definições.", "The microphone couldn't be used. Check the permissions in Settings.", "No se pudo usar el micrófono. Revisa los permisos en Ajustes.") : "";
        drawBar();
        if (micText) setTimeout(() => { micText = ""; drawBar(); }, 4000);
      });
    drawBar();
  }
  /* no teclado do aparelho escreve-se num campo invisível por cima da caixa, que continua a mostrar a fórmula */
  const proxy = mf => mf.closest(".cline").querySelector("input.nativo");
  const sync = mf => { const i = proxy(mf); if (i) i.value = written(mf) ?? ""; };
  function addNative(mf) {
    const input = el(`<input class="nativo" data-kb="nativo" type="text" autocomplete="off" autocorrect="off" autocapitalize="none" spellcheck="false" enterkeyhint="go">`);
    input.setAttribute("aria-label", L("Expressão", "Expression", "Expresión"));
    mf.parentNode.insertBefore(input, mf.nextSibling);
    input.onfocus = () => { active = mf; mf.setAttribute("data-escreve", ""); sync(mf); input.setSelectionRange(input.value.length, input.value.length); mf.closest(".crow").classList.add("escreve"); drawBar(); };
    input.onblur = () => { mf.removeAttribute("data-escreve"); mf.closest(".crow")?.classList.remove("escreve"); };
    input.oninput = e => {
      /* o que chega de uma vez (o ditado do teclado) vem por palavras */
      if ((e.data?.length ?? 0) > 1 && /\p{L}{2,}/u.test(e.data)) input.value = VOZ.toText(input.value, document.documentElement.lang);
      mf.typed.set(input.value.toLowerCase()); save();
    };
    input.onkeydown = e => { if (e.key === "Enter") { e.preventDefault(); input.blur(); show(); } };
  }
  function switchKeyboard() {
    const to = !system();
    document.documentElement.classList.toggle("tk-sys", to);
    try { localStorage.setItem(TK, to ? "sistema" : "app"); } catch (e) {}
    const mf = active && active.isConnected ? active : fields()[0];
    document.activeElement?.blur();
    if (to) proxy(mf).focus(); else mf.focus();
    drawBar();
  }
  window.CALC_SWITCH = switchKeyboard;

  const addRow = latex => {
    const n = fields().length;
    const row = el(`<div class="crow"><div class="cline"><i class="dot" style="background:var(${CALC_COLORS[n]})"></i>${n ? `<button type="button" aria-label="Remover esta expressão">✕</button>` : ""}</div></div>`);
    const mf = mathField( tr`Expressão ${n + 1}`);
    row.firstElementChild.firstElementChild.after(mf);
    rows.appendChild(row);
    /* a escrita tem de ouvir as teclas antes dos atalhos do campo */
    mf.value = latex;
    const typed = TEXTO.box(mf, latex ? calcState.src?.[n] : "", save);
    setupMathField(mf, latex);
    if (calcState.src?.[n] && latex) typed.set(calcState.src[n]);
    mf.addEventListener("focusin", () => { active = mf; drawBar(); });
    mf.addEventListener("input", save);
    addNative(mf);
    mf.addEventListener("keydown", e => { if (e.key === "Enter") { e.preventDefault(); mf.blur(); show(); } }, { capture: true });
    const rm = row.querySelector(".cline button");
    if (rm) rm.onclick = () => { row.remove(); active = fields()[0]; rows.querySelectorAll(".dot").forEach((d, i) => d.style.background = `var(${CALC_COLORS[i]})`); $("#addf").disabled = false; save(); run(); };
    $("#addf").disabled = fields().length >= 3;
    return mf;
  };
  TIPS.keys(main);
  /* os botões não roubam o foco ao campo */
  const keep = e => { if (e.target.closest("button")) e.preventDefault(); };
  $("#kb").onpointerdown = keep; main.querySelector(".arrows").onpointerdown = keep;
  $("#kb").onclick = e => {
    const b = e.target.closest("button[data-ins]"); if (!b) return;
    const mf = active || fields()[0];
    mf.focus(); if (mf.typed.insert(b.dataset.ins)) return; if (["=", "<", ">", "\\le ", "\\ge "].includes(b.dataset.ins)) leaveGroups(mf); mf.insert(b.dataset.ins, { focus: true, selectionMode: "placeholder", format: "latex" }); save();
  };
  main.querySelectorAll("[data-act]").forEach(b => b.onclick = () => {
    const mf = active || fields()[0]; mf.focus();
    if (b.dataset.act === "clear") {
      const wipe = () => { mf.value = ""; save(); if (out.children.length) { out.reveal?.stop(); erase(out, () => { if (!out.isConnected) return; out.innerHTML = ""; PLOTS.forEach(p => p.ro.disconnect()); PLOTS.clear(); }); } };
      if (mf.value) erase(mf, wipe); else wipe();
      return;
    }
    if (!(b.dataset.act === "deleteBackward" && mf.typed.back())) mf.executeCommand(b.dataset.act);
    save();
  });
  /* copiar o que está nas caixas */
  const copyBtn = el(`<button type="button"></button>`);
  copyBtn.textContent = L("Copiar", "Copy", "Copiar");
  copyBtn.onclick = () => {
    COPIAR.copy(fields().filter(f => f.value).map(f => COPIAR.plain(f.value)).join("\n"));
    copyBtn.textContent = L("Copiado ✓", "Copied ✓", "Copiado ✓"); setTimeout(() => { copyBtn.textContent = L("Copiar", "Copy", "Copiar"); }, 1200);
  };
  $("#addf").after(copyBtn);
  drawHistory();
  $("#addf").onclick = () => { active = addRow(""); active.focus(); save(); };
  /* no computador a caixa fica logo pronta a escrever, com o cursor a piscar no fim (num ecrã tátil abriria o teclado) */
  if (!touch) setTimeout(() => { const mf = fields()[0]; if (mf?.isConnected && (document.activeElement === document.body || !document.activeElement)) { mf.focus({ preventScroll: true }); mf.position = mf.lastOffset; } }, 300);
  CALC_EXAMPLES.forEach(([name, src, latex]) => { const b = el(`<button type="button">${name}</button>`); b.title = src || name; b.onclick = () => { const mf = fields()[0]; mf.value = latex || textToLatex(src); active = mf; mf.scrollIntoView({ behavior: "smooth", block: "nearest" }); write(mf, show); }; $(".chips").appendChild(b); });

  const list = (title, steps, open) => {
    const d = el(`<details class="card"><summary>${title}</summary><ol class="steps">${steps.map(s => `<li>${s}</li>`).join("")}</ol></details>`);
    d.open = !!open; out.appendChild(d); tex(d); return d;
  };
  const graph = (data, view, label) => {
    const card = el( tr`<div class="card"><h2>Gráfico</h2><div></div></div>`); out.appendChild(card);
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
  const answer = html => { const a = el( tr`<div class="card answer"><b>Resposta</b><div>${html}</div></div>`); out.appendChild(a); tex(a); };

  function run() {
    PLOTS.forEach(p => p.ro.disconnect()); PLOTS.clear(); out.innerHTML = "";
    const parsed = [];
    const first = fields()[0];
    if (first && first.value.trim()) {
      try {
        const op = OPS.parse(first.value);
        if (op) { solveOp(op); reveal(out); return; }
      } catch (e) { error(e.message); return; }
    }
    for (const [n, mf] of fields().entries()) {
      if (!mf.value.trim()) continue;
      try { parsed.push({ ...CAS.parse(textOf(mf)), color: CALC_COLORS[n] }); }
      catch (e) { error( tr`Expressão ${n + 1}: ${e.message}`); }
    }
    if (!parsed.length) { if (!out.children.length) error( tr("Escreve uma expressão primeiro.")); return; }
    try { if (parsed.some(q => Cx.uses(q.lhs) || Cx.uses(q.rhs))) solveComplex(parsed[0]); else solveAll(parsed); } catch (e) { console.error(e); error( tr("Não consegui resolver esta expressão. Experimenta escrevê-la de outra forma.")); }
    reveal(out);
  }
  function solveOp(op) {
    const f = x => CAS.ev(op.f, x), note = text => out.lastElementChild.appendChild(el(`<p>${text}</p>`));
    const draw = (data, points, label) => { const marks = turns(op.f); return graph({ ...data, points: [...(data.points || []), ...marks] }, calcView(data.fns.map(q => q.f), [...points, ...marks]), label); };
    if (op.type === "deriv") {
      const log = [], S = CAS.simp(op.f), d = CAS.simp(CAS.tidy(CAS.derive(S, log))), dp = CAS.toPoly(d);
      const steps = [`Derivamos $f(x)=${CAS.tex(S)}$.`], used = new Set();
      log.slice(-10).forEach(r => { if (used.has(r.name + r.from)) return; used.add(r.name + r.from); steps.push( tr`<em>${r.name}</em>, $${r.rule}$: a derivada de $${r.from}$ é $${r.to}$.`); });
      const result = `$f'(x)=${dp ? CAS.polyTex(dp) : CAS.tex(d)}$`;
      list( tr("Derivada, passo a passo"), [...steps,  tr`<strong>Solução:</strong> ${result}.`], true);
      answer(result);
      draw({ fns: [{ f }, { f: x => CAS.ev(d, x), color: "--blue", dash: [6, 4] }] }, [],  tr("Função e derivada"));
      note( tr("Coral: a função. Azul tracejado: a derivada."));
    } else if (op.type === "int") {
      const r = OPS.antiderivative(op.f);
      if (!r) return error( tr("Não encontrei uma primitiva com as regras que conheço. Podes calcular um integral definido (∫ com limites): esse faz-se por aproximação."));
      const result = `$\\displaystyle\\int ${CAS.tex(op.f)}\\,dx=${CAS.tex(r.F)}+C$`;
      list( tr("Primitiva, passo a passo"), [ tr`Procuramos uma função cuja derivada seja $${CAS.tex(op.f)}$.`, ...r.rules.map(x =>  tr`Usamos a regra $${x}$.`),  tr`Conferimos: a derivada do resultado dá a função inicial. $C$ é uma constante qualquer.`,  tr`<strong>Solução:</strong> ${result}.`], true);
      answer(result);
      draw({ fns: [{ f }, { f: x => CAS.ev(r.F, x), color: "--blue" }] }, [],  tr("Função e primitiva"));
      note( tr("Coral: a função. Azul: a primitiva com C = 0."));
    } else if (op.type === "defint") {
      const { a, b } = op, lo = Math.min(a, b), hi = Math.max(a, b);
      if (!isFinite(a) || !isFinite(b)) return error( tr("Ainda não calculo integrais com limites infinitos."));
      let bad = CAS.domain(op.f).breaks.some(x => x >= lo && x <= hi && !isFinite(f(x)));
      for (let k = 0; k <= 1000; k++) if (!isFinite(f(lo + (hi - lo) * k / 1000))) bad = true;
      if (bad) return error( tr("A função não está definida em todo o intervalo, por isso não calculo este integral."));
      const r = OPS.antiderivative(op.f);
      const approx = simpson(f, a, b), head = `\\displaystyle\\int_{${CAS.nice(a)}}^{${CAS.nice(b)}} ${CAS.tex(op.f)}\\,dx`;
      let value = approx, exact = false;
      const steps = [ tr`Queremos $${head}$.`];
      if (r) {
        const Fa = CAS.ev(r.F, a), Fb = CAS.ev(r.F, b);
        if (isFinite(Fa) && isFinite(Fb) && Math.abs(Fb - Fa - approx) < 1e-4 * Math.max(1, Math.abs(approx))) {
          value = Fb - Fa; exact = true;
          steps.push(...r.rules.map(x =>  tr`Usamos a regra $${x}$.`),  tr`Uma primitiva é $F(x)=${CAS.tex(r.F)}$.`,  tr`Pela fórmula de Barrow: $F(${CAS.nice(b)})-F(${CAS.nice(a)})=${CAS.nice(Fb)}-${Fa < 0 ? `(${CAS.nice(Fa)})` : CAS.nice(Fa)}=${CAS.nice(value)}$.`);
        }
      }
      if (!exact) steps.push( tr("Não uso uma primitiva aqui: somamos muitas fatias finas por baixo da curva (regra de Simpson), o que dá um valor <strong>aproximado</strong>."));
      const result = `$${head}${exact ? `=${CAS.nice(value)}` : `\\approx ${T(value, 6)}`}$`;
      list( tr("Integral, passo a passo"), [...steps,  tr`<strong>Solução:</strong> ${result}.`], true);
      answer(result);
      const pts = [a, b].map(x => ({ x, y: f(x), color: "--green" }));
      draw({ fns: [{ f }], points: pts, under: api => rects(f, a, b, 60)(api) }, [...pts, { x: lo, y: 0 }, { x: hi, y: 0 }],  tr("Área do integral"));
      note( tr("A área sombreada é o integral; o que fica abaixo do eixo conta como negativo."));
    } else if (op.type === "lim") {
      const r = OPS.limit(op.f, op.a, op.side);
      list( tr("Limite, passo a passo"), r.steps, true);
      answer(r.answer);
      const pts = isFinite(op.a) && r.value !== null && isFinite(r.value) ? [{ x: op.a, y: r.value, hollow: !isFinite(f(op.a)), color: "--green" }] : [];
      draw({ fns: [{ f }], points: pts }, isFinite(op.a) ? [{ x: op.a, y: pts[0]?.y ?? 0 }] : [],  tr("Gráfico da função do limite"));
    } else {
      const r = OPS.sum(op.f, op.a, op.b, op.v);
      list( tr("Somatório, passo a passo"), r.steps, true);
      answer(r.answer);
    }
  }
  /* o resultado no plano complexo: cada número é uma seta a partir da origem */
  function plane(zs) {
    const shown = zs.filter(z => Cx.finite(z) && Cx.abs(z) < 60);
    if (!shown.length) return;
    const card = el(`<div class="card"><p>${tr("No plano complexo: a parte real na horizontal, a imaginária na vertical.")}</p><div></div></div>`); out.appendChild(card);
    const size = Math.max(3, ...shown.map(z => Math.max(Math.abs(z.re), Math.abs(z.im))));
    const plot = new Plot(card.lastElementChild, { span: size * 3, fitY: size * 2.6, height: 340, label: tr("Plano complexo") });
    plot.set({ fns: [], points: shown.map(z => ({ x: z.re, y: z.im, color: "--coral" })), under: api => shown.forEach(z => api.line(api.X(0), api.Y(0), api.X(z.re), api.Y(z.im), css("--blue"), 2.4)) });
  }
  function solveComplex(p) {
    if (p.kind === "fun") return error(tr("Com i não há gráfico de uma função: escreve uma conta ou uma equação."));
    if (p.kind === "ineq") return error(tr("Os números complexos não se ordenam, por isso não há inequações com i."));
    if (p.kind === "expr") {
      const z = Cx.ev(p.lhs);
      if (!Cx.finite(z)) return error(tr("Esta conta não tem resultado (por exemplo, dividir por zero)."));
      list(tr("Passo a passo"), Cx.steps(p.lhs).map((l, i) => `$${i ? "=" : ""}${l}$`), true);
      const r = Cx.abs(z), more = r > 1e-12 ? `<br>${tr("Módulo")}: $${CAS.nice(Cx.clean(r))}$ · ${tr("argumento")}: $${T(Cx.arg(z) * 180 / Math.PI, 4)}^{\\circ}$ · ${tr("conjugado")}: $${Cx.tex(Cx.c(z.re, -z.im))}$` : "";
      answer(`$${Cx.tex(z)}$${more}`);
      return plane([z]);
    }
    const r = Cx.solve(p.lhs, p.rhs);
    if (!r) return error(tr("Com i só resolvo equações até ao 2.º grau em x."));
    list(tr("Passo a passo"), r.steps, true);
    if (r.sols.length) answer(r.sols.map((z, i) => `$x${r.sols.length > 1 ? `_${i + 1}` : ""} = ${Cx.tex(z)}$`).join(", &nbsp; "));
    plane(r.sols);
  }
  function solveAll(parsed) {
    const p = parsed[0];
    if (p.kind === "expr") {
      const r = CAS.calculate(p.lhs);
      if (!isFinite(r.value)) { let z; try { z = Cx.ev(p.lhs); } catch (e) {} if (z && Cx.finite(z)) return solveComplex(p); }
      if (!isFinite(r.value)) return error( tr("Esta conta não tem um resultado real (por exemplo, dividir por zero ou raiz de um negativo)."));
      list( tr("Passo a passo"), r.lines.map((l, i) => `$${i ? "=" : ""}${l}$`), true);
      answer(`$${CAS.nice(r.value)}$${CAS.isExact(r.value) && Number.isInteger(r.value) ? "" : ` $\\;\\approx ${T(r.value, 6)}$`}`);
    } else if (p.kind === "eq" || p.kind === "ineq") {
      const r = p.kind === "eq" ? CAS.solve(p.lhs, p.rhs) : CAS.solveIneq(p.lhs, p.rhs, p.op);
      list( tr("Passo a passo"), r.steps, true);
      answer(r.answer);
      const f = x => CAS.ev(p.lhs, x), g = x => CAS.ev(p.rhs, x);
      const zeroRight = !CAS.hasX(p.rhs) && CAS.ev(p.rhs, 0) === 0;
      const pts = r.sols.filter(x => Math.abs(x) < 40).slice(0, 20).map(x => ({ x, y: g(x), color: "--green" }));
      pts.push(...turns(p.lhs));
      const view = calcView([f], pts);
      const under = p.kind === "ineq" ? api => { api.ctx.fillStyle = css("--green"); api.ctx.globalAlpha = .12; r.list.forEach(s => { const a = Math.max(s.a, api.x0), b = Math.min(s.b, api.x1); if (b > a) api.ctx.fillRect(api.X(a), 0, api.X(b) - api.X(a), api.h); }); api.ctx.globalAlpha = 1; } : undefined;
      const { card } = graph({ fns: [{ f }, ...(zeroRight ? [] : [{ f: g, color: "--blue" }])], points: pts, under }, view,  tr("Gráfico da equação"));
      card.appendChild(el(`<p>${zeroRight ? (r.sols.length || p.kind === "ineq" ? tr("As soluções são onde a curva cruza o eixo x.") : tr("A curva não cruza o eixo x: não há soluções reais.")) :  tr("Coral: lado esquerdo. Azul: lado direito. As soluções são onde se cruzam.")}${p.kind === "ineq" ?  tr(" A verde, a zona que respeita a inequação.") : ""}</p>`));
    } else {
      if (/"comb"|"fact"/.test(JSON.stringify(p.lhs))) return error( tr("Os fatoriais e as combinações só existem em números inteiros: usa-os em contas ou no somatório, sem x."));
      const a = analyse(p.lhs), funs = parsed.filter(q => q.kind === "fun");
      const fns = funs.map(q => ({ f: x => CAS.ev(q.lhs, x), color: q.color }));
      const inter = [], points = a.points.slice();
      for (let i = 0; i < funs.length; i++) for (let j = i + 1; j < funs.length; j++) {
        const r = CAS.solve(funs[i].lhs, funs[j].lhs);
        const names = `${"fgh"[i]} e ${"fgh"[j]}`;
        r.sols.slice(0, 10).forEach(x => points.push({ x, y: CAS.ev(funs[i].lhs, x), color: "--gold" }));
        inter.push([ tr`Interseções entre ${names}`, [...r.steps, ...(r.sols.length ? [ tr`Pontos: ${r.sols.slice(0, 10).map(x => `$(${CAS.nice(x)};\\,${CAS.nice(CAS.ev(funs[i].lhs, x))})$`).join(", ")}.`] : [])]]);
      }
      const extra = { d: false, area: null };
      const view = calcView(fns.map(q => q.f), points);
      const data = () => ({
        fns: [...fns, ...(extra.d ? [{ f: x => CAS.ev(a.d, x), color: "--gold", width: 1.8, dash: [3, 3] }] : [])], points,
        under: api => { if (extra.area) rects(fns[0].f, extra.area[0], extra.area[1], 30)(api); dashes(a.vlines, a.hlines)(api); }
      });
      const { card, plot } = graph(data(), view,  tr("Gráfico da função"));
      const tools = el( tr`<div><div class="row" style="margin-top:12px"><label><input type="checkbox" class="showd"> Mostrar a derivada f ′ (tracejado)</label></div>
        <div class="fields"><label>Área de a<input class="ia" value="0"></label><label>até b<input class="ib" value="2"></label><label>&nbsp;<button type="button" class="area">Calcular área</button></label></div><div class="areaout"></div></div>`);
      card.appendChild(tools);
      tools.querySelector(".showd").onchange = e => { extra.d = e.target.checked; plot.set(data()); };
      tools.querySelector(".area").onclick = () => {
        const box = tools.querySelector(".areaout"), lo = parseNum(tools.querySelector(".ia").value), hi = parseNum(tools.querySelector(".ib").value);
        extra.area = null;
        if (!isFinite(lo) || !isFinite(hi)) box.textContent =  tr("Os limites a e b têm de ser números.");
        else {
          let bad = a.dom.breaks.some(x => x >= Math.min(lo, hi) && x <= Math.max(lo, hi));
          for (let k = 0; k <= 400; k++) { const y = fns[0].f(lo + (hi - lo) * k / 400); if (!isFinite(y)) bad = true; }
          if (bad) box.textContent =  tr("Não calculado: a função não está definida em todo o intervalo.");
          else { const v = simpson(fns[0].f, lo, hi); extra.area = [lo, hi]; box.innerHTML =  tr`$\\displaystyle\\int_{${CAS.nice(lo)}}^{${CAS.nice(hi)}} f(x)\\,dx\\approx ${T(v, 5)}$ (as partes abaixo do eixo contam como negativas)`; tex(box); }
        }
        plot.set(data());
      };
      a.sections.forEach(([t, s, open]) => list(funs.length > 1 ? `f: ${t}` : t, s, open));
      inter.forEach(([t, s]) => list(t, s, true));
      /* tabela de valores */
      const det = el( tr`<details class="card"><summary>Tabela de valores</summary><div class="fields"><label>Começa em<input class="t0" value="-5"></label><label>Passo<input class="tp" value="1"></label></div><div class="tablewrap"></div></details>`);
      out.appendChild(det);
      const fill = () => {
        const t0 = parseNum(det.querySelector(".t0").value), tp = parseNum(det.querySelector(".tp").value), box = det.querySelector(".tablewrap");
        if (!isFinite(t0) || !isFinite(tp) || !tp) { box.textContent =  tr("Escreve um início e um passo diferente de 0."); return; }
        box.innerHTML = `<table><tr><th>x</th>${fns.map((_, i) => `<th>${"fgh"[i]}(x)</th>`).join("")}</tr>${Array.from({ length: 11 }, (_, k) => { const x = t0 + k * tp; return `<tr><td>${fmt(x)}</td>${fns.map(q => `<td>${isFinite(q.f(x)) ? fmt(q.f(x), 4) : "—"}</td>`).join("")}</tr>`; }).join("")}</table>`;
      };
      det.querySelectorAll("input").forEach(i => i.oninput = fill); fill();
      const skipped = parsed.length - funs.length;
      if (skipped) error( tr("Para comparar, as expressões extra têm de ser funções (sem =, < ou >)."));
    }
  }
  $("#cf").onsubmit = e => { e.preventDefault(); document.activeElement.blur(); show(); };
  (calcState.latex || calcState.exprs.map(textToLatex)).forEach(addRow); active = fields()[0]; drawBar();
  /* um exemplo escolhido no glossário */
  if (TEXTO.pending) { active.typed.set(TEXTO.pending); TEXTO.pending = null; }
  run();
}
