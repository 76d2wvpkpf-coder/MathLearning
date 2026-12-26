"use strict";
/* O lápis: desenha cada palavra seguindo o traço das letras e acompanha os gráficos.
   Para cada palavra calcula-se o «esqueleto» (a linha do meio do traço); o lápis percorre-o
   e a tinta aparece por onde ele passa. */
const CALM = window.matchMedia("(prefers-reduced-motion: reduce)");
const PENCIL = `<svg viewBox="0 0 64 64" width="56" height="56" aria-hidden="true"><path d="M2 62L9 43L21 55Z" fill="#ecd0a4"/><path d="M2 62L5 54L10 59Z" fill="#2b2b33"/><path d="M9 43L44 8L56 20L21 55Z" fill="#f4b71f"/><path d="M9 43L44 8L48 12L13 47Z" fill="#ffd04a"/><path d="M44 8L49 3L61 15L56 20Z" fill="#b9bfca"/><path d="M49 3L52 1Q55 -1 58 2L62 6Q65 9 63 12L61 15Z" fill="#e8807d"/></svg>`;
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
function pencil(host) {
  const p = document.createElement("span");
  p.className = "pencil"; p.innerHTML = PENCIL; host.appendChild(p);
  /* a ponta do lápis fica em (x, y); inclina-se um pouco com o movimento */
  let tilt = 0, last = null;
  p.at = (x, y, lift = 0) => {
    if (last !== null) tilt += (Math.max(-12, Math.min(12, (x - last) * 2.5)) - tilt) * .15;
    last = x;
    p.style.transform = `translate(${x - 2}px, ${y - 54 - lift}px) rotate(${tilt}deg)`;
  };
  return p;
}
/* a folha acompanha o lápis, devagar, até o utilizador mexer no scroll */
let FOLLOW = false;
["wheel", "touchmove", "mousedown", "keydown"].forEach(e => addEventListener(e, () => { FOLLOW = false; }, { passive: true }));
function followPen(pageY) {
  const limit = scrollY + innerHeight * .68;
  if (FOLLOW && pageY > limit) scrollTo({ top: scrollY + Math.max(1, (pageY - limit) * .08), behavior: "instant" });
}

/* ---------- do que está no ecrã para traços ---------- */
const SCALE = 2;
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
/* percorre o esqueleto como quem escreve: da esquerda para a direita, seguindo as curvas */
function strokesFrom(a, w, pixels) {
  const left = new Set(pixels), strokes = [];
  const AROUND = [-w, -w + 1, 1, w + 1, w, w - 1, -1, -w - 1];
  const xy = i => [i % w, Math.floor(i / w)];
  const free = i => AROUND.map(d => i + d).filter(j => left.has(j));
  const order = [...pixels].sort((p, q) => (p % w + p / w / w * .3) - (q % w + q / w / w * .3));
  let first = 0;
  while (left.size) {
    while (!left.has(order[first])) first++;
    let start = order[first];
    /* de preferência começa numa ponta do traço */
    for (let k = first; k < order.length && order[k] % w <= order[first] % w + 7; k++) if (left.has(order[k]) && free(order[k]).length === 1) { start = order[k]; break; }
    left.delete(start);
    const path = [start];
    let dx = 1, dy = 0, cur = start;
    for (;;) {
      let next = null, best = -Infinity;
      const [cx, cy] = xy(cur);
      for (const j of free(cur)) {
        const [x, y] = xy(j), score = ((x - cx) * dx + (y - cy) * dy) / Math.hypot(x - cx, y - cy);
        if (score > best) { best = score; next = j; }
      }
      if (next === null) {
        /* sem saída: volta atrás por cima do traço até à bifurcação mais próxima */
        let back = -1;
        for (let k = path.length - 2; k >= 0 && k >= path.length - 40; k--) if (free(path[k]).length) { back = k; break; }
        if (back < 0) break;
        for (let k = path.length - 2; k >= back; k--) path.push(path[k]);
        cur = path[path.length - 1];
        continue;
      }
      const [nx, ny] = xy(next);
      dx = dx * .65 + (nx - cx) * .35; dy = dy * .65 + (ny - cy) * .35;
      const n = Math.hypot(dx, dy) || 1; dx /= n; dy /= n;
      left.delete(next); path.push(next); cur = next;
    }
    strokes.push(path.filter((_, k) => k % 2 === 0 || k === path.length - 1).map(i => [(i % w) / SCALE, Math.floor(i / w) / SCALE]));
  }
  return strokes;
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
function skeleton(u) {
  const w = Math.ceil((u.w + MARGIN * 2) * SCALE), h = Math.ceil((u.h + MARGIN * 2) * SCALE);
  const c = document.createElement("canvas"); c.width = w; c.height = h;
  const ctx = c.getContext("2d", { willReadFrequently: true });
  ctx.scale(SCALE, SCALE);
  drawWord(ctx, { ...u, color: "#000" }, MARGIN, MARGIN);
  const data = ctx.getImageData(0, 0, w, h).data, a = new Uint8Array(w * h);
  for (let i = 0; i < w * h; i++) a[i] = data[i * 4 + 3] > 90 ? 1 : 0;
  return strokesFrom(a, w, thin(a, w, h)).map(s => s.map(([x, y]) => [x - MARGIN, y - MARGIN]));
}
/* palavras, traços de fração e raízes de um elemento, pela ordem em que se escrevem */
function pieces(node) {
  const root = node.shadowRoot || node, box = node.getBoundingClientRect(), units = [], range = document.createRange();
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
      place({ text: m[0], font, size, color: cs.color, ...rel(r) }, el);
    }
  }
  root.querySelectorAll(".katex .frac-line, .katex .overline-line").forEach(el => {
    const r = rel(el.getBoundingClientRect()), cs = getComputedStyle(el), width = Math.max(1, parseFloat(cs.borderBottomWidth));
    place({ ...r, color: cs.color, width, path: [[0, r.h - width / 2], [r.w, r.h - width / 2]] }, el);
  });
  root.querySelectorAll(".katex .sqrt .hide-tail").forEach(el => {
    const r = rel(el.getBoundingClientRect()), k = r.h;
    place({ ...r, color: getComputedStyle(el).color, width: 1.3, path: [[0, k * .62], [Math.min(3, k * .12), k * .55], [Math.min(k * .3, 7), k - 1], [Math.min(k * .55, 14), 1], [r.w, 1]] }, el);
  });
  const gap = (parseFloat(getComputedStyle(node).lineHeight) || 28) * .6;
  units.sort((a, b) => a.mid - b.mid);
  let line = 0, mid = null;
  for (const u of units) { if (mid !== null && u.mid - mid >= gap) line++; u.line = line; mid = u.mid; }
  return units.sort((a, b) => a.line - b.line || a.key - b.key || a.sub - b.sub || a.x - b.x);
}
/* comprimento de cada traço, contando um salto curto no ar entre traços */
function measure(u, from) {
  const steps = [];
  let at = from, length = 0;
  for (const s of u.path ? [u.path] : skeleton(u)) {
    s.forEach(([x, y], k) => {
      const p = [u.x + x, u.y + y];
      const d = at ? Math.hypot(p[0] - at[0], p[1] - at[1]) : 0;
      length += k ? d : Math.min(d, 60) * .3;
      steps.push({ x, y, move: !k, length }); at = p;
    });
  }
  return { steps, length: Math.max(length, 2), end: at };
}
/* escreve o elemento; devolve uma função que interrompe (e mostra tudo) */
function write(node, done, { quick = false } = {}) {
  const field = node.tagName === "MATH-FIELD";
  if (field) node.style.color = "";
  node.classList.remove("writing");
  const units = CALM.matches ? [] : pieces(node);
  if (!units.length) { done?.(); return () => {}; }
  node.classList.add("writing"); if (field) node.style.color = "transparent";
  const dialog = node.closest("dialog"), host = dialog || document.body;
  const pad = 14, ratio = window.devicePixelRatio || 1;
  const layer = () => { const c = document.createElement("canvas"); return [c, c.getContext("2d")]; };
  const [view, vctx] = layer(), [ink, ictx] = layer(), [word, wctx] = layer();
  const size = node.getBoundingClientRect(), W = size.width + pad * 2, H = size.height + pad * 2;
  [view, ink].forEach(c => { c.width = W * ratio; c.height = H * ratio; });
  view.className = "inklayer"; view.style.width = W + "px"; view.style.height = H + "px";
  host.appendChild(view);
  const pen = pencil(host);
  const origin = () => {
    const r = node.getBoundingClientRect();
    if (!dialog) return [r.left + scrollX, r.top + scrollY];
    const d = dialog.getBoundingClientRect();
    return [r.left - d.left - dialog.clientLeft + dialog.scrollLeft, r.top - d.top - dialog.clientTop + dialog.scrollTop];
  };
  /* px por milissegundo; textos longos escrevem-se um pouco mais depressa */
  const total = units.reduce((s, u) => s + (u.path ? u.w : u.w * 3.4), 0);
  const speed = Math.max((quick ? 1.6 : 1.3) / slow(), total / (quick ? 3000 : 2800 * slow()));
  const full = (ctx, u) => {
    if (!u.path) return drawWord(ctx, u, u.x + pad, u.y + pad);
    ctx.strokeStyle = u.color; ctx.lineWidth = u.width; ctx.beginPath(); u.path.forEach(([x, y], k) => ctx[k ? "lineTo" : "moveTo"](u.x + pad + x, u.y + pad + y)); ctx.stroke();
  };
  let index = 0, done_ = 0, current = null, previous = null, raf = 0, tip = null;
  ictx.setTransform(ratio, 0, 0, ratio, 0, 0);
  const end = () => {
    cancelAnimationFrame(raf); view.remove(); pen.remove();
    node.classList.remove("writing"); if (field) node.style.color = "";
  };
  /* traça o caminho até à distância d e devolve a posição da ponta */
  const trace = (ctx, steps, d, ox, oy) => {
    let last = null;
    ctx.beginPath();
    for (const s of steps) {
      if (s.length > d) {
        if (last && !s.move) { const t = (d - last.length) / (s.length - last.length || 1), x = last.x + (s.x - last.x) * t, y = last.y + (s.y - last.y) * t; ctx.lineTo(ox + x, oy + y); return { x, y, air: false }; }
        return { x: s.x, y: s.y, air: true };
      }
      if (s.move) { ctx.moveTo(ox + s.x, oy + s.y); ctx.lineTo(ox + s.x + .1, oy + s.y); } else ctx.lineTo(ox + s.x, oy + s.y);
      last = s;
    }
    return last && { x: last.x, y: last.y, air: false };
  };
  let before = null;
  const frame = now => {
    if (!node.isConnected) return end();
    let budget = speed * Math.min(40, before === null ? 16 : now - before); before = now;
    const prepared = performance.now();
    while (index < units.length) {
      const u = units[index];
      if (!current) { current = measure(u, previous); done_ = 0; }
      if (done_ + budget < current.length) { done_ += budget; break; }
      budget -= current.length - done_;
      full(ictx, u); previous = current.end; current = null; index++;
      if (performance.now() - prepared > 10) break;
    }
    vctx.setTransform(1, 0, 0, 1, 0, 0); vctx.clearRect(0, 0, view.width, view.height); vctx.drawImage(ink, 0, 0);
    const [left, top] = origin();
    view.style.left = left - pad + "px"; view.style.top = top - pad + "px";
    if (index >= units.length) { end(); done?.(); return; }
    const u = units[index];
    if (current) {
      const brush = u.path ? u.width + .6 : Math.max(3.4, u.size * .24);
      const ww = Math.ceil((u.w + MARGIN * 2) * ratio), wh = Math.ceil((u.h + MARGIN * 2) * ratio);
      if (word.width !== ww || word.height !== wh) { word.width = ww; word.height = wh; }
      wctx.setTransform(ratio, 0, 0, ratio, 0, 0); wctx.globalCompositeOperation = "source-over"; wctx.clearRect(0, 0, ww, wh);
      wctx.strokeStyle = u.color; wctx.lineWidth = brush; wctx.lineCap = "round"; wctx.lineJoin = "round";
      const p = trace(wctx, current.steps, done_, MARGIN, MARGIN);
      wctx.stroke();
      if (!u.path) { wctx.globalCompositeOperation = "source-in"; drawWord(wctx, u, MARGIN, MARGIN); }
      vctx.drawImage(word, Math.round((u.x + pad - MARGIN) * ratio), Math.round((u.y + pad - MARGIN) * ratio));
      if (p) {
        const x = left + u.x + p.x, y = top + u.y + p.y;
        tip = tip ? [tip[0] + (x - tip[0]) * .6, tip[1] + (y - tip[1]) * .6] : [x, y];
        pen.at(tip[0], tip[1], p.air ? 3 : 0);
        if (!dialog) followPen(y);
      }
    }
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
