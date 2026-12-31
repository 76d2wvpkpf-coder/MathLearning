"use strict";
/* O lápis: desenha cada letra, traço a traço, e acompanha os gráficos.
   Antes de escrever calcula-se o «esqueleto» de cada letra (a linha do meio do traço);
   o lápis percorre-o e cada píxel de tinta aparece quando a ponta passa ali perto. */
const CALM = window.matchMedia("(prefers-reduced-motion: reduce)");
/* velocidade do lápis: quanto maior, mais devagar (guardada neste aparelho) */
const SPEEDS = { devagar: 3, normal: 1.8, rapido: 1 };
let speedName = "normal";
try { if (localStorage.getItem("mathlearning.lapis") in SPEEDS) speedName = localStorage.getItem("mathlearning.lapis"); } catch (e) {}
const slow = () => SPEEDS[speedName];
const speedSelect = document.getElementById("speed");
if (speedSelect) {
  speedSelect.value = speedName;
  speedSelect.onchange = () => { speedName = speedSelect.value; try { localStorage.setItem("mathlearning.lapis", speedName); } catch (e) {} };
}
/* a folha acompanha o lápis, devagar, até o utilizador mexer no scroll */
let FOLLOW = false;
["wheel", "touchmove", "mousedown", "keydown"].forEach(e => addEventListener(e, () => { FOLLOW = false; }, { passive: true }));
function followPen(pageY) {
  const limit = scrollY + innerHeight * .68;
  if (FOLLOW && pageY > limit) scrollTo({ top: scrollY + Math.max(1, (pageY - limit) * .08), behavior: "instant" });
}

/* ---------- do que está no ecrã para traços ---------- */
const SCALE = Math.max(2, Math.min(3, window.devicePixelRatio || 1));
const ease = t => t * t * (3 - 2 * t);
/* afina a mancha até ficar uma linha com um píxel (Zhang–Suen) */
function thin(a, w, h) {
  let pixels = [];
  for (let y = 1; y < h - 1; y++) for (let x = 1; x < w - 1; x++) if (a[y * w + x]) pixels.push(y * w + x);
  for (let changed = true; changed;) {
    changed = false;
    for (let pass = 0; pass < 2; pass++) {
      const out = [];
      for (const i of pixels) {
        const n = [a[i - w], a[i - w + 1], a[i + 1], a[i + w + 1], a[i + w], a[i + w - 1], a[i - 1], a[i - w - 1]];
        let count = 0, turns = 0;
        for (let k = 0; k < 8; k++) { count += n[k]; if (!n[k] && n[(k + 1) % 8]) turns++; }
        if (count < 2 || count > 6 || turns !== 1) continue;
        if (pass ? (n[0] && n[2] && n[6]) || (n[0] && n[4] && n[6]) : (n[0] && n[2] && n[4]) || (n[2] && n[4] && n[6])) continue;
        out.push(i);
      }
      if (out.length) { changed = true; for (const i of out) a[i] = 0; pixels = pixels.filter(i => a[i]); }
    }
  }
  return pixels;
}
const around = w => [-w, 1, w, -1, -w + 1, w + 1, w - 1, -w - 1];
/* do esqueleto de uma letra para traços: segue em frente nos cruzamentos e nunca volta atrás */
function strokesOf(pixels, w, minLen) {
  const left = new Set(pixels), all = new Set(pixels), out = [];
  const D = around(w), X = i => i % w, Y = i => (i / w) | 0;
  const near = (i, set) => D.map(d => i + d).filter(j => set.has(j));
  while (left.size) {
    /* começa numa ponta, a mais alta e à esquerda; numa volta fechada, no cimo */
    let start = null, best = 1e18;
    for (const i of left) { const score = (near(i, left).length <= 1 ? 0 : 1e9) + Y(i) + X(i) * .7; if (score < best) { best = score; start = i; } }
    const path = [start]; left.delete(start); let cur = start;
    for (;;) {
      const from = path[Math.max(0, path.length - 7)];
      let dx = X(cur) - X(from), dy = Y(cur) - Y(from);
      if (!dx && !dy) { dx = -1; dy = .5; }                 /* as voltas começam para a esquerda, como num «o» */
      const m = Math.hypot(dx, dy);
      let next = null, top = -1e9;
      const score = j => { const ex = X(j) - X(cur), ey = Y(j) - Y(cur); return (ex * dx + ey * dy) / (m * Math.hypot(ex, ey) || 1); };
      for (const j of near(cur, left)) if (score(j) > top) { top = score(j); next = j; }
      /* salta os píxeis soltos de um cruzamento */
      if (next === null) for (const d of D) for (const e of D) { const j = cur + d + e; if (left.has(j) && score(j) > top && score(j) > .5) { top = score(j); next = j; } }
      if (next === null) break;
      left.delete(next); path.push(next); cur = next;
    }
    /* fecha a junção ao traço de onde saiu */
    let joined = false;
    for (const [end, add] of [[path[0], "unshift"], [path[path.length - 1], "push"]]) {
      const j = near(end, all).find(j => !path.includes(j));
      if (j !== undefined) { joined = true; if (path.length > 2) path[add](j); }
    }
    out.push({ path, joined });
  }
  /* as sobras dos cruzamentos não contam; um ponto solto (no «i») conta */
  return out.filter(s => !s.joined || s.path.length >= minLen).map(({ path }) => {
    const pts = path.map(i => [X(i), Y(i)]);
    for (let r = 0; r < 3; r++) for (let k = 1; k < pts.length - 1; k++) pts[k] = [(pts[k - 1][0] + pts[k][0] * 2 + pts[k + 1][0]) / 4, (pts[k - 1][1] + pts[k][1] * 2 + pts[k + 1][1]) / 4];
    return pts;
  });
}
/* escreve uma palavra numa tela auxiliar, tal como está no ecrã */
function drawWord(ctx, u, x, y) {
  ctx.save();
  ctx.font = u.font; ctx.fillStyle = u.color; ctx.textBaseline = "alphabetic";
  const m = ctx.measureText(u.text);
  ctx.translate(x, y + (m.fontBoundingBoxAscent ? (u.h - m.fontBoundingBoxAscent - m.fontBoundingBoxDescent) / 2 + m.fontBoundingBoxAscent : u.h * .8));
  ctx.scale(m.width ? u.w / m.width : 1, 1);
  ctx.fillText(u.text, 0, 0);
  ctx.restore();
}
const MARGIN = 6;
/* prepara uma palavra: os traços do lápis e o instante em que cada píxel de tinta aparece.
   As distâncias vão em píxeis da tela (SCALE por cada píxel do ecrã). */
function planWord(u) {
  const w = Math.ceil((u.w + MARGIN * 2) * SCALE), h = Math.ceil((u.h + MARGIN * 2) * SCALE), N = w * h;
  const c = document.createElement("canvas"); c.width = w; c.height = h;
  const ctx = c.getContext("2d", { willReadFrequently: true });
  ctx.scale(SCALE, SCALE);
  drawWord(ctx, u, MARGIN, MARGIN);
  const data = ctx.getImageData(0, 0, w, h).data;
  const solid = new Uint8Array(N);
  for (let i = 0; i < N; i++) solid[i] = data[i * 4 + 3] > 80 ? 1 : 0;
  const skeleton = thin(solid.slice(), w, h), D = around(w);
  /* manchas que o afinar apagou (pontos pequenos) ficam com um ponto no meio */
  const seen = new Uint8Array(N), has = new Uint8Array(N);
  skeleton.forEach(i => { has[i] = 1; });
  for (let i = 0; i < N; i++) {
    if (!solid[i] || seen[i]) continue;
    const blob = [i]; seen[i] = 1;
    for (let k = 0; k < blob.length; k++) for (const d of D) { const j = blob[k] + d; if (solid[j] && !seen[j]) { seen[j] = 1; blob.push(j); } }
    if (!blob.some(j => has[j])) skeleton.push(blob[blob.length >> 1]);
  }
  /* onde começa cada letra */
  ctx.font = u.font;
  const full = ctx.measureText(u.text).width || 1, chars = [...u.text];
  const starts = chars.map((_, k) => (MARGIN + ctx.measureText(chars.slice(0, k).join("")).width * u.w / full) * SCALE);
  const byLetter = chars.map(() => []);
  for (const i of skeleton) { let k = 0; while (k < starts.length - 1 && i % w >= starts[k + 1] - 1) k++; byLetter[k].push(i); }
  const time = new Float32Array(N).fill(-1), seeds = [], strokes = [], size = u.size * SCALE;
  let t = 0, at = null;
  for (const px of byLetter) {
    if (!px.length) continue;
    const list = strokesOf(px, w, Math.round(size * .09));
    if (!list.length) continue;
    /* primeiro o corpo da letra, da esquerda para a direita; pontos, acentos e til no fim */
    const ys = list.flat().map(p => p[1]), top = Math.min(...ys), bottom = Math.max(...ys);
    const mark = s => Math.max(...s.map(p => p[1])) < top + (bottom - top) * .25 && s.length < size * .45 ? 1 : 0;
    const left = s => Math.min(...s.map(p => p[0]));
    list.sort((p, q) => mark(p) - mark(q) || left(p) - left(q) || p[0][1] - q[0][1]);
    for (const pts of list) {
      if (at) t += Math.min(size, Math.hypot(pts[0][0] - at[0], pts[0][1] - at[1])) * .35;
      const len = [0];
      for (let k = 1; k < pts.length; k++) len.push(len[k - 1] + Math.hypot(pts[k][0] - pts[k - 1][0], pts[k][1] - pts[k - 1][1]));
      const total = Math.max(len[len.length - 1], size * .08);
      strokes.push({ pts, len, total, t0: t });
      pts.forEach((p, k) => { const i = Math.round(p[1]) * w + Math.round(p[0]); if (time[i] < 0) { time[i] = t + len[k]; seeds.push(i); } });
      t += total; at = pts[pts.length - 1];
    }
  }
  for (let k = 0; k < seeds.length; k++) { const i = seeds[k]; for (const d of D) { const j = i + d; if (j >= 0 && j < N && time[j] < 0 && data[j * 4 + 3] > 6) { time[j] = time[i]; seeds.push(j); } } }
  const px = [];
  for (let i = 0; i < N; i++) if (data[i * 4 + 3] > 6) { if (time[i] < 0) time[i] = t; px.push(i); }
  px.sort((p, q) => time[p] - time[q]);
  return { w, h, data, strokes, total: Math.max(t, 2), px: Int32Array.from(px), t: Float32Array.from(px, i => time[i]) };
}
/* traços de fração e raízes: o lápis segue a própria linha */
function planPath(u) {
  const pts = u.path.map(([x, y]) => [(x + MARGIN) * SCALE, (y + MARGIN) * SCALE]), len = [0];
  for (let k = 1; k < pts.length; k++) len.push(len[k - 1] + Math.hypot(pts[k][0] - pts[k - 1][0], pts[k][1] - pts[k - 1][1]));
  const total = Math.max(len[len.length - 1], 2);
  return { w: Math.ceil((u.w + MARGIN * 2) * SCALE), h: Math.ceil((u.h + MARGIN * 2) * SCALE), strokes: [{ pts, len, total, t0: 0 }], total };
}
/* onde está a ponta do lápis no instante d (e se vai no ar, entre dois traços) */
function tipAt(plan, d, from) {
  let s = from;
  while (s < plan.strokes.length - 1 && plan.strokes[s + 1].t0 <= d) s++;
  const S = plan.strokes[s];
  if (!S) return { s: 0, x: plan.w / 2, y: plan.h / 2 };
  const along = d - S.t0, next = plan.strokes[s + 1];
  if (along > S.total && next) {
    const f = ease(Math.min(1, (along - S.total) / Math.max(1, next.t0 - S.t0 - S.total))), A = S.pts[S.pts.length - 1], B = next.pts[0];
    return { s, x: A[0] + (B[0] - A[0]) * f, y: A[1] + (B[1] - A[1]) * f - Math.sin(f * Math.PI) * 5 * SCALE };
  }
  let k = 1;
  while (k < S.len.length - 1 && S.len[k] < along) k++;
  const A = S.pts[k - 1] || S.pts[0], B = S.pts[k] || A, f = Math.max(0, Math.min(1, (along - S.len[k - 1]) / ((S.len[k] - S.len[k - 1]) || 1)));
  return { s, x: A[0] + (B[0] - A[0]) * f, y: A[1] + (B[1] - A[1]) * f };
}
/* palavras, traços de fração e raízes de um elemento, pela ordem em que se escrevem */
function pieces(node) {
  const field = !!node.shadowRoot, root = node.shadowRoot || node, box = node.getBoundingClientRect(), units = [], range = document.createRange();
  const rel = r => ({ x: r.left - box.left, y: r.top - box.top, w: r.width, h: r.height });
  const place = (u, el) => {
    /* numerador, traço e denominador escrevem-se juntos, por esta ordem */
    const frac = el.closest(".mfrac"), bar = frac?.querySelector(".frac-line");
    if (frac && bar) {
      const f = rel(frac.getBoundingClientRect()), b = bar.getBoundingClientRect().top - box.top;
      u.key = f.x; u.mid = f.y + f.h / 2; u.sub = u.path && el === bar ? 1 : u.y + u.h / 2 < b ? 0 : 2;
    } else { u.key = u.x; u.mid = u.y + u.h / 2; u.sub = 0; }
    units.push(u);
  };
  const walk = document.createTreeWalker(root, NodeFilter.SHOW_TEXT, { acceptNode: t => !t.textContent.trim() || t.parentElement?.closest(".katex-mathml, style, script") ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT });
  while (walk.nextNode()) {
    const t = walk.currentNode, el = t.parentElement;
    if (!el) continue;
    const cs = getComputedStyle(el);
    if (cs.visibility === "hidden") continue;
    const font = `${cs.fontStyle} ${cs.fontWeight} ${cs.fontSize} ${cs.fontFamily}`, size = parseFloat(cs.fontSize);
    for (const m of t.textContent.matchAll(/[^\s\u200b]+/g)) {
      range.setStart(t, m.index); range.setEnd(t, m.index + m[0].length);
      const r = range.getClientRects()[0];
      if (!r || r.width < 1 || r.height < 6 || r.right <= box.left || r.left >= box.right) continue;
      /* contas a lápis, títulos a caneta vermelha, texto a caneta azul */
    const tool = el.closest(".katex, math-field") || field ? "lapis" : el.closest("h1, h2, h3, summary, .answer b, .s1") ? "vermelha" : "azul";
    place({ text: m[0], font, size, color: cs.color, tool, ...rel(r) }, el);
    }
  }
  root.querySelectorAll(".katex .frac-line, .katex .overline-line").forEach(el => {
    const r = rel(el.getBoundingClientRect()), cs = getComputedStyle(el), width = Math.max(1, parseFloat(cs.borderBottomWidth));
    place({ ...r, tool: "lapis", color: cs.color, width, path: [[0, r.h - width / 2], [r.w, r.h - width / 2]] }, el);
  });
  root.querySelectorAll(".katex .sqrt .hide-tail").forEach(el => {
    const r = rel(el.getBoundingClientRect()), k = r.h;
    place({ ...r, tool: "lapis", color: getComputedStyle(el).color, width: 1.3, path: [[0, k * .62], [Math.min(3, k * .12), k * .55], [Math.min(k * .3, 7), k - 1], [Math.min(k * .55, 14), 1], [r.w, 1]] }, el);
  });
  const gap = (parseFloat(getComputedStyle(node).lineHeight) || 28) * .6;
  units.sort((a, b) => a.mid - b.mid);
  let line = 0, mid = null;
  for (const u of units) { if (mid !== null && u.mid - mid >= gap) line++; u.line = line; mid = u.mid; }
  return units.sort((a, b) => a.line - b.line || a.key - b.key || a.sub - b.sub || a.x - b.x);
}
/* escreve o elemento; devolve uma função que interrompe (e mostra tudo) */
function write(node, done, { quick = false } = {}) {
  /* enquanto a página se escreve, o resto espera a vez */
  if (PAGE.busy && node.closest("#main")) {
    let cancel = null;
    node.classList.add("writing");
    const forget = PAGE.then(() => { if (node.isConnected) cancel = write(node, done, { quick }); });
    return () => { forget(); cancel?.(); node.classList.remove("writing"); };
  }
  const field = node.tagName === "MATH-FIELD";
  if (field) node.style.color = "";
  node.classList.remove("writing");
  const units = CALM.matches ? [] : pieces(node);
  if (!units.length) { done?.(); return () => {}; }
  /* tudo o que é pesado faz-se antes de o lápis começar a mexer */
  const plans = units.map(u => u.path ? planPath(u) : planWord(u));
  node.classList.add("writing"); if (field) node.style.color = "transparent";
  const dialog = node.closest("dialog"), host = dialog || document.body;
  const layer = document.createElement("div");
  layer.className = "inklayer"; host.appendChild(layer);
  const pen = pencil(host);
  let place = "", left = 0, top = 0;
  const moveLayer = () => {
    const r = node.getBoundingClientRect();
    if (!dialog) { left = r.left + scrollX; top = r.top + scrollY; }
    else {
      const d = dialog.getBoundingClientRect();
      left = r.left - d.left - dialog.clientLeft + dialog.scrollLeft; top = r.top - d.top - dialog.clientTop + dialog.scrollTop;
    }
    const at = `translate(${left}px, ${top}px)`;
    if (at !== place) layer.style.transform = place = at;
  };
  /* píxeis do ecrã por milissegundo; textos longos escrevem-se um pouco mais depressa */
  const total = plans.reduce((s, p) => s + p.total, 0) / SCALE;
  const speed = Math.max(.47 / slow(), total / (quick ? 3000 : 3400 * slow())) * SCALE;
  let index = 0, clock = 0, cur = null, raf = 0, tip = null, before = null, marking = null;
  const marks = [...node.querySelectorAll("b, strong")].filter(el => !el.closest(".facts, .kgroup, .calclink"));
  const end = () => {
    marking?.(); marking = null;
    cancelAnimationFrame(raf); layer.remove(); pen.remove();
    node.classList.remove("writing"); if (field) node.style.color = "";
  };
  const open = () => {
    const u = units[index], plan = plans[index];
    const c = document.createElement("canvas"); c.width = plan.w; c.height = plan.h;
    c.style.cssText = `left:${u.x - MARGIN}px;top:${u.y - MARGIN}px;width:${plan.w / SCALE}px;height:${plan.h / SCALE}px`;
    layer.appendChild(c);
    const ctx = c.getContext("2d");
    if (u.path) { ctx.strokeStyle = u.color; ctx.lineWidth = u.width * SCALE; }
    return { u, plan, ctx, out: u.path ? null : ctx.createImageData(plan.w, plan.h), n: 0, s: 0 };
  };
  /* revela a tinta até ao instante d, mexendo só no que é novo */
  const ink = (w, d) => {
    const { plan, ctx, out } = w;
    if (w.u.path) {
      const { pts, len } = plan.strokes[0], p = tipAt(plan, d, 0);
      ctx.clearRect(0, 0, plan.w, plan.h); ctx.beginPath(); ctx.moveTo(...pts[0]);
      for (let k = 1; k < pts.length && len[k] <= d; k++) ctx.lineTo(...pts[k]);
      ctx.lineTo(p.x, p.y); ctx.stroke();
      return;
    }
    const src = plan.data;
    let x0 = plan.w, x1 = -1, y0 = plan.h, y1 = -1;
    for (; w.n < plan.px.length && plan.t[w.n] <= d; w.n++) {
      const i = plan.px[w.n], o = i * 4, x = i % plan.w, y = (i / plan.w) | 0;
      out.data[o] = src[o]; out.data[o + 1] = src[o + 1]; out.data[o + 2] = src[o + 2]; out.data[o + 3] = src[o + 3];
      if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
    }
    if (x1 >= 0) ctx.putImageData(out, 0, 0, x0, y0, x1 - x0 + 1, y1 - y0 + 1);
  };
  const frame = now => {
    if (!node.isConnected) return end();
    const dt = before === null ? 16 : Math.min(40, now - before); before = now;
    let budget = speed * dt;
    moveLayer();
    while (index < units.length) {
      cur ||= open();
      const rest = cur.plan.total - clock;
      if (budget < rest) { clock += budget; break; }
      budget -= rest; ink(cur, cur.plan.total); index++; cur = null; clock = 0;
    }
    if (index >= units.length) {
      end();
      /* no fim passa o marca-texto pelo que é importante */
      marking = highlight(marks, host, slow(), () => { marking = null; done?.(); });
      return;
    }
    pen.use(cur.u.tool);
    ink(cur, clock);
    const p = tipAt(cur.plan, clock, cur.s); cur.s = p.s;
    const x = left + cur.u.x - MARGIN + p.x / SCALE, y = top + cur.u.y - MARGIN + p.y / SCALE;
    const f = 1 - Math.exp(-dt / 14);
    tip = tip ? [tip[0] + (x - tip[0]) * f, tip[1] + (y - tip[1]) * f] : [x, y];
    pen.at(tip[0], tip[1]);
    if (!dialog) followPen(y);
    raf = requestAnimationFrame(frame);
  };
  raf = requestAnimationFrame(frame);
  return end;
}
/* vários elementos, um a seguir ao outro */
function writeAll(nodes) {
  const list = [...nodes];
  if (CALM.matches) return;
  list.forEach(n => n.classList.add("writing"));
  const next = () => { const n = list.shift(); if (n) write(n, next); };
  next();
}
/* ---------- a página inteira, escrita linha a linha quando se abre ---------- */
const PAGE = {
  busy: false, waiting: [], end: null,
  then(f) {
    if (!this.busy) { f(); return () => {}; }
    this.waiting.push(f);
    return () => { const i = this.waiting.indexOf(f); if (i >= 0) this.waiting.splice(i, 1); };
  },
  /* antes de montar a página: o que ela pedir para animar fica à espera */
  hold() { this.end?.(false); this.waiting = []; this.busy = !CALM.matches && !(typeof lighten === "function" && lighten("lapis")); }
};
/* onde há texto, em linhas, só no que está à vista */
function textLines(root) {
  const found = [], add = r => { if (r.width > 1 && r.height > 4 && r.bottom > 0 && r.top < innerHeight) found.push(r); };
  const walk = document.createTreeWalker(root, NodeFilter.SHOW_TEXT), range = document.createRange();
  for (let node; (node = walk.nextNode());) {
    if (!node.textContent.trim() || node.parentElement.closest(".katex, .plot, math-field, button")) continue;
    range.selectNodeContents(node);
    for (const r of range.getClientRects()) add(r);
  }
  root.querySelectorAll(".katex, math-field, button, input").forEach(el => add(el.getBoundingClientRect()));
  found.sort((a, b) => a.top - b.top);
  const lines = [];
  for (const r of found) {
    const last = lines[lines.length - 1];
    if (last && r.top < last.bottom - Math.min(8, r.height / 2) && r.bottom - last.top < 90) {
      last.bottom = Math.max(last.bottom, r.bottom); last.left = Math.min(last.left, r.left); last.right = Math.max(last.right, r.right);
    } else lines.push({ top: r.top, bottom: r.bottom, left: r.left, right: r.right });
  }
  return lines;
}
function writePage(root) {
  if (!PAGE.busy) return;
  /* recorta-se o conteúdo, não a folha de papel */
  const parts = [...root.children];
  const hide = () => parts.forEach(p => { p.style.clipPath = "inset(0 0 100% 0)"; });
  hide();
  let raf = 0, pen = null, last = null;
  const gaps = [];
  const skip = () => PAGE.end?.();
  const events = ["pointerdown", "wheel", "touchmove", "keydown"];
  const timer = setTimeout(() => {
    const base = root.getBoundingClientRect();
    const lines = textLines(root).map(l => ({ top: l.top - base.top, bottom: l.bottom - base.top, left: l.left - base.left, right: l.right - base.left }));
    if (!lines.length) return skip();
    const time = Math.max(700, Math.min(3600, lines.length * 150)) * slow() / SPEEDS.normal;
    pen = pencil(document.body);
    let start = null;
    const frame = now => {
      if (!root.isConnected) return skip();
      start ??= now;
      if (last !== null) gaps.push(now - last);
      last = now;
      const at = Math.min(1, (now - start) / time) * lines.length, i = Math.min(lines.length - 1, at | 0), f = Math.min(1, at - i), l = lines[i];
      const top = i ? lines[i - 1].bottom : -40, bottom = l.bottom + 3, x = l.left + (l.right - l.left) * f;
      const r = root.getBoundingClientRect();
      for (const p of parts) {
        const q = p.getBoundingClientRect(), t = r.top + top - q.top, b = r.top + bottom - q.top, px = r.left + x - q.left;
        p.style.clipPath = `polygon(-60px -999px, 200% -999px, 200% ${t}px, ${px}px ${t}px, ${px}px ${b}px, -60px ${b}px)`;
      }
      const wave = Math.abs((x / 9) % 2 - 1);
      pen.at(r.left + scrollX + x, r.top + scrollY + l.top + (l.bottom - l.top) * (.35 + .4 * wave));
      if (at >= lines.length) { if (!document.hidden) judgeMotion("lapis", gaps); return skip(); }
      raf = requestAnimationFrame(frame);
    };
    raf = requestAnimationFrame(frame);
  }, 60);
  events.forEach(e => addEventListener(e, skip, { capture: true, passive: true }));
  PAGE.end = (run = true) => {
    PAGE.end = null; PAGE.busy = false;
    clearTimeout(timer); cancelAnimationFrame(raf); pen?.remove(); parts.forEach(p => { p.style.clipPath = ""; });
    events.forEach(e => removeEventListener(e, skip, { capture: true }));
    const list = PAGE.waiting.splice(0);
    if (run) list.forEach(f => f());
  };
}
