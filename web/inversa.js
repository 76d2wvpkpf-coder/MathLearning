"use strict";
/* ===== Função inversa: o reflexo do gráfico na reta y = x ===== */
/* que temas a mostram, e que ramo se inverte quando a função repete valores */
const INVERSE = { funcao: "last", grau1: "last", grau2: "last", grau3: "last", polinomios: "last", modulo: "last", exponencial: "last", logaritmo: "last", raiz: "last", racional: "last", trigfun: "center" };

/* o ramo sempre crescente ou decrescente: o último (à direita) ou o que contém o zero */
function branch(f, mode) {
  const turns = [], breaks = [];
  let slope = 0, pending = null, prev = f(-60), any = false;
  for (let i = 1; i <= 6000; i++) {
    const t = -60 + i * .02, y = f(t), d = y - prev, s = isFinite(d) ? Math.sign(Math.abs(d) < 1e-12 ? 0 : d) : 0;
    prev = y;
    if (!s) continue;
    any = true;
    if (!slope) slope = s;
    else if (s === slope) { if (pending !== null) breaks.push(pending); pending = null; }
    /* um sinal trocado uma só vez é um salto (assíntota); duas vezes seguidas, a função virou */
    else if (pending === null) pending = t - .02;
    else { turns.push(pending); slope = s; pending = null; }
  }
  if (!any) return null;
  if (mode === "last") return [turns.length ? turns[turns.length - 1] : -Infinity, Infinity];
  const cuts = [...turns, ...breaks].sort((a, b) => a - b), at = .011;
  return [cuts.filter(c => c < at).pop() ?? -Infinity, cuts.find(c => c > at) ?? Infinity];
}

function paintInverse(api, data, mode) {
  const f = data.fns[0].f, { ctx, X, Y, x0, x1, y0, y1, w, h } = api;
  if (data.branch === undefined) data.branch = branch(f, mode);
  ctx.save();
  ctx.lineWidth = 1.6; ctx.strokeStyle = css("--muted"); ctx.setLineDash([6, 5]);
  const a = Math.min(x0, y0), b = Math.max(x1, y1);
  ctx.beginPath(); ctx.moveTo(X(a), Y(a)); ctx.lineTo(X(b), Y(b)); ctx.stroke(); ctx.setLineDash([]);
  ctx.strokeStyle = css("--green"); ctx.lineWidth = 2.6; ctx.lineJoin = "round";
  const step = (y1 - y0) / h / 2, [lo, hi] = data.branch || [Infinity, -Infinity];
  /* na inversa é a entrada t de f que sobe na vertical */
  for (const solid of [false, true]) {
    ctx.globalAlpha = solid ? 1 : .25;
    ctx.beginPath();
    let prev = null;
    for (let t = y0; t <= y1; t += step) {
      const x = f(t);
      if (!isFinite(x) || (t >= lo && t <= hi) !== solid) { prev = null; continue; }
      const px = Math.max(-w, Math.min(2 * w, X(x)));
      if (prev === null || Math.abs(px - prev) > w / 2) ctx.moveTo(px, Y(t)); else ctx.lineTo(px, Y(t));
      prev = px;
    }
    ctx.stroke();
  }
  ctx.restore();
}

/* a caixa por baixo do gráfico que liga e desliga a inversa */
function inverseSwitch(plot) {
  const box = el(`<div class="inv"><label><input type="checkbox" checked> ${tr("Mostrar a função inversa (verde) e a reta y = x")}</label><small></small></div>`);
  plot.host.appendChild(box);
  box.querySelector("input").onchange = e => { plot.opt.inverse = e.target.checked ? plot.mode : null; plot.draw(); };
  return box.querySelector("small");
}
