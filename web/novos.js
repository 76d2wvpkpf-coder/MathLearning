"use strict";
/* Apoio aos temas de combinatória, estatística, lógica e programação.
   Os textos vêm aqui em três línguas: L(português, inglês, espanhol); o do Brasil deriva do de Portugal. */
const R = String.raw;
const BR = [["Binómio", "Binômio"], ["binómio", "binômio"], ["binómios", "binômios"], ["polinómio", "polinômio"], ["facto", "fato"], ["acontecimentos", "eventos"], ["acontecimento", "evento"], ["Acontecimentos", "Eventos"], ["Acontecimento", "Evento"],
  ["ficheiro", "arquivo"], ["ficheiros", "arquivos"], ["ecrã", "tela"], ["utilizador", "usuário"], ["Registos", "Registradores"], ["registos", "registradores"], ["registo", "registrador"], ["Apontadores", "Ponteiros"], ["apontadores", "ponteiros"], ["Apontador", "Ponteiro"], ["apontador", "ponteiro"],
  ["percentagem", "porcentagem"], ["equipa", "equipe"], ["equipas", "equipes"], ["género", "gênero"], ["secção", "seção"], ["tabela de verdade", "tabela verdade"], ["Tabela de verdade", "Tabela verdade"], ["tabelas de verdade", "tabelas verdade"], ["guarda", "armazena"], ["guardar", "armazenar"], ["sucessão", "sequência"], ["desporto", "esporte"], ["autocarro", "ônibus"]];
const br = t => BR.reduce((s, [a, b]) => s.replace(new RegExp(`(?<![\\p{L}])${a}(?![\\p{L}])`, "gu"), b), t);
const L = (pt, en, es) => LANG === "en" ? en : LANG === "es" ? es : LANG === "pt-BR" ? br(pt) : pt;
const esc = s => String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");

/* páginas em estilo de manual: D = definição ou teorema, H = lista, M = método, P = parágrafo, F = fórmula, C = código */
const D = (title, ...body) => `<div class="teorema"><h3>${title}</h3>${body.map(x => `<p>${x}</p>`).join("")}</div>`;
const H = (title, ...items) => `<h3>${title}</h3><ul>${items.map(x => `<li>${x}</li>`).join("")}</ul>`;
const M = (title, ...items) => `<h3>${title}</h3><ol>${items.map(x => `<li>${x}</li>`).join("")}</ol>`;
const Pa = x => `<p>${x}</p>`;
const F = x => `<div class="formula">$${x}$</div>`;
const C = x => `<pre class="codigo"><code>${esc(x)}</code></pre>`;
const table = (head, rows) => `<div class="tablewrap"><table><tr>${head.map(h => `<th>${h}</th>`).join("")}</tr>${rows.map(r => `<tr>${r.map(c => `<td>${c}</td>`).join("")}</tr>`).join("")}</table></div>`;
window.INTRO = window.INTRO || {}; window.TEORIA = window.TEORIA || {};
function pagina(def, intro, teoria) {
  window.INTRO[def.id] = intro; window.TEORIA[def.id] = teoria;
  tema({ intro, nograph: true, ...def });
}

const fact = n => { let r = 1; for (let i = 2; i <= n; i++) r *= i; return r; };
const comb = (n, k) => { if (k < 0 || k > n) return 0; let r = 1; for (let i = 1; i <= k; i++) r = r * (n - k + i) / i; return Math.round(r); };
const arr = (n, k) => { let r = 1; for (let i = 0; i < k; i++) r *= n - i; return r; };
/* número grande em fórmula, sem passar a notação científica quando ainda é exato */
const big = v => Number.isInteger(v) && Math.abs(v) < 1e15 ? String(v) : v.toExponential(4).replace(/e\+?(-?\d+)/, "\\cdot 10^{$1}").replace(".", DECT);
function inteiro(v, lo, hi, nome) {
  if (!Number.isInteger(v) || v < lo || v > hi) throw new Error(L(`${nome} tem de ser um número inteiro entre ${lo} e ${hi}.`, `${nome} must be a whole number from ${lo} to ${hi}.`, `${nome} tiene que ser un número entero entre ${lo} y ${hi}.`));
}
/* gráfico de barras: values na altura, a partir de x = first */
function barras(host, label) {
  const p = new Plot(host, { height: 300, label }); p.opt.free = true;
  return (values, first = 0, extra = null) => {
    const n = values.length, top = Math.max(...values, ...(extra || []), 1e-9);
    const v = { cx: first + (n - 1) / 2, cy: top * .5, span: n + 1.6, spanY: top * 1.25 };
    p.home = { ...v }; p.view = { ...v };
    p.set({ fns: [], noMarks: true, points: extra ? extra.map((y, i) => ({ x: first + i, y, color: "--coral" })) : [],
      under: api => values.forEach((y, i) => { const a = api.X(first + i - .36), b = api.X(first + i + .36); api.ctx.fillStyle = css("--blue"); api.ctx.globalAlpha = .55; api.ctx.fillRect(a, api.Y(y), b - a, api.Y(0) - api.Y(y)); api.ctx.globalAlpha = 1; }) });
  };
}
/* controlos + fórmula + factos + zona livre, redesenhados a cada mudança */
function painel(host, controls, draw, setup) {
  const eq = el(`<div class="formula" aria-live="polite"></div>`); host.appendChild(eq);
  let vals, extra, info, ready = false;
  const update = () => { if (!ready) return; const r = draw(vals, extra) || {}; eq.hidden = !r.eq; eq.innerHTML = r.eq ? `$${r.eq}$` : ""; tex(eq); facts(info, r.facts || []); };
  vals = sliders(host, controls, () => update());
  const g = el(`<div></div>`); host.appendChild(g);
  info = el(`<div class="facts"></div>`); host.appendChild(info);
  extra = setup ? setup(g) : g; ready = true; update();
  return update;
}
