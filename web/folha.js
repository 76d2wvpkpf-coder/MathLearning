"use strict";
/* ===== Mudança de página: a folha enrola-se, como nos livros do iPhone ===== */
const CURL_MS = 850;
/* onde está a dobra, em cima e em baixo, quando a folha vai em `t` (0 a 1); x = 0 é a margem esquerda */
function curlAt(t, w) {
  const e = .5 - Math.cos(Math.PI * t) / 2;
  const r = Math.max(1, Math.min(90, Math.max(28, w * .09)) * Math.min(1, e * 6));
  const tilt = Math.min(150, w * .16) * Math.sin(Math.PI * e);
  const bottom = w - (w + r + 40) * e;
  const row = f => {
    const rest = Math.max(0, w - f);  // o papel que já passou a dobra
    return { f, edge: f + r * Math.sin(Math.min(Math.PI / 2, rest / r)), back: f - Math.max(0, rest - Math.PI * r) };
  };
  return { r, top: row(Math.min(w, bottom + tilt)), bottom: row(bottom) };
}
/* o que se vê por cima da folha velha: o rolo, o verso do papel e as sombras */
function paintCurl(ctx, w, h, t) {
  const c = curlAt(t, w), a = c.top, b = c.bottom, r = c.r;
  ctx.clearRect(0, 0, w, h);
  const poly = (l1, r1, l2, r2) => { ctx.beginPath(); ctx.moveTo(l1, 0); ctx.lineTo(r1, 0); ctx.lineTo(r2, h); ctx.lineTo(l2, h); ctx.closePath(); };
  const ramp = (x0, x1, stops) => { const g = ctx.createLinearGradient(x0, h / 2, x1, h / 2 + (x1 - x0) * (a.f - b.f) / h); stops.forEach(([at, color]) => g.addColorStop(at, color)); return g; };
  const mid = (a.f + b.f) / 2, fade = Math.min(1, (1 - t) * 4);
  /* a sombra que o rolo deita na folha de baixo */
  poly(a.edge, a.edge + 2.2 * r, b.edge, b.edge + 2.2 * r);
  ctx.fillStyle = ramp((a.edge + b.edge) / 2, (a.edge + b.edge) / 2 + 2.2 * r, [[0, `rgba(0,0,0,${.32 * fade})`], [1, "rgba(0,0,0,0)"]]); ctx.fill();
  /* e a que a ponta virada deita na própria folha */
  if (mid - (a.back + b.back) / 2 > 2) {
    poly(a.back - r, a.back, b.back - r, b.back);
    const x = (a.back + b.back) / 2;
    ctx.fillStyle = ramp(x - r, x, [[0, "rgba(0,0,0,0)"], [1, "rgba(0,0,0,.22)"]]); ctx.fill();
  }
  /* o papel enrolado: o verso, com a quadrícula a transparecer */
  ctx.save();
  poly(a.back, a.edge, b.back, b.edge);
  ctx.fillStyle = css("--card"); ctx.fill(); ctx.clip();
  ctx.strokeStyle = css("--grid"); ctx.globalAlpha = .7; ctx.lineWidth = 1; ctx.beginPath();
  for (let y = 22; y < h; y += 22) { ctx.moveTo(0, y); ctx.lineTo(w, y); }
  ctx.stroke(); ctx.globalAlpha = 1;
  const x0 = mid - 1.6 * r, x1 = mid + r;
  ctx.fillStyle = ramp(x0, x1, [[0, "rgba(0,0,0,.05)"], [.5, "rgba(255,255,255,.35)"], [.66, "rgba(255,255,255,.55)"], [.86, "rgba(0,0,0,.08)"], [1, "rgba(0,0,0,.28)"]]);
  ctx.fillRect(Math.min(a.back, b.back, x0), 0, Math.max(a.edge, b.edge) - Math.min(a.back, b.back, x0), h);
  ctx.restore();
  /* o contorno da folha */
  ctx.strokeStyle = "rgba(0,0,0,.2)"; ctx.lineWidth = 1; poly(a.back, a.edge, b.back, b.edge); ctx.stroke();
}
/* no Android redesenhar a dobra e recortar a folha a cada fotograma dá engasgos:
   a folha velha sai inteira, a deslizar, o que a placa gráfica faz sozinha */
const SLIDE_MS = 450;
function slidePage(change) {
  /* da folha velha só se leva a folha: o cabeçalho fica quieto */
  const root = document.documentElement, sheet = main.getBoundingClientRect(), under = document.querySelector("header.top")?.getBoundingClientRect().bottom || 0;
  const top = Math.max(under, sheet.top), right = Math.min(innerWidth, sheet.right + 14);
  root.style.setProperty("--folha", `inset(${top}px ${innerWidth - right}px 0 ${Math.max(0, sheet.left - 14)}px)`);
  document.startViewTransition(change).ready.then(() => {
    root.animate([{ transform: "none" }, { transform: `translateX(${-right - 40}px) rotate(-3deg)` }],
      { duration: SLIDE_MS, easing: "cubic-bezier(.45,0,.75,.5)", fill: "both", pseudoElement: "::view-transition-old(root)" });
  }).catch(() => {});
}
function curlPage(change) {
  if (window.Android) return slidePage(change);
  const sheet = main.getBoundingClientRect(), under = document.querySelector("header.top")?.getBoundingClientRect().bottom || 0;
  const left = Math.max(0, sheet.left), top = Math.max(under, sheet.top), w = Math.min(innerWidth, sheet.right) - left, h = Math.min(innerHeight, sheet.bottom) - top;
  if (w < 50 || h < 50) return change();
  const cv = document.createElement("canvas"), scale = Math.min(2, devicePixelRatio || 1);
  cv.id = "curl"; cv.width = w * scale; cv.height = h * scale;
  cv.style.cssText = `left:${left}px;top:${top}px;width:${w}px;height:${h}px`;
  const ctx = cv.getContext("2d"); ctx.scale(scale, scale);
  document.getElementById("curl")?.remove();
  const turn = document.startViewTransition(() => { change(); document.body.appendChild(cv); });
  turn.ready.then(() => {
    /* da folha velha só fica o que está antes da dobra */
    const frames = Array.from({ length: 49 }, (_, i) => {
      const c = curlAt(i / 48, w), x = f => left + Math.max(0, Math.min(w, f)) + "px";
      return { clipPath: `polygon(${left}px ${top}px, ${x(c.top.f)} ${top}px, ${x(c.bottom.f)} ${top + h}px, ${left}px ${top + h}px)` };
    });
    const clip = document.documentElement.animate(frames, { duration: CURL_MS, fill: "both", pseudoElement: "::view-transition-old(root)" });
    const step = () => {
      if (!cv.isConnected) return;
      const t = Math.min(1, (clip.currentTime || 0) / CURL_MS);
      paintCurl(ctx, w, h, t);
      if (t < 1) requestAnimationFrame(step);
    };
    step();
  }).catch(() => {});
  turn.finished.finally(() => cv.remove());
}
