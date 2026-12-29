"use strict";
/* ===== Sucessões: progressões aritméticas e geométricas ===== */
const SUCESSOES = tr("Sucessões");

/* os termos são pontos isolados (n; uₙ), ligados ao eixo por um tracejado */
function seqView(terms) {
  const n = terms.length, ys = [0, ...terms], lo = Math.min(...ys), hi = Math.max(...ys), range = hi - lo || 2;
  return { cx: (n + 1) / 2, cy: (lo + hi) / 2 + range * .07, span: n + 2.4, spanY: range * 1.36 };
}
function seqData(terms, guide) {
  return {
    fns: guide ? [{ f: x => x >= 1 && x <= terms.length ? guide(x) : NaN, color: "--muted", dash: [5, 5], width: 1.5 }] : [],
    noMarks: true,
    points: terms.map((u, i) => pt(i + 1, u, i === 0 || i === terms.length - 1 ? `u${"₀₁₂₃₄₅₆₇₈₉"[Math.floor((i + 1) / 10)].replace("₀", "")}${"₀₁₂₃₄₅₆₇₈₉"[(i + 1) % 10]} = ${fmt(u, 2)}` : "")),
    under: api => { api.ctx.setLineDash([3, 4]); terms.forEach((u, i) => api.line(api.X(i + 1), api.Y(0), api.X(i + 1), api.Y(u), css("--blue"), 1.4)); api.ctx.setLineDash([]); }
  };
}
function seqPlot(host) {
  const p = new Plot(host, { height: 340, label: tr("Gráfico dos termos da sucessão") });
  p.opt.free = true;
  return (terms, guide) => { const v = seqView(terms); p.home = { ...v }; p.view = { ...v }; p.set(seqData(terms, guide)); };
}
function seqLab(host, controls, make) {
  const eq = el(`<div class="formula" aria-live="polite"></div>`); host.appendChild(eq);
  let show, info, vals;
  const update = () => {
    const r = make(vals);
    eq.innerHTML = `$${r.eq}$`; tex(eq);
    show(r.terms, r.guide);
    facts(info, r.facts);
  };
  vals = sliders(host, controls, () => update());
  const g = el(`<div></div>`); host.appendChild(g);
  info = el(`<div class="facts"></div>`); host.appendChild(info);
  show = seqPlot(g);
  update();
}
const termsPA = (u, r, n) => Array.from({ length: n }, (_, i) => u + i * r);
const termsPG = (u, r, n) => Array.from({ length: n }, (_, i) => u * r ** i);
const listed = t => t.slice(0, 6).map(u => T(u)).join(",\\; ") + (t.length > 6 ? ",\\; \\dots" : "");
function checkN(n) { if (!Number.isInteger(n) || n < 2 || n > 30) throw new Error(tr("n tem de ser um número inteiro entre 2 e 30.")); }

/* ===== progressão aritmética ===== */
tema({
  id: "pa", group: SUCESSOES, title: tr("Progressões aritméticas"), sub: tr("Razão constante que se soma"), sym: "+r",
  intro: "",
  lab(host) {
    seqLab(host, [["u", tr("Primeiro termo u₁"), -10, 10, 1, 2], ["r", tr("Razão r"), -5, 5, .5, 2], ["n", tr("Número de termos n"), 2, 20, 1, 8]], ({ u, r, n }) => {
      const terms = termsPA(u, r, n), last = terms[n - 1];
      return { eq: `u_n=${T(u)}+(n-1)\\cdot ${P(r)}`, terms, guide: x => u + (x - 1) * r,
        facts: [[tr("Termos"), `$${listed(terms)}$`], [tr("Último termo"), `$u_{${n}}=${T(last)}$`], [tr("Soma"), `$S_{${n}}=${T((u + last) * n / 2)}$`], [tr("Monotonia"), r > 0 ? tr("crescente") : r < 0 ? tr("decrescente") : tr("constante")]] };
    });
  },
  example: {
    fields: [["u", tr("Primeiro termo u₁"), "3"], ["r", tr("Razão r"), "4"], ["n", tr("Número de termos n"), "10"]],
    rand: () => ({ u: String(rint(-9, 9)), r: String(rnz(-6, 6)), n: String(rint(5, 15)) }),
    make({ u, r, n }) {
      checkN(n);
      const terms = termsPA(u, r, n), last = terms[n - 1], v = seqView(terms);
      return { steps: [
        tr`Primeiros termos: $${listed(terms)}$.`,
        tr`Termo geral: $u_n=u_1+(n-1)\\,r=${T(u)}+(n-1)\\cdot ${P(r)}$.`,
        tr`Termo de ordem ${n}: $u_{${n}}=${T(u)}+${n - 1}\\cdot ${P(r)}=${T(last)}$.`,
        tr`Soma dos ${n} primeiros termos: $S_{${n}}=\\dfrac{(u_1+u_{${n}})\\cdot ${n}}{2}=\\dfrac{(${T(u)}+${P(last)})\\cdot ${n}}{2}=${T((u + last) * n / 2)}$.`
      ], ...seqData(terms, x => u + (x - 1) * r), view: v };
    }
  },
  quiz: [
    () => { const u = rint(-6, 8), r = rnz(-5, 5), n = rint(6, 20); return QN(tr`Numa progressão aritmética, $u_1=${u}$ e $r=${r}$. Quanto vale $u_{${n}}$?`, u + (n - 1) * r, [u + n * r, u + (n - 2) * r, n * r], `$u_{${n}}=${u}+${n - 1}\\cdot ${P(r)}=${u + (n - 1) * r}$`); },
    () => { const u = rint(-5, 6), r = rnz(-4, 4); return QN(tr`Qual é a razão da progressão aritmética $${u},\\; ${u + r},\\; ${u + 2 * r},\\; \\dots$?`, r, [-r, u + r, 2 * r], `$r=u_2-u_1=${u + r}-${P(u)}=${r}$`); },
    () => { const n = pick([10, 20, 40, 50, 100]); return QN(tr`Quanto vale a soma $1+2+3+\\dots+${n}$?`, n * (n + 1) / 2, [n * n / 2, n * (n - 1) / 2, n * (n + 1)], `$S=\\dfrac{(1+${n})\\cdot ${n}}{2}=${n * (n + 1) / 2}$`); },
    () => { const a = rint(1, 9), r = rint(2, 6); return QN(tr`Numa progressão aritmética, $u_3=${a + 2 * r}$ e $u_7=${a + 6 * r}$. Qual é a razão?`, r, [4 * r, r + 1, 2 * r], `$r=\\dfrac{u_7-u_3}{7-3}=\\dfrac{${4 * r}}{4}=${r}$`); }
  ]
});

/* ===== progressão geométrica ===== */
tema({
  id: "pg", group: SUCESSOES, title: tr("Progressões geométricas"), sub: tr("Razão constante que se multiplica"), sym: "×r",
  intro: "",
  lab(host) {
    seqLab(host, [["u", tr("Primeiro termo u₁"), -10, 10, 1, 8], ["r", tr("Razão r"), -2, 2, .1, .5], ["n", tr("Número de termos n"), 2, 15, 1, 8]], ({ u, r, n }) => {
      r = Math.round(r * 10) / 10;
      const terms = termsPG(u, r, n), sum = r === 1 ? n * u : u * (1 - r ** n) / (1 - r);
      return { eq: `u_n=${T(u)}\\cdot ${r < 0 ? `(${T(r)})` : T(r)}^{\\,n-1}`, terms, guide: r > 0 ? x => u * r ** (x - 1) : null,
        facts: [[tr("Termos"), `$${listed(terms)}$`], [tr("Último termo"), `$u_{${n}}=${T(terms[n - 1])}$`], [tr("Soma"), `$S_{${n}}=${T(sum)}$`], [tr("Soma de todos os termos"), Math.abs(r) < 1 ? `$${T(u / (1 - r))}$` : u ? tr("a série diverge") : "$0$"]] };
    });
  },
  example: {
    fields: [["u", tr("Primeiro termo u₁"), "3"], ["r", tr("Razão r"), "2"], ["n", tr("Número de termos n"), "8"]],
    rand: () => ({ u: String(rnz(-5, 6)), r: pick(["2", "3", "-2", "0,5"].map(num)), n: String(rint(4, 9)) }),
    make({ u, r, n }) {
      checkN(n);
      if (Math.abs(r) > 10) throw new Error(tr("A razão tem de estar entre −10 e 10."));
      const terms = termsPG(u, r, n), last = terms[n - 1], sum = r === 1 ? n * u : u * (1 - r ** n) / (1 - r), R = r < 0 ? `(${T(r)})` : T(r);
      const steps = [
        tr`Primeiros termos: $${listed(terms)}$.`,
        tr`Termo geral: $u_n=u_1\\,r^{\\,n-1}=${T(u)}\\cdot ${R}^{\\,n-1}$.`,
        tr`Termo de ordem ${n}: $u_{${n}}=${T(u)}\\cdot ${R}^{${n - 1}}=${T(last)}$.`,
        r === 1 ? tr`Como $r=1$, a soma é $S_{${n}}=${n}\\cdot ${P(u)}=${T(sum)}$.` : tr`Soma dos ${n} primeiros termos: $S_{${n}}=u_1\\,\\dfrac{1-r^{${n}}}{1-r}=${T(u)}\\cdot\\dfrac{1-${R}^{${n}}}{1-${P(r)}}=${T(sum)}$.`
      ];
      if (Math.abs(r) < 1) steps.push(tr`Como $|r|\\lt1$, a soma de todos os termos existe: $\\dfrac{u_1}{1-r}=${T(u / (1 - r))}$.`);
      return { steps, ...seqData(terms, r > 0 ? x => u * r ** (x - 1) : null), view: seqView(terms) };
    }
  },
  quiz: [
    () => { const u = rint(1, 5), r = pick([2, 3, -2]), n = rint(4, 6); return QN(tr`Numa progressão geométrica, $u_1=${u}$ e $r=${r}$. Quanto vale $u_{${n}}$?`, u * r ** (n - 1), [u * r ** n, u * r * (n - 1), u + (n - 1) * r], `$u_{${n}}=${u}\\cdot ${P(r)}^{${n - 1}}=${u * r ** (n - 1)}$`); },
    () => { const u = rint(1, 6), r = pick([2, 3, 4, -2, -3]); return QN(tr`Qual é a razão da progressão geométrica $${u},\\; ${u * r},\\; ${u * r * r},\\; \\dots$?`, r, [-r, u * r - u, r * r], `$r=\\dfrac{u_2}{u_1}=\\dfrac{${u * r}}{${u}}=${r}$`); },
    () => { const u = rint(1, 4), r = pick([2, 3]), n = rint(3, 5), s = u * (r ** n - 1) / (r - 1); return QN(tr`Numa progressão geométrica, $u_1=${u}$ e $r=${r}$. Qual é a soma dos ${n} primeiros termos?`, s, [u * r ** (n - 1), u * r ** n, s - u], `$S_{${n}}=${u}\\cdot\\dfrac{1-${r}^{${n}}}{1-${r}}=${s}$`); },
    () => { const k = rint(1, 9); return QN(tr`Quanto vale a soma infinita $${2 * k}+${k}+\\dfrac{${k}}{2}+\\dfrac{${k}}{4}+\\dots$?`, 4 * k, [3 * k, 2 * k, 8 * k], `$S=\\dfrac{u_1}{1-r}=\\dfrac{${2 * k}}{1-1/2}=${4 * k}$`); }
  ]
});
