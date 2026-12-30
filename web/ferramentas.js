"use strict";
/* ===== Separadores de «Calcular expressão»: polinómios, matrizes e vetores, com contas exatas ===== */
const ABAS = (() => {
  /* frações exatas */
  const g = (a, b) => { a = a < 0n ? -a : a; b = b < 0n ? -b : b; while (b) [a, b] = [b, a % b]; return a || 1n; };
  const F = (n, d = 1n) => { if (d < 0n) { n = -n; d = -d; } const k = g(n, d); return { n: n / k, d: d / k }; };
  const Z = F(0n), ONE = F(1n);
  const add = (a, b) => F(a.n * b.d + b.n * a.d, a.d * b.d), neg = a => F(-a.n, a.d), sub = (a, b) => add(a, neg(b));
  const mul = (a, b) => F(a.n * b.n, a.d * b.d), div = (a, b) => F(a.n * b.d, a.d * b.n);
  const zero = a => a.n === 0n, num = a => Number(a.n) / Number(a.d), eq = (a, b) => a.n === b.n && a.d === b.d;
  const tx = a => a.d === 1n ? String(a.n) : `${a.n < 0n ? "-" : ""}\\tfrac{${a.n < 0n ? -a.n : a.n}}{${a.d}}`;
  const par = a => a.n < 0n ? `(${tx(a)})` : tx(a);
  function read(s) {
    s = String(s).trim().replace(/−/g, "-").replace(/,/g, ".");
    const [p, q, more] = s.split("/");
    const one = t => { const m = /^\s*(-?)(\d{0,12})(?:\.(\d{0,9}))?\s*$/.exec(t || ""); if (!m || !(m[2] + (m[3] || ""))) return null; const d = 10n ** BigInt((m[3] || "").length); return F(BigInt(m[1] + (m[2] || "0") + (m[3] || "")), d); };
    const a = one(p), b = q === undefined ? ONE : one(q);
    if (more !== undefined || !a || !b || zero(b)) throw new Error(tr`«${s || "?"}» não é um número: usa 3, −2, 0,5 ou 1/2.`);
    return div(a, b);
  }
  /* de um número calculado pelo leitor de expressões para a fração que ele representa */
  function fromNumber(v) {
    let x = v, a = Math.floor(x), h = [a, 1], k = [1, 0];
    for (let i = 0; i < 30 && Math.abs(h[0] / k[0] - v) > 1e-11 * Math.max(1, Math.abs(v)); i++) { x = 1 / (x - a); a = Math.floor(x); h = [a * h[0] + h[1], h[0]]; k = [a * k[0] + k[1], k[0]]; }
    return F(BigInt(h[0]), BigInt(k[0]));
  }

  /* ---------- polinómios: coeficientes do grau maior para o menor ---------- */
  const trim = p => { let i = 0; while (i < p.length - 1 && zero(p[i])) i++; return p.slice(i); };
  const padd = (a, b, s = 1) => { const n = Math.max(a.length, b.length), at = (p, i) => p[i - (n - p.length)] || Z; return trim(Array.from({ length: n }, (_, i) => s > 0 ? add(at(a, i), at(b, i)) : sub(at(a, i), at(b, i)))); };
  const pmul = (a, b) => { const r = Array.from({ length: a.length + b.length - 1 }, () => Z); a.forEach((x, i) => b.forEach((y, j) => { r[i + j] = add(r[i + j], mul(x, y)); })); return trim(r); };
  function ptex(p) {
    const n = p.length - 1; let out = "";
    p.forEach((c, i) => {
      if (zero(c)) return;
      const e = n - i, a = c.n < 0n ? neg(c) : c, v = e === 0 ? "" : e === 1 ? "x" : `x^{${e}}`;
      out += (out ? (c.n < 0n ? " - " : " + ") : c.n < 0n ? "-" : "") + (e && eq(a, ONE) ? "" : tx(a)) + v;
    });
    return out || "0";
  }
  const peval = (p, a) => p.reduce((s, c) => add(mul(s, a), c), Z);
  const horner = (p, a) => { const out = []; p.forEach((c, i) => out.push(i ? add(c, mul(out[i - 1], a)) : c)); return out; };
  /* o quadro de Ruffini */
  function ruffini(p, a) {
    const r = horner(p, a);
    return `$\\begin{array}{c|${"c".repeat(p.length)}} & ${p.map(tx).join(" & ")} \\\\ ${tx(a)} & & ${p.slice(1).map((_, i) => tx(mul(r[i], a))).join(" & ")} \\\\ \\hline & ${r.map(tx).join(" & ")} \\end{array}$`;
  }
  function pdivide(a, b) {
    if (b.every(zero)) throw new Error(tr("Não se pode dividir pelo polinómio zero."));
    let rest = a.slice(); const q = [], steps = [];
    while (rest.length >= b.length && !rest.every(zero)) {
      const c = div(rest[0], b[0]), e = rest.length - b.length, mono = [c, ...Array(e).fill(Z)], take = pmul(mono, b);
      let next = padd(rest, take, -1);
      steps.push(tr`Termo do quociente: $${ptex(mono)}$. Subtrai-se $${ptex(take)}$ e fica $${ptex(next)}$.`);
      q.push(mono); if (next.length >= rest.length) next = next.slice(1); rest = trim(next.length ? next : [Z]);
      if (rest.length === 1 && zero(rest[0])) break;
    }
    return { q: q.reduce((s, m) => padd(s, m), [Z]), r: rest, steps };
  }
  const divisors = n => { n = Math.abs(Number(n)); const out = []; for (let k = 1; k * k <= n; k++) if (n % k === 0) out.push(k, n / k); return out; };
  /* primeiro as raízes racionais (Ruffini), depois a fórmula do 2.º grau, e só no fim valores aproximados */
  function factor(p) {
    const steps = [], roots = [], factors = [];
    let cur = p.slice();
    while (cur.length > 1 && zero(cur[cur.length - 1])) { cur = cur.slice(0, -1); roots.push(Z); factors.push("x"); steps.push(tr("Não há termo independente: $x = 0$ é raiz e põe-se $x$ em evidência.")); }
    search: while (cur.length > 2) {
      const l = cur.reduce((m, c) => m / g(m, c.d) * c.d, 1n), ints = cur.map(c => c.n * (l / c.d));
      if (Number(ints[0]) > 1e7 || Number(ints[ints.length - 1]) > 1e7) break;
      for (const u of divisors(ints[ints.length - 1])) for (const v of divisors(ints[0])) for (const s of [1, -1]) {
        const a = F(BigInt(s * u), BigInt(v));
        if (!zero(peval(cur, a))) continue;
        steps.push(tr`$x = ${tx(a)}$ é raiz. Divide-se por Ruffini:` + " " + ruffini(cur, a));
        roots.push(a); factors.push(`\\left(x ${a.n < 0n ? "+" : "-"} ${tx(a.n < 0n ? neg(a) : a)}\\right)`);
        cur = horner(cur, a).slice(0, -1);
        continue search;
      }
      break;
    }
    const extra = []; let lead = cur[0];
    if (cur.length === 2) { const a = div(neg(cur[1]), cur[0]); roots.push(a); factors.push(`\\left(x ${a.n < 0n ? "+" : "-"} ${tx(a.n < 0n ? neg(a) : a)}\\right)`); }
    else if (cur.length === 3) {
      const [a, b, c] = cur.map(num), D = b * b - 4 * a * c, mid = -b / (2 * a), h = Math.sqrt(Math.abs(D)) / (2 * Math.abs(a));
      steps.push(tr`Fórmula resolvente em $${ptex(cur)}$: $\\Delta = ${CAS.nice(D)}$.`);
      if (D >= 0) extra.push(Cx.c(mid + h), Cx.c(mid - h)); else extra.push(Cx.c(mid, h), Cx.c(mid, -h));
      factors.push(`\\left(${ptex(cur.map(k => div(k, lead)))}\\right)`);
    } else if (cur.length > 3) {
      /* método de Durand-Kerner: todas as raízes ao mesmo tempo */
      const c = cur.map(k => num(div(k, lead))), n = c.length - 1;
      let z = Array.from({ length: n }, (_, k) => Cx.ev({ t: "pow", a: { t: "z", z: Cx.c(.4, .9) }, b: { t: "num", v: k + 1 } }));
      const sub_ = (a, b) => Cx.c(a.re - b.re, a.im - b.im), m = (a, b) => Cx.c(a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re);
      for (let it = 0; it < 300; it++) z = z.map((w, i) => {
        const val = c.reduce((s, k) => Cx.c(m(s, w).re + k, m(s, w).im), Cx.c(0));
        let den = Cx.c(1); z.forEach((o, j) => { if (j !== i) den = m(den, sub_(w, o)); });
        const d = den.re * den.re + den.im * den.im || 1e-30;
        return sub_(w, Cx.c((val.re * den.re + val.im * den.im) / d, (val.im * den.re - val.re * den.im) / d));
      });
      extra.push(...z.map(w => Cx.c(w.re, Math.abs(w.im) < 1e-7 ? 0 : w.im)));
      steps.push(tr("O que sobra não tem raízes racionais: as restantes são calculadas por aproximação."));
      factors.push(`\\left(${ptex(cur.map(k => div(k, lead)))}\\right)`);
    }
    const coef = eq(lead, ONE) ? "" : eq(lead, neg(ONE)) ? "-" : tx(lead);
    const times = factors.filter(f => f === "x").length;
    if (times > 1) { factors.splice(factors.indexOf("x"), times, `x^{${times}}`); }
    return { steps, roots, extra, factored: coef + (factors.join("") || (coef ? "" : "1")) };
  }

  /* ---------- matrizes ---------- */
  const mtex = (M, bar = 0) => bar ? `\\left(\\begin{array}{${"c".repeat(M[0].length - bar)}|${"c".repeat(bar)}} ${M.map(r => r.map(tx).join(" & ")).join(" \\\\ ")} \\end{array}\\right)` : `\\begin{pmatrix} ${M.map(r => r.map(tx).join(" & ")).join(" \\\\ ")} \\end{pmatrix}`;
  const mmul = (A, B) => A.map(r => B[0].map((_, j) => r.reduce((s, v, k) => add(s, mul(v, B[k][j])), Z)));
  const transpose = A => A[0].map((_, j) => A.map(r => r[j]));
  /* eliminação de Gauss-Jordan sobre as primeiras «cols» colunas, com cada operação escrita */
  function reduceRows(M, cols, bar) {
    M = M.map(r => r.slice());
    const steps = [], pivots = [];
    let row = 0;
    for (let c = 0; c < cols && row < M.length; c++) {
      const p = M.findIndex((r, i) => i >= row && !zero(r[c]));
      if (p < 0) continue;
      if (p !== row) { [M[p], M[row]] = [M[row], M[p]]; steps.push(`$L_{${row + 1}} \\leftrightarrow L_{${p + 1}}: \\quad ${mtex(M, bar)}$`); }
      const inv = div(ONE, M[row][c]);
      if (!eq(inv, ONE)) { M[row] = M[row].map(v => mul(v, inv)); steps.push(`$L_{${row + 1}} \\leftarrow ${tx(inv)}\\, L_{${row + 1}}: \\quad ${mtex(M, bar)}$`); }
      M.forEach((r, i) => {
        if (i === row || zero(r[c])) return;
        const k = r[c]; M[i] = r.map((v, j) => sub(v, mul(k, M[row][j])));
        steps.push(`$L_{${i + 1}} \\leftarrow L_{${i + 1}} ${k.n < 0n ? "+" : "-"} ${tx(k.n < 0n ? neg(k) : k)}\\, L_{${row + 1}}: \\quad ${mtex(M, bar)}$`);
      });
      pivots.push(c); row++;
    }
    return { M, steps, pivots };
  }
  function determinant(A) {
    const M = A.map(r => r.slice()), n = M.length, steps = [];
    if (n === 1) return { value: M[0][0], steps };
    if (n === 2) { const [[a, b], [c, d]] = M, v = sub(mul(a, d), mul(b, c)); steps.push(`$\\det A = ${par(a)}\\cdot${par(d)} - ${par(b)}\\cdot${par(c)} = ${tx(v)}$`); return { value: v, steps }; }
    let v = ONE;
    steps.push(tr("Põe-se a matriz em triângulo; o determinante é o produto da diagonal (cada troca de linhas muda o sinal)."));
    for (let c = 0; c < n; c++) {
      const p = M.findIndex((r, i) => i >= c && !zero(r[c]));
      if (p < 0) { steps.push(tr("Há uma coluna sem pivô: o determinante é zero.")); return { value: Z, steps }; }
      if (p !== c) { [M[p], M[c]] = [M[c], M[p]]; v = neg(v); steps.push(`$L_{${c + 1}} \\leftrightarrow L_{${p + 1}}: \\quad ${mtex(M)}$`); }
      for (let i = c + 1; i < n; i++) if (!zero(M[i][c])) {
        const k = div(M[i][c], M[c][c]); M[i] = M[i].map((x, j) => sub(x, mul(k, M[c][j])));
        steps.push(`$L_{${i + 1}} \\leftarrow L_{${i + 1}} ${k.n < 0n ? "+" : "-"} ${tx(k.n < 0n ? neg(k) : k)}\\, L_{${c + 1}}: \\quad ${mtex(M)}$`);
      }
      v = mul(v, M[c][c]);
    }
    steps.push(`$\\det A = ${v.n < 0n || !zero(v) ? "" : ""}${tx(v)}$`);
    return { value: v, steps };
  }
  function solveSystem(A, b) {
    const n = A[0].length, red = reduceRows(A.map((r, i) => [...r, b[i]]), n, 1), M = red.M, names = ["x", "y", "z", "w", "t"];
    if (M.some(r => r.slice(0, n).every(zero) && !zero(r[n]))) return { steps: red.steps, answer: tr("Sistema impossível: não tem solução.") };
    const free = names.slice(0, n).map((_, j) => j).filter(j => !red.pivots.includes(j));
    const sol = names.slice(0, n).map((v, j) => {
      const i = red.pivots.indexOf(j);
      if (i < 0) return null;
      let s = zero(M[i][n]) ? "" : tx(M[i][n]);
      free.forEach(f => { const k = neg(M[i][f]); if (zero(k)) return; const a = k.n < 0n ? neg(k) : k; s += `${k.n < 0n ? "-" : s ? "+" : ""}${eq(a, ONE) ? "" : tx(a)}${names[f]}`; });
      return `$${v} = ${s || "0"}$`;
    }).filter(Boolean);
    const extra = free.length ? "<br>" + tr`Indeterminado: ${free.map(f => `$${names[f]}$`).join(", ")} pode ser qualquer número.` : "";
    return { steps: red.steps, answer: sol.join(", &nbsp; ") + extra };
  }

  /* ---------- ecrãs ---------- */
  const TABS = [["", tr("Expressão")], ["polinomios", tr("Polinómios")], ["matrizes", tr("Matrizes")], ["vetores", tr("Vetores")], ["glossario", L("Glossário", "Glossary", "Glosario")]];
  const bar = tab => `<div class="tabs ctabs" role="tablist">${TABS.map(([k, l]) => `<button type="button" role="tab" aria-selected="${k === (tab || "")}" data-c="${k}">${l}</button>`).join("")}</div>`;
  const wire = () => main.querySelectorAll("[data-c]").forEach(b => b.onclick = () => { location.hash = b.dataset.c ? `laboratorio-${b.dataset.c}` : "laboratorio"; });
  const store = key => { try { return JSON.parse(localStorage.getItem("mathlearning." + key)) || {}; } catch (e) { return {}; } };
  const keep = (key, v) => { try { localStorage.setItem("mathlearning." + key, JSON.stringify(v)); } catch (e) {} };

  function frame(tab, intro, body) {
    main.innerHTML = `${licao(tr("Exercícios"))}<h1>${tr("Calcular expressão")}</h1>${bar(tab)}<div class="card"><p>${intro}</p>${body}<p class="error" role="alert"></p></div><div id="out" aria-live="polite"></div>`;
    wire();
    const out = main.querySelector("#out"), err = main.querySelector(".error");
    const show = (title, steps) => { if (!steps.length) return; const d = el(`<details class="card" open><summary>${title}</summary><ol class="steps">${steps.map(s => `<li>${s}</li>`).join("")}</ol></details>`); out.appendChild(d); tex(d); };
    const answer = html => { const a = el(`<div class="card answer"><b>${tr("Resposta")}</b><div>${html}</div></div>`); out.appendChild(a); tex(a); };
    const run = fn => {
      out.reveal?.stop(); PLOTS.forEach(p => p.ro.disconnect()); PLOTS.clear(); out.innerHTML = ""; err.textContent = "";
      try { fn({ out, show, answer }); reveal(out); } catch (e) { if (e instanceof RangeError) console.error(e); err.textContent = e.message; }
    };
    return { run };
  }
  const ops = list => `<div class="row ops">${list.map(([k, label, tip]) => `<button type="button" data-op="${k}" title="${tip}" aria-label="${tip}">${label}</button>`).join("")}</div>`;
  const onOp = fn => main.querySelectorAll("[data-op]").forEach(b => b.onclick = () => fn(b.dataset.op));

  function polynomials() {
    const s = { p: "x³ − 2x² − 5x + 6", q: "x − 1", a: "2", ...store("pol") };
    const { run } = frame("polinomios", tr("Escreve polinómios em x (usa ^ para as potências, por exemplo x^3 − 2x + 1) e escolhe a operação."),
      `<div class="fields"><label>P(x)<input class="wide" id="pp" data-kb="poli"></label><label>Q(x)<input class="wide" id="pq" data-kb="poli"></label><label>a<input id="pa"></label></div>` +
      ops([["sum", "P + Q", tr("somar")], ["dif", "P − Q", tr("subtrair")], ["mul", "P × Q", tr("multiplicar")], ["div", "P ÷ Q", tr("dividir: quociente e resto")], ["roots", tr("Raízes e fatores"), tr("raízes e fatorização")], ["val", "P(a)", tr("valor no ponto a (Ruffini)")], ["der", "P′(x)", tr("derivada")]]));
    const f = id => main.querySelector(id);
    for (const [k, id] of [["p", "#pp"], ["q", "#pq"], ["a", "#pa"]]) { f(id).value = s[k]; f(id).oninput = () => { s[k] = f(id).value; keep("pol", s); }; }
    const poly = (id, name) => {
      const node = CAS.parse(f(id).value), c = node.kind === "fun" || node.kind === "expr" ? CAS.toPoly(CAS.simp(node.lhs)) : null;
      if (!c || c.length > 13 || c.some(v => !isFinite(v) || Math.abs(v) > 1e9)) throw new Error(tr`${name} tem de ser um polinómio em x (até ao grau 12).`);
      return trim(c.map(fromNumber));
    };
    onOp(op => run(({ out, show, answer }) => {
      const P = poly("#pp", "P(x)");
      const graph = (p, points) => {
        const card = el(`<div class="card"><div></div></div>`); out.appendChild(card);
        const fn = x => p.reduce((v, c) => v * x + num(c), 0), view = calcView([fn], points);
        new Plot(card.firstElementChild, { cx: view.cx, cy: view.cy, span: view.span, fitY: view.fitY, height: 380 }).set({ fns: [{ f: fn }], points });
      };
      if (op === "val") {
        const a = read(f("#pa").value), v = peval(P, a);
        show(tr("Passo a passo"), [`$P(x) = ${ptex(P)}$`, ruffini(P, a), tr`O último número do quadro é $P(${tx(a)})$.`]);
        answer(`$P(${tx(a)}) = ${tx(v)}$`); graph(P, [{ x: num(a), y: num(v), color: "--green" }]);
      } else if (op === "der") {
        const n = P.length - 1, d = trim(n ? P.slice(0, n).map((c, i) => mul(c, F(BigInt(n - i)))) : [Z]);
        show(tr("Passo a passo"), [`$P(x) = ${ptex(P)}$`, tr("Cada termo $a x^n$ passa a $n\\,a x^{n-1}$; as constantes desaparecem.")]);
        answer(`$P'(x) = ${ptex(d)}$`); graph(d, []);
      } else if (op === "roots") {
        if (P.length < 2) throw new Error(tr("Um polinómio constante não tem raízes para procurar."));
        const r = factor(P), all = [...r.roots.map(a => Cx.c(num(a))), ...r.extra];
        show(tr("Passo a passo"), [`$P(x) = ${ptex(P)}$`, ...r.steps]);
        const list = [...r.roots.map(tx), ...r.extra.map(z => Cx.tex(z))];
        answer(`${tr("Raízes")}: ${[...new Set(list)].map(t => `$${t}$`).join(", &nbsp; ")}<br>${tr("Fatorizado")}: $P(x) = ${r.factored}$`);
        graph(P, all.filter(z => !z.im && Math.abs(z.re) < 40).map(z => ({ x: z.re, y: 0, color: "--green" })));
      } else {
        const Q = poly("#pq", "Q(x)");
        if (op === "div") {
          const r = pdivide(P, Q);
          show(tr("Passo a passo"), [`$P(x) = ${ptex(P)}, \\quad Q(x) = ${ptex(Q)}$`, ...r.steps]);
          answer(`${tr("Quociente")}: $${ptex(r.q)}$<br>${tr("Resto")}: $${ptex(r.r)}$`);
        } else {
          const R = op === "mul" ? pmul(P, Q) : padd(P, Q, op === "sum" ? 1 : -1), sign = { sum: "+", dif: "-", mul: "\\times" }[op];
          const steps = [`$\\left(${ptex(P)}\\right) ${sign} \\left(${ptex(Q)}\\right)$`];
          if (op === "mul") P.forEach((c, i) => { if (!zero(c)) { const m = [c, ...Array(P.length - 1 - i).fill(Z)]; steps.push(`$\\left(${ptex(m)}\\right)\\left(${ptex(Q)}\\right) = ${ptex(pmul(m, Q))}$`); } });
          steps.push(tr("Juntam-se os termos do mesmo grau."));
          show(tr("Passo a passo"), steps); answer(`$${ptex(R)}$`); graph(R, []);
        }
      }
    }));
  }

  function grid(name, rows, cols, values) {
    return `<div class="matwrap"><span class="mname">${name} =</span><div class="matin" style="--c:${cols}">${Array.from({ length: rows }, (_, i) => Array.from({ length: cols }, (_, j) => `<input inputmode="text" autocomplete="off" aria-label="${name} ${i + 1},${j + 1}" data-m="${name}" data-i="${i}" data-j="${j}" value="${String(values[i]?.[j] ?? (i === j ? 1 : 0)).replace(/"/g, "")}">`).join("")).join("")}</div></div>`;
  }
  function matrices() {
    const s = { ar: 3, ac: 3, br: 3, bc: 3, A: [["2", "1", "-1"], ["-3", "-1", "2"], ["-2", "1", "2"]], B: [["1", "0", "0"], ["0", "1", "0"], ["0", "0", "1"]], b: [["8"], ["-11"], ["-3"]], k: "2", ...store("mat") };
    const size = (k, label) => `<label>${label}<select data-size="${k}">${[1, 2, 3, 4, 5].map(n => `<option ${n === +s[k] ? "selected" : ""}>${n}</option>`).join("")}</select></label>`;
    const { run } = frame("matrizes", tr("Escolhe o tamanho, preenche as matrizes (aceitam frações como 1/2) e toca na operação."),
      `<div class="fields">${size("ar", tr("Linhas de A"))}${size("ac", tr("Colunas de A"))}${size("br", tr("Linhas de B"))}${size("bc", tr("Colunas de B"))}<label>k<input id="mk"></label></div>
      <div class="mats">${grid("A", s.ar, s.ac, s.A)}${grid("B", s.br, s.bc, s.B)}${grid("b", s.ar, 1, s.b)}</div><p class="hint">${tr("b é a coluna dos termos independentes do sistema A·x = b.")}</p>` +
      ops([["sum", "A + B", tr("somar")], ["dif", "A − B", tr("subtrair")], ["mul", "A × B", tr("multiplicar")], ["k", "k·A", tr("multiplicar por um número")], ["t", "Aᵀ", tr("transposta")], ["det", "det A", tr("determinante")], ["inv", "A⁻¹", tr("matriz inversa")], ["rank", tr("car A"), tr("característica (posto)")], ["sys", "A·x = b", tr("resolver o sistema")]]));
    main.querySelector("#mk").value = s.k;
    main.querySelector("#mk").oninput = e => { s.k = e.target.value; keep("mat", s); };
    main.querySelectorAll("[data-size]").forEach(x => x.onchange = () => { s[x.dataset.size] = +x.value; keep("mat", s); matrices(); });
    main.querySelectorAll("[data-m]").forEach(x => x.oninput = () => { const m = x.dataset.m; (s[m][+x.dataset.i] ||= [])[+x.dataset.j] = x.value; keep("mat", s); });
    const get = name => { const rows = []; main.querySelectorAll(`[data-m="${name}"]`).forEach(x => { (rows[+x.dataset.i] ||= [])[+x.dataset.j] = read(x.value); }); return rows; };
    const square = A => { if (A.length !== A[0].length) throw new Error(tr("Esta operação precisa de uma matriz quadrada.")); };
    onOp(op => run(({ show, answer }) => {
      const A = get("A"), title = tr("Passo a passo");
      if (op === "sum" || op === "dif") {
        const B = get("B");
        if (A.length !== B.length || A[0].length !== B[0].length) throw new Error(tr("Para somar ou subtrair, A e B têm de ter o mesmo tamanho."));
        const sign = op === "sum" ? "+" : "-";
        show(title, [tr("Faz-se a operação entrada a entrada."), `$\\begin{pmatrix} ${A.map((r, i) => r.map((v, j) => `${tx(v)} ${sign} ${par(B[i][j])}`).join(" & ")).join(" \\\\ ")} \\end{pmatrix}$`]);
        answer(`$A ${sign} B = ${mtex(A.map((r, i) => r.map((v, j) => (op === "sum" ? add : sub)(v, B[i][j]))))}$`);
      } else if (op === "mul") {
        const B = get("B");
        if (A[0].length !== B.length) throw new Error(tr("Para multiplicar, as colunas de A têm de ser tantas como as linhas de B."));
        const R = mmul(A, B);
        show(title, R.flatMap((r, i) => r.map((v, j) => `$c_{${i + 1}${j + 1}} = ${A[i].map((a, k) => `${par(a)}\\cdot${par(B[k][j])}`).join(" + ")} = ${tx(v)}$`)));
        answer(`$A \\times B = ${mtex(R)}$`);
      } else if (op === "k") {
        const k = read(main.querySelector("#mk").value);
        show(title, [tr("Cada entrada é multiplicada por k.")]); answer(`$${tx(k)}\\,A = ${mtex(A.map(r => r.map(v => mul(k, v))))}$`);
      } else if (op === "t") {
        show(title, [tr("As linhas passam a colunas.")]); answer(`$A^{T} = ${mtex(transpose(A))}$`);
      } else if (op === "det") {
        square(A); const d = determinant(A); show(title, d.steps); answer(`$\\det A = ${tx(d.value)}$`);
      } else if (op === "inv") {
        square(A);
        const n = A.length, aug = A.map((r, i) => [...r, ...r.map((_, j) => i === j ? ONE : Z)]), red = reduceRows(aug, n, n);
        show(title, [`$[A\\,|\\,I] = ${mtex(aug, n)}$`, ...red.steps]);
        answer(red.pivots.length < n ? tr("A matriz não tem inversa (o determinante é zero).") : `$A^{-1} = ${mtex(red.M.map(r => r.slice(n)))}$`);
      } else if (op === "rank") {
        const red = reduceRows(A, A[0].length, 0);
        show(title, red.steps.length ? red.steps : [tr("A matriz já está em escada.")]); answer(`${tr("car A")} $= ${red.pivots.length}$`);
      } else {
        const r = solveSystem(A, get("b").map(x => x[0]));
        show(title, r.steps); answer(r.answer);
      }
    }));
  }

  function vectors_() {
    const s = { n: 2, u: ["3", "1"], v: ["1", "2"], k: "2", ...store("vec") };
    const { run } = frame("vetores", tr("Escreve as componentes dos vetores u e v e toca na operação."),
      `<div class="fields"><label>${tr("Dimensão")}<select id="vn">${[2, 3, 4, 5].map(n => `<option ${n === +s.n ? "selected" : ""}>${n}</option>`).join("")}</select></label><label>k<input id="vk"></label></div>
      <div class="mats">${grid("u", 1, s.n, [s.u])}${grid("v", 1, s.n, [s.v])}</div>` +
      ops([["sum", "u + v", tr("somar")], ["dif", "u − v", tr("subtrair")], ["k", "k·u", tr("multiplicar por um número")], ["dot", "u · v", tr("produto escalar")], ["cross", "u × v", tr("produto vetorial (dimensão 3)")], ["norm", "‖u‖", tr("norma (comprimento)")], ["ang", "∠(u, v)", tr("ângulo entre os vetores")], ["proj", "proj", tr("projeção de u sobre v")]]));
    main.querySelector("#vk").value = s.k;
    main.querySelector("#vk").oninput = e => { s.k = e.target.value; keep("vec", s); };
    main.querySelector("#vn").onchange = e => { s.n = +e.target.value; keep("vec", s); vectors_(); };
    main.querySelectorAll("[data-m]").forEach(x => x.oninput = () => { s[x.dataset.m][+x.dataset.j] = x.value; keep("vec", s); });
    const get = name => [...main.querySelectorAll(`[data-m="${name}"]`)].map(x => read(x.value));
    const vt = v => `(${v.map(tx).join(";\\,")})`, dot = (a, b) => a.reduce((t, x, i) => add(t, mul(x, b[i])), Z);
    onOp(op => run(({ out, show, answer }) => {
      const u = get("u"), v = get("v"), title = tr("Passo a passo");
      const sum = a => a.map((x, i) => `${par(x)}\\cdot${par(a === u ? v[i] : x)}`).join(" + ");
      const draw = list => {
        if (s.n != 2) return;
        const card = el(`<div class="card"><div></div></div>`); out.appendChild(card);
        const pts = list.map(([w]) => w.map(num)), m = Math.max(3, ...pts.flat().map(Math.abs));
        new Plot(card.firstElementChild, { span: m * 3, fitY: m * 2.6, height: 340 }).set({ fns: [], under: api => list.forEach(([, color], i) => api.line(api.X(0), api.Y(0), api.X(pts[i][0]), api.Y(pts[i][1]), css(color), 3)), points: list.map(([, color, name], i) => ({ x: pts[i][0], y: pts[i][1], color, label: name })) });
      };
      const base = [[u, "--coral", "u"], [v, "--green", "v"]];
      if (op === "sum" || op === "dif") {
        const r = u.map((x, i) => (op === "sum" ? add : sub)(x, v[i])), sign = op === "sum" ? "+" : "-";
        show(title, [`$(${u.map((x, i) => `${tx(x)} ${sign} ${par(v[i])}`).join(";\\,")})$`]); answer(`$u ${sign} v = ${vt(r)}$`); draw([...base, [r, "--blue", `u${op === "sum" ? "+" : "−"}v`]]);
      } else if (op === "k") {
        const k = read(main.querySelector("#vk").value), r = u.map(x => mul(k, x));
        show(title, [tr("Cada componente é multiplicada por k.")]); answer(`$${tx(k)}\\,u = ${vt(r)}$`); draw([[r, "--blue", "k·u"], [u, "--coral", "u"]]);
      } else if (op === "dot") {
        show(title, [`$u \\cdot v = ${u.map((x, i) => `${par(x)}\\cdot${par(v[i])}`).join(" + ")}$`]);
        const d = dot(u, v); answer(`$u \\cdot v = ${tx(d)}$${zero(d) ? " · " + tr("os vetores são perpendiculares") : ""}`); draw(base);
      } else if (op === "cross") {
        if (s.n != 3) throw new Error(tr("O produto vetorial só existe com dimensão 3."));
        const c = [0, 1, 2].map(i => { const j = (i + 1) % 3, k = (i + 2) % 3; return sub(mul(u[j], v[k]), mul(u[k], v[j])); });
        show(title, [0, 1, 2].map(i => { const j = (i + 1) % 3, k = (i + 2) % 3; return `$${"xyz"[i]}: \\; ${par(u[j])}\\cdot${par(v[k])} - ${par(u[k])}\\cdot${par(v[j])} = ${tx(c[i])}$`; }));
        answer(`$u \\times v = ${vt(c)}$`);
      } else if (op === "norm") {
        show(title, [`$\\|u\\|^2 = ${sum(u)} = ${tx(dot(u, u))}$`, `$\\|v\\|^2 = ${v.map(x => `${par(x)}^2`).join(" + ")} = ${tx(dot(v, v))}$`]);
        answer(`$\\|u\\| = ${CAS.nice(Math.sqrt(num(dot(u, u))))}$, &nbsp; $\\|v\\| = ${CAS.nice(Math.sqrt(num(dot(v, v))))}$`); draw(base);
      } else {
        const d = dot(u, v), vv = dot(v, v), uu = dot(u, u);
        if (zero(vv) || (op === "ang" && zero(uu))) throw new Error(tr("O vetor nulo não tem direção."));
        if (op === "ang") {
          const c = num(d) / Math.sqrt(num(uu) * num(vv)), a = Math.acos(Math.max(-1, Math.min(1, c))) * 180 / Math.PI;
          show(title, [`$u \\cdot v = ${tx(d)}$`, `$\\cos\\theta = \\dfrac{u \\cdot v}{\\|u\\|\\,\\|v\\|} = ${CAS.nice(c)}$`]); answer(`$\\theta = ${T(a, 4)}^{\\circ}$`); draw(base);
        } else {
          const r = v.map(x => mul(div(d, vv), x));
          show(title, [`$\\mathrm{proj}_v u = \\dfrac{u \\cdot v}{v \\cdot v}\\, v = \\dfrac{${tx(d)}}{${tx(vv)}}\\, ${vt(v)}$`]); answer(`$\\mathrm{proj}_v u = ${vt(r)}$`); draw([...base, [r, "--blue", "proj"]]);
        }
      }
    }));
  }

  const open = tab => ({ polinomios: polynomials, matrizes: matrices, vetores: vectors_, glossario: TEXTO.glossary })[tab];
  return { open, bar, wire };
})();
