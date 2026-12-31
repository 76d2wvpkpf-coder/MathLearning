"use strict";
/* ---------- números ---------- */
function fmt(n, d = 3) {
  if (!isFinite(n)) return Number.isNaN(n) ?  tr("indefinido") : (n > 0 ? "+∞" : "−∞");
  let v = Number(n.toFixed(d));
  if (Object.is(v, -0)) v = 0;
  return String(v).replace(".", DEC).replace("-", "−");
}
/* número para LaTeX */
function T(n, d = 3) { return fmt(n, d).replace("−", "-").replace(",", "{,}").replace("+∞", "+\\infty").replace("-∞", "-\\infty"); }
/* número entre parênteses quando negativo */
function P(n) { return n < 0 ? `(${T(n)})` : T(n); }
/* "+ 3" ou "- 3" */
function S(n) { return n < 0 ? `- ${T(-n)}` : `+ ${T(n)}`; }
function gcd(a, b) { a = Math.abs(a); b = Math.abs(b); while (b) [a, b] = [b, a % b]; return a || 1; }
function frac(p, q) {
  if (q < 0) { p = -p; q = -q; }
  const g = gcd(p, q); p /= g; q /= g;
  return q === 1 ? T(p) : `${p < 0 ? "-" : ""}\\frac{${Math.abs(p)}}{${q}}`;
}
/* coeficientes do grau mais alto para o mais baixo */
function poly(cs, x = "x") {
  const n = cs.length - 1; let out = "";
  cs.forEach((c, i) => {
    if (!c) return;
    const g = n - i, a = Math.abs(c);
    const coef = (a === 1 && g > 0) ? "" : T(a);
    const v = g === 0 ? "" : g === 1 ? x : `${x}^{${g}}`;
    out += out ? (c < 0 ? " - " : " + ") : (c < 0 ? "-" : "");
    out += coef + v;
  });
  return out || "0";
}
function parseNum(s) {
  s = String(s).trim().replace(/−/g, "-").replace(/,/g, ".");
  const f = s.match(/^(-?\d*\.?\d+)\s*\/\s*(-?\d*\.?\d+)$/);
  if (f) return Number(f[1]) / Number(f[2]);
  return /^-?(\d+\.?\d*|\.\d+)$/.test(s) ? Number(s) : NaN;
}
const rint = (a, b) => a + Math.floor(Math.random() * (b - a + 1));
const rnz = (a, b) => { let v = 0; while (!v) v = rint(a, b); return v; };
const pick = arr => arr[rint(0, arr.length - 1)];
const shuffle = a => { a = a.slice(); for (let i = a.length - 1; i > 0; i--) { const j = rint(0, i); [a[i], a[j]] = [a[j], a[i]]; } return a; };

/* ---------- leitor de expressões (sem eval) ---------- */
const FUNS = { sin: Math.sin, sen: Math.sin, cos: Math.cos, tan: Math.tan, tg: Math.tan, ln: Math.log, log: Math.log10, sqrt: Math.sqrt, raiz: Math.sqrt, abs: Math.abs, exp: Math.exp };
function compile(src) {
  const s = String(src).toLowerCase().replace(/−/g, "-").replace(/π/g, "pi").replace(/·|×/g, "*").replace(/÷/g, "/").replace(/²/g, "^2").replace(/³/g, "^3").replace(/√/g, "sqrt").replace(/(\d),(\d)/g, "$1.$2");
  const tk = []; const re = /\s*(\d+\.?\d*|\.\d+|sqrt|raiz|sin|sen|cos|tan|tg|ln|log|abs|exp|pi|x|e|[-+*/^()|])/y;
  let m, pos = 0;
  while (pos < s.trimEnd().length) { re.lastIndex = pos; m = re.exec(s); if (!m) throw new Error( tr`Não reconheço «${s.slice(pos).trim().slice(0, 8)}».`); tk.push(m[1]); pos = re.lastIndex; }
  if (!tk.length) throw new Error( tr("Escreve uma expressão, por exemplo x^2 - 4."));
  let i = 0, bars = 0;
  const peek = () => tk[i];
  const need = t => { if (tk[i++] !== t) throw new Error( tr`Falta «${t}».`); };
  const starts = t => t !== undefined && (/^[\d.a-z(]/.test(t) || (t === "|" && !bars));
  function expr() { let a = term(); while (peek() === "+" || peek() === "-") { const op = tk[i++], b = term(), l = a; a = op === "+" ? x => l(x) + b(x) : x => l(x) - b(x); } return a; }
  function term() {
    let a = unary();
    for (;;) {
      const t = peek(), l = a;
      if (t === "*") { i++; const b = unary(); a = x => l(x) * b(x); }
      else if (t === "/") { i++; const b = unary(); a = x => l(x) / b(x); }
      else if (starts(t)) { const b = power(); a = x => l(x) * b(x); }
      else return a;
    }
  }
  function unary() { if (peek() === "-") { i++; const a = unary(); return x => -a(x); } if (peek() === "+") { i++; return unary(); } return power(); }
  function power() { const b = primary(); if (peek() === "^") { i++; const e = unary(); return x => Math.pow(b(x), e(x)); } return b; }
  function primary() {
    const t = tk[i++];
    if (t === undefined) throw new Error( tr("A expressão está incompleta."));
    if (/^[\d.]/.test(t)) { const v = Number(t); return () => v; }
    if (t === "x") return x => x;
    if (t === "pi") return () => Math.PI;
    if (t === "e") return () => Math.E;
    if (t === "(") { const a = expr(); need(")"); return a; }
    if (t === "|") { bars++; const a = expr(); need("|"); bars--; return x => Math.abs(a(x)); }
    if (FUNS[t]) { const f = FUNS[t]; need("("); const a = expr(); need(")"); return x => f(a(x)); }
    throw new Error( tr`«${t}» está num sítio inesperado.`);
  }
  const f = expr();
  if (i < tk.length) throw new Error( tr`Sobra «${tk[i]}» no fim.`);
  return f;
}
const deriv = (f, x, h = 1e-5) => (f(x + h) - f(x - h)) / (2 * h);
function simpson(f, a, b, n = 2000) {
  const h = (b - a) / n; let s = f(a) + f(b);
  for (let i = 1; i < n; i++) s += f(a + i * h) * (i % 2 ? 4 : 2);
  return s * h / 3;
}

/* ---------- gráficos ---------- */
const PLOTS = new Set();
const TRACE = 3200;
const css = n => getComputedStyle(document.documentElement).getPropertyValue(n).trim();
function niceStep(span, px) { const raw = span / Math.max(2, px / 70), p = 10 ** Math.floor(Math.log10(raw)), r = raw / p; return (r < 1.5 ? 1 : r < 3.5 ? 2 : r < 7.5 ? 5 : 10) * p; }

/* desenha num canvas já dimensionado; devolve as transformações */
/* onde a curva corta o eixo dos x, entre a e b (inclui raízes duplas e o começo do domínio) */
function zerosOf(f, a, b, n) {
  const out = [], step = (b - a) / n, add = x => { if (!out.some(z => Math.abs(z - x) < step * 2)) out.push(Math.abs(x) < 1e-7 ? 0 : x); };
  const small = x => Math.abs(f(x)) < 1e-5;
  let p = a - step, fp = f(p), x = a, fx = f(x);
  for (let i = 0; i <= n && out.length < 24; i++) {
    const q = a + (i + 1) * step, fq = f(q);
    if (fx === 0) { if (fp !== 0 || fq !== 0) add(x); }
    else if (isFinite(fx) && isFinite(fq) && fx * fq < 0) {
      let l = x, r = q, fl = fx;
      for (let k = 0; k < 50; k++) { const m = (l + r) / 2, fm = f(m); if (fl * fm <= 0) r = m; else { l = m; fl = fm; } }
      if (small((l + r) / 2)) add((l + r) / 2); /* um salto (assíntota) não é um zero */
    } else if (isFinite(fp) && isFinite(fq) && fp * fx > 0 && fx * fq > 0 && Math.abs(fx) < Math.abs(fp) && Math.abs(fx) <= Math.abs(fq)) {
      let l = p, r = q;
      for (let k = 0; k < 60; k++) { const u = l + (r - l) / 3, v = r - (r - l) / 3; if (Math.abs(f(u)) < Math.abs(f(v))) r = v; else l = u; }
      if (small((l + r) / 2)) add((l + r) / 2);
    } else if (isFinite(fx) !== isFinite(fq)) {
      let inside = isFinite(fx) ? x : q, outside = isFinite(fx) ? q : x;
      for (let k = 0; k < 50; k++) { const m = (inside + outside) / 2; if (isFinite(f(m))) inside = m; else outside = m; }
      if (Math.abs(f(inside)) < 1e-4) add(Math.round(inside * 1e6) / 1e6);
    }
    p = x; fp = fx; x = q; fx = fq;
  }
  return out;
}
/* texto sobre um fundo de papel, para se ler por cima da grelha */
function tag(ctx, text, x, y, color) {
  const m = ctx.measureText(text).width, left = ctx.textAlign === "right" ? x - m : ctx.textAlign === "center" ? x - m / 2 : x;
  const top = ctx.textBaseline === "bottom" ? y - 15 : ctx.textBaseline === "middle" ? y - 8 : y;
  ctx.fillStyle = css("--card"); ctx.globalAlpha = .9; ctx.fillRect(left - 3, top - 1, m + 6, 18); ctx.globalAlpha = 1;
  ctx.fillStyle = color; ctx.fillText(text, x, y);
}
/* tracejados do vértice até cada eixo, com o valor escrito junto ao eixo */
function guides(ctx, X, Y, w, h, p, done = 1) {
  const px = X(p.x), py = Y(p.y), ax = X(0), ay = Y(0), col = css("--blue");
  const dot = (x, y) => { ctx.beginPath(); ctx.arc(x, y, 4, 0, 7); ctx.fillStyle = col; ctx.fill(); };
  const down = Math.min(1, done * 2), across = Math.max(0, done * 2 - 1);
  let tip = null;
  ctx.save(); ctx.strokeStyle = col; ctx.lineWidth = 1.8; ctx.setLineDash([7, 5]);
  const dash = (x, y) => { ctx.beginPath(); ctx.moveTo(px, py); ctx.lineTo(x, y); ctx.stroke(); tip = { x, y }; };
  if (down && Math.abs(py - ay) > 6) dash(px, py + (ay - py) * down);
  if (across && Math.abs(px - ax) > 6) dash(px + (ax - px) * across, py);
  ctx.setLineDash([]);
  if (done >= 1 && Math.abs(py - ay) > 6 && Math.abs(px - ax) > 6) {
    dot(px, ay); dot(ax, py);
    ctx.textAlign = "center"; ctx.textBaseline = py < ay ? "top" : "bottom"; tag(ctx, fmt(p.x, 2), px, ay + (py < ay ? 7 : -7), col);
    ctx.textAlign = px > ax ? "right" : "left"; ctx.textBaseline = "middle"; tag(ctx, fmt(p.y, 2), ax + (px > ax ? -8 : 8), py, col);
  }
  ctx.restore();
  return tip;
}
/* os pontos em que a curva toca nos eixos, com um halo à volta */
function axisMarks(ctx, X, Y, w, h, x0, x1, fn, points, done = 1) {
  const zeros = zerosOf(fn.f, x0, x1, Math.round(w / 2));
  const list = zeros.length < 16 ? zeros.map(x => ({ x, y: 0 })) : [];
  const b = fn.f(0);
  if (isFinite(b) && x0 < 0 && x1 > 0 && !list.some(p => p.x === 0 && Math.abs(b) < 1e-6)) list.push({ x: 0, y: b });
  const near = p => points.some(q => Math.hypot(X(q.x) - X(p.x), Y(q.y) - Y(p.y)) < 6);
  let tip = null;
  for (const p of list.slice(0, Math.ceil(done * list.length))) {
    const px = X(p.x), py = Y(p.y), col = css("--green");
    tip = { x: px, y: py };
    if (py < -5 || py > h + 5) continue;
    ctx.beginPath(); ctx.arc(px, py, 10, 0, 7); ctx.fillStyle = col; ctx.globalAlpha = .25; ctx.fill(); ctx.globalAlpha = 1;
    ctx.beginPath(); ctx.arc(px, py, 5.5, 0, 7); ctx.fillStyle = col; ctx.fill(); ctx.lineWidth = 1.5; ctx.strokeStyle = css("--card"); ctx.stroke();
    if (list.length <= 4 && !near(p)) {
      ctx.textAlign = px > w - 90 ? "right" : "left"; ctx.textBaseline = "top";
      tag(ctx, `(${fmt(p.x, 2)}; ${fmt(p.y, 2)})`, px + (px > w - 90 ? -9 : 9), py + 6, col);
    }
  }
  return tip;
}
/* os pontos destacados, para o duplo toque saber onde se carregou */
function hotPoints(fns, data, x0, x1, w, cache) {
  const list = (data.points || []).filter(p => isFinite(p.x) && isFinite(p.y)).map(p => ({ x: p.x, y: p.y, vertex: !!p.vertex, label: p.label }));
  if (!fns.length || data.noMarks) return list;
  const zeros = cache?.zeros || zerosOf(fns[0].f, x0, x1, Math.round(w / 2));
  if (cache) cache.zeros = zeros;
  const add = (x, y) => { if (!list.some(p => Math.abs(p.x - x) < 1e-5 && Math.abs(p.y - y) < 1e-5)) list.push({ x, y }); };
  if (zeros.length < 16) zeros.forEach(x => add(x, 0));
  const b = fns[0].f(0);
  if (isFinite(b) && x0 < 0 && x1 > 0) add(0, b);
  return list;
}
/* o ponto escolhido com o duplo toque: tracejados até aos eixos e um anel */
function spotlight(ctx, X, Y, w, h, p) {
  guides(ctx, X, Y, w, h, p);
  const px = X(p.x), py = Y(p.y), col = css("--blue");
  ctx.beginPath(); ctx.arc(px, py, 13, 0, 7); ctx.strokeStyle = col; ctx.lineWidth = 2.4; ctx.stroke();
  ctx.beginPath(); ctx.arc(px, py, 5.5, 0, 7); ctx.fillStyle = col; ctx.fill();
}
function paint(ctx, w, h, view, data, opt = {}) {
  let { cx, cy, span } = view;
  const sx = w / span, sy = opt.free ? h / view.spanY : sx;
  const X = x => (x - cx) * sx + w / 2, Y = y => h / 2 - (y - cy) * sy;
  const x0 = cx - w / 2 / sx, x1 = cx + w / 2 / sx, y0 = cy - h / 2 / sy, y1 = cy + h / 2 / sy;
  ctx.clearRect(0, 0, w, h);
  ctx.font = `${w < 500 ? 12 : 14}px ${css("--body")}`; ctx.lineWidth = 1;
  const stepX = opt.piAxis ? Math.PI / 2 * Math.max(1, Math.round(niceStep(x1 - x0, w) / (Math.PI / 2))) : niceStep(x1 - x0, w);
  const stepY = niceStep(y1 - y0, h);
  const line = (a, b, c, d, col, lw = 1) => { ctx.strokeStyle = col; ctx.lineWidth = lw; ctx.beginPath(); ctx.moveTo(a, b); ctx.lineTo(c, d); ctx.stroke(); };
  const piLabel = k => k === 0 ? "0" : (k % 2 === 0 ? `${k / 2 === 1 ? "" : k / 2 === -1 ? "−" : fmt(k / 2)}π` : `${k === 1 ? "" : k === -1 ? "−" : fmt(k)}π/2`);
  const grid = css("--grid"), ink = css("--ink"), muted = css("--muted");
  for (let k = Math.ceil(x0 / stepX); k * stepX <= x1; k++) line(X(k * stepX), 0, X(k * stepX), h, grid);
  for (let k = Math.ceil(y0 / stepY); k * stepY <= y1; k++) line(0, Y(k * stepY), w, Y(k * stepY), grid);
  /* a lápis: primeiro o eixo dos x, depois o dos y e só então as curvas */
  const progress = opt.progress ?? 1, part = (a, b) => Math.max(0, Math.min(1, (progress - a) / (b - a)));
  const ease = t => t < .5 ? 2 * t * t : 1 - (2 - 2 * t) ** 2 / 2;
  const ax = ease(part(0, .1)), ay = ease(part(.1, .2)), drawn = part(.2, .65);
  /* no fim o lápis faz os tracejados e marca os pontos */
  const extra = part(.65, 1), lines = Math.min(1, extra / .4), guide = part(.79, .895), dots = part(.895, 1);
  let tip = null;
  if (ax) line(0, Y(0), w * ax, Y(0), muted, 1.4);
  const ruled = progress < .2 ? (ay ? { x: X(0), up: true } : { y: Y(0) }) : null;
  if (ay) line(X(0), h, X(0), h - h * ay, muted, 1.4);
  if (progress < 1) tip = ay ? { x: X(0), y: h - h * ay } : { x: w * ax, y: Y(0) };
  if (!opt.bare && progress >= .2) {
    ctx.fillStyle = muted; ctx.textAlign = "center"; ctx.textBaseline = "top";
    const ly = Math.min(Math.max(Y(0) + 4, 2), h - 16);
    for (let k = Math.ceil(x0 / stepX); k * stepX <= x1; k++) if (k && X(k * stepX) > 12 && X(k * stepX) < w - 14) ctx.fillText(opt.piAxis ? piLabel(Math.round(k * stepX / (Math.PI / 2))) : fmt(k * stepX), X(k * stepX), ly);
    const lx = Math.min(Math.max(X(0) - 5, 26), w - 4);
    ctx.textAlign = "right"; ctx.textBaseline = "middle";
    for (let k = Math.ceil(y0 / stepY); k * stepY <= y1; k++) if (k) ctx.fillText(fmt(k * stepY), lx, Y(k * stepY));
    ctx.fillStyle = ink; ctx.fillText("x", w - 6, Math.min(Math.max(Y(0) - 10, 10), h - 10));
  }
  const api = { X, Y, x0, x1, y0, y1, w, h, ctx, line, tip, ruled };
  /* os traços pedidos pelos temas vão-se fazendo */
  if (extra < 1) api.line = (a, b, c, d, col, lw) => { const p = { x: a + (c - a) * lines, y: b + (d - b) * lines }; line(a, b, p.x, p.y, col, lw); if (lines < 1) api.tip = p; };
  const fns = data.fns || [];
  fns.forEach((fn, k) => {
    if (drawn > 0 && drawn * fns.length > k && progress < 1) api.tool = (fn.color || "--coral") === "--blue" ? "azul" : "vermelha";
    const done = ease(Math.max(0, Math.min(1, drawn * fns.length - k)));
    if (!done) return;
    const saved = opt.cache?.paths[k];
    const path = saved?.path || []; let prev = null, length = saved?.length || 0;
    for (let px = 0; !saved && px <= w; px += .5) {
      const y = fn.f(x0 + px / sx);
      if (!isFinite(y)) { prev = null; continue; }
      const py = Y(y), c = Math.max(-h, Math.min(2 * h, py));
      /* salto de um extremo ao outro = assíntota: não unir */
      const jump = prev !== null && Math.abs(py - prev) > h && (py < 0 || py > h || prev < 0 || prev > h) && Math.sign(y) !== Math.sign(fn.f(x0 + (px - .5) / sx));
      const move = prev === null || jump, last = path[path.length - 1];
      /* só conta o que se vê, para o lápis andar sempre dentro da folha */
      if (!move && c >= 0 && c <= h) length += Math.hypot(px - last.x, c - last.y);
      path.push({ x: px, y: c, move, length });
      prev = py;
    }
    if (opt.cache) opt.cache.paths[k] = { path, length };
    ctx.strokeStyle = css(fn.color || "--coral"); ctx.lineWidth = fn.width || 2.6; ctx.setLineDash(fn.dash || []); ctx.lineJoin = "round";
    ctx.beginPath();
    let last = null;
    for (const q of path) {
      if (done < 1 && q.length > length * done) {
        /* o último bocado, para o lápis não andar aos saltinhos */
        if (last && !q.move && q.length > last.length) {
          const t = (length * done - last.length) / (q.length - last.length), end = { x: last.x + (q.x - last.x) * t, y: last.y + (q.y - last.y) * t };
          ctx.lineTo(end.x, end.y); if (end.y >= 0 && end.y <= h) api.tip = end;
        }
        break;
      }
      if (q.move) ctx.moveTo(q.x, q.y); else ctx.lineTo(q.x, q.y);
      if (done < 1 && q.y >= 0 && q.y <= h) api.tip = q;
      last = q;
    }
    ctx.stroke(); ctx.setLineDash([]);
  });
  if (progress < 1 && !extra) return api;
  if (data.under) data.under(api);
  const points = (data.points || []).filter(p => isFinite(p.x) && isFinite(p.y));
  if (!opt.bare) {
    points.filter(p => p.vertex).forEach(p => { const at = guides(ctx, X, Y, w, h, p, guide); if (at && guide > 0 && guide < 1) api.tip = at; });
    if (fns.length && !data.noMarks) { const at = axisMarks(ctx, X, Y, w, h, x0, x1, fns[0], points, dots); if (at && dots > 0 && dots < 1) api.tip = at; }
  }
  (data.points || []).slice(0, Math.ceil(dots * (data.points || []).length)).forEach(p => {
    if (!isFinite(p.x) || !isFinite(p.y)) return;
    ctx.beginPath(); ctx.arc(X(p.x), Y(p.y), 5, 0, 7); ctx.fillStyle = p.hollow ? css("--card") : css(p.color || "--blue"); ctx.fill();
    ctx.lineWidth = 2; ctx.strokeStyle = css(p.color || "--blue"); ctx.stroke();
    if (p.label) { ctx.fillStyle = ink; ctx.textAlign = X(p.x) > w - 90 ? "right" : "left"; ctx.textBaseline = "bottom"; ctx.fillText(p.label, X(p.x) + (X(p.x) > w - 90 ? -7 : 7), Y(p.y) - 4); }
  });
  if (data.over) data.over(api);
  if (opt.inverse && fns.length) {
    ctx.save(); ctx.beginPath(); ctx.rect(0, 0, w * lines, h); ctx.clip();
    paintInverse(api, data, opt.inverse); ctx.restore();
  }
  if (progress >= 1 && !opt.bare) {
    api.hot = hotPoints(fns, data, x0, x1, w, opt.cache);
    if (opt.focus) spotlight(ctx, X, Y, w, h, opt.focus);
  }
  return api;
}
/* o que se sabe de um ponto destacado */
function pointCard(p, fns) {
  const zx = Math.abs(p.x) < 1e-7, zy = Math.abs(p.y) < 1e-7;
  const fn = fns.find(f => Math.abs(f.f(p.x) - p.y) < 1e-4);
  const name = p.vertex ? L("Vértice", "Vertex", "Vértice")
    : p.label ? p.label
    : zx && zy ? L("Origem", "Origin", "Origen")
    : zy && fn ? L("Zero da função", "Zero of the function", "Cero de la función")
    : zx && fn ? L("Corta o eixo dos y", "Crosses the y-axis", "Corta el eje y")
    : L("Ponto", "Point", "Punto");
  const rows = [`x = ${fmt(p.x, 4)}`, `y = ${fmt(p.y, 4)}`];
  if (fn) {
    const h = 1e-5, l = (p.y - fn.f(p.x - h)) / h, r = (fn.f(p.x + h) - p.y) / h;
    if (isFinite(l) && isFinite(r)) {
      if (Math.abs(l - r) > .01) rows.push(L("Há um bico: não tem derivada", "A corner: no derivative here", "Hay un pico: no tiene derivada"));
      else {
        const m = (l + r) / 2;
        rows.push(`${L("Declive", "Slope", "Pendiente")}: ${fmt(Math.abs(m) < 1e-4 ? 0 : m, 3)}`);
        const a = fn.f(p.x - 1e-3), b = fn.f(p.x + 1e-3);
        rows.push(a < p.y && b < p.y ? L("Máximo local", "Local maximum", "Máximo local")
          : a > p.y && b > p.y ? L("Mínimo local", "Local minimum", "Mínimo local")
          : m > 1e-4 || b > a ? L("Aqui a função cresce", "The function is increasing here", "Aquí la función crece")
          : m < -1e-4 || b < a ? L("Aqui a função decresce", "The function is decreasing here", "Aquí la función decrece")
          : L("Aqui a função é constante", "The function is constant here", "Aquí la función es constante"));
      }
    }
  }
  const card = el(`<div class="ponto" role="status"><span class="t"></span><button type="button" aria-label="${L("Fechar", "Close", "Cerrar")}">×</button></div>`);
  card.querySelector(".t").textContent = name;
  rows.forEach(t => card.appendChild(Object.assign(document.createElement("div"), { textContent: t })));
  return card;
}
function sizeCanvas(cv, h) {
  const w = cv.clientWidth || 300, r = window.devicePixelRatio || 1;
  cv.style.height = h + "px";
  /* refazer a tela a cada quadro fazia o desenho engasgar: só quando muda de tamanho */
  const W = Math.round(w * r), H = Math.round(h * r);
  if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; }
  const ctx = cv.getContext("2d"); ctx.setTransform(r, 0, 0, r, 0, 0);
  return { ctx, w, h };
}
class Plot {
  constructor(host, opt = {}) {
    this.opt = { inverse: window.inverseMode, ...opt }; this.mode = this.opt.inverse; this.data = { fns: [] }; this.host = host;
    this.progress = CALM.matches ? 1 : 0;
    this.home = { cx: opt.cx || 0, cy: opt.cy || 0, span: opt.span || 14 }; this.view = { ...this.home };
    host.classList.add("plot");
    host.innerHTML = `<canvas role="img" aria-label="${opt.label ||  tr("Gráfico da função")}"></canvas><div class="zoom"><button type="button" aria-label="Aproximar">+</button><button type="button" aria-label="Afastar">−</button><button type="button" aria-label="Repor vista">⟲</button></div><div class="read"></div>`;
    this.cv = host.querySelector("canvas"); this.read = host.querySelector(".read");
    /* o gráfico sozinho no ecrã (analise.js); nas perguntas não, que daria as respostas */
    if (!this.opt.quiet && !this.opt.noDetail && typeof ANALISE !== "undefined") {
      const more = host.appendChild(el(`<button type="button" class="ver-detalhes">⤢ ${L("Detalhes", "Details", "Detalles")}</button>`));
      more.onclick = () => ANALISE.show(this);
    }
    if (this.mode) this.invNote = inverseSwitch(this);
    const [zi, zo, zr] = host.querySelectorAll(".zoom button");
    zi.onclick = () => this.zoomTo(.6); zo.onclick = () => this.zoomTo(1 / .6); zr.onclick = () => this.reset();
    const pts = new Map(); let pinch = 0, down = null, tap = null, speed = [0, 0], moved = 0;
    const cv = this.cv;
    const scale = () => cv.getBoundingClientRect().width / (this.api ? this.api.x1 - this.api.x0 : this.view.span);
    const scaleY = () => this.opt.free ? cv.getBoundingClientRect().height / this.view.spanY : scale();
    cv.onpointerdown = e => {
      if (this.progress < 1) this.finish();
      this.stop(); pts.set(e.pointerId, [e.clientX, e.clientY]); cv.setPointerCapture(e.pointerId);
      down = pts.size === 1 ? { x: e.clientX, y: e.clientY, t: e.timeStamp } : null; speed = [0, 0]; moved = e.timeStamp;
    };
    cv.onpointerup = cv.onpointercancel = e => {
      pts.delete(e.pointerId); pinch = 0;
      if (e.type === "pointercancel" || !down || pts.size) return;
      if (Math.hypot(e.clientX - down.x, e.clientY - down.y) < 10 && e.timeStamp - down.t < 350) {
        /* dois toques seguidos no mesmo sítio */
        if (tap && e.timeStamp - tap.t < 400 && Math.hypot(e.clientX - tap.x, e.clientY - tap.y) < 30) { tap = null; this.doubleTap(e); }
        else tap = { x: e.clientX, y: e.clientY, t: e.timeStamp };
      } else if (e.timeStamp - moved < 60) this.glide(speed[0], speed[1]);
      down = null;
    };
    /* com o rato em cima de um ponto destacado: mostra que dá para clicar */
    const ring = host.appendChild(el(`<div class="ponto-hover" hidden></div>`));
    const unring = () => { ring.hidden = true; cv.style.cursor = ""; };
    const hover = e => {
      const a = this.api;
      if (!a || e.pointerType !== "mouse" || pts.size || this.anim || this.progress < 1) return unring();
      const r = cv.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
      const p = (a.hot || []).find(p => Math.hypot(a.X(p.x) - x, a.Y(p.y) - y) < 28);
      if (!p) return unring();
      ring.hidden = false; cv.style.cursor = "pointer";
      ring.style.left = cv.offsetLeft + a.X(p.x) + "px"; ring.style.top = cv.offsetTop + a.Y(p.y) + "px";
    };
    cv.addEventListener("pointermove", hover);
    cv.addEventListener("pointerdown", unring);
    cv.addEventListener("wheel", unring, { passive: true });
    zi.addEventListener("click", unring); zo.addEventListener("click", unring); zr.addEventListener("click", unring);
    cv.onpointerleave = () => { this.read.textContent = ""; unring(); };
    cv.onpointermove = e => {
      const r = cv.getBoundingClientRect(), old = pts.get(e.pointerId);
      if (old) {
        pts.set(e.pointerId, [e.clientX, e.clientY]);
        if (pts.size === 2) {
          const [a, b] = [...pts.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]);
          if (pinch && d) this.zoom(pinch / d, this.pointAt((a[0] + b[0]) / 2, (a[1] + b[1]) / 2));
          pinch = d; return;
        }
        const dx = (e.clientX - old[0]) / scale(), dy = (e.clientY - old[1]) / scaleY(), dt = Math.max(8, e.timeStamp - moved);
        speed = [speed[0] * .4 - dx / dt * .6, speed[1] * .4 + dy / dt * .6]; moved = e.timeStamp;
        this.view.cx -= dx; this.view.cy += dy; this.redraw();
      }
      if (!this.api || this.focus) return;
      const x = this.api.x0 + (e.clientX - r.left) / r.width * (this.api.x1 - this.api.x0);
      const fn = (this.data.fns || [])[0];
      this.read.textContent = fn ? `x = ${fmt(x, 2)}   f(x) = ${fmt(fn.f(x), 2)}` : "";
    };
    cv.addEventListener("wheel", e => { if (!e.ctrlKey && !e.metaKey) return; e.preventDefault(); this.stop(); this.zoom(e.deltaY > 0 ? 1.1 : .9, this.pointAt(e.clientX, e.clientY)); }, { passive: false });
    this.ro = new ResizeObserver(() => { if (cv.clientWidth !== this.w) this.draw(); }); this.ro.observe(host);
    PLOTS.add(this); host.plot = this;
    if (this.progress === 0) {
      this.io = new IntersectionObserver(seen => { if (seen.some(s => s.isIntersecting && s.intersectionRatio > .3)) { this.io.disconnect(); this.trace(); } }, { threshold: [.3, .6] });
      this.io.observe(host);
    }
  }
  /* o ponto do plano que está debaixo de um sítio do ecrã */
  pointAt(x, y) {
    const r = this.cv.getBoundingClientRect(), a = this.api;
    return a && { x: a.x0 + (x - r.left) / r.width * (a.x1 - a.x0), y: a.y1 - (y - r.top) / r.height * (a.y1 - a.y0) };
  }
  /* a vista depois de ampliar k vezes, deixando quieto o ponto dado */
  scaled(k, at) {
    const v = this.view, span = Math.min(2000, Math.max(.05, v.span * k)), q = span / v.span;
    return { cx: at ? at.x + (v.cx - at.x) * q : v.cx, cy: at ? at.y + (v.cy - at.y) * q : v.cy, span, ...(v.spanY && { spanY: v.spanY * q }) };
  }
  zoom(k, at) { if (this.progress < 1) this.finish(); this.view = this.scaled(k, at); this.redraw(); }
  zoomTo(k) { if (this.progress < 1) this.finish(); this.stop(); this.fly(this.scaled(k), 280); }
  reset() { if (this.progress < 1) this.finish(); this.stop(); this.unfocus(); this.fly({ ...this.home }, 420); }
  stop() { cancelAnimationFrame(this.anim); this.anim = 0; }
  /* vai de uma vista a outra sem saltos */
  fly(to, ms) {
    this.stop();
    const from = { ...this.view };
    if (CALM.matches) { this.view = to; return this.draw(); }
    let start = null;
    const step = now => {
      if (!this.cv.isConnected) return;
      start ??= now;
      const t = Math.min(1, (now - start) / ms), e = t < .5 ? 4 * t * t * t : 1 - (2 - 2 * t) ** 3 / 2;
      const span = from.span * (to.span / from.span) ** e;
      /* o centro acompanha a ampliação, para o destino não fugir do ecrã a meio */
      const m = Math.abs(to.span - from.span) > 1e-9 ? (span - from.span) / (to.span - from.span) : e;
      this.view = t === 1 ? to : { cx: from.cx + (to.cx - from.cx) * m, cy: from.cy + (to.cy - from.cy) * m, span, ...(from.spanY && { spanY: from.spanY * span / from.span }) };
      this.draw();
      this.anim = t < 1 ? requestAnimationFrame(step) : 0;
    };
    this.anim = requestAnimationFrame(step);
  }
  /* depois de largar, o gráfico ainda desliza um pouco */
  glide(vx, vy) {
    if (CALM.matches || Math.hypot(vx, vy) * (this.w || 300) / this.view.span < .15) return;
    let before = null;
    const step = now => {
      if (!this.cv.isConnected) return;
      const dt = before === null ? 16 : Math.min(40, now - before); before = now;
      this.view.cx += vx * dt; this.view.cy += vy * dt;
      const f = Math.exp(-dt / 260); vx *= f; vy *= f;
      this.draw();
      this.anim = Math.hypot(vx, vy) * this.w / this.view.span > .02 ? requestAnimationFrame(step) : 0;
    };
    this.anim = requestAnimationFrame(step);
  }
  /* no máximo um desenho por quadro, por muito que o dedo se mexa */
  redraw() { this.queued ||= requestAnimationFrame(() => { this.queued = 0; this.draw(); }); }
  doubleTap(e) {
    const a = this.api; if (!a) return;
    const r = this.cv.getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
    const near = (a.hot || []).map(p => ({ p, d: Math.hypot(a.X(p.x) - x, a.Y(p.y) - y) })).filter(o => o.d < 28).sort((m, n) => m.d - n.d)[0];
    const same = near && this.focus && Math.hypot(near.p.x - this.focus.x, near.p.y - this.focus.y) < 1e-6;
    if (near && !same) return this.focusOn(near.p);
    if (this.focus) { const back = this.before; this.unfocus(); this.fly(back, 420); }
  }
  focusOn(p) {
    if (!this.focus) this.before = { ...this.view };
    this.focus = p; this.read.textContent = "";
    this.card?.remove(); this.card = null;
    if (!this.opt.quiet) {
      this.card = this.host.appendChild(pointCard(p, this.data.fns || []));
      this.card.querySelector("button").onclick = () => { const back = this.before; this.unfocus(); this.fly(back, 420); };
    }
    const q = Math.min(1, this.before.span * .4 / this.view.span);
    this.fly({ ...this.scaled(q), cx: p.x, cy: p.y }, 520);
  }
  unfocus() { this.focus = null; this.card?.remove(); this.card = null; }
  set(data) {
    this.stop(); this.data = data; this.cache = null;
    if (this.focus) { this.view = { ...this.before, cy: this.home.cy }; this.unfocus(); }
    this.draw();
  }
  draw() {
    if (!this.cv.isConnected || !this.cv.clientWidth) return;
    let h = this.opt.height || Math.round(Math.min(380, Math.max(250, this.cv.clientWidth * .62)));
    /* no telemóvel o gráfico acompanha a largura e, deitado, cabe no ecrã */
    if (innerWidth <= 820 || innerHeight <= 500) h = Math.round(Math.min(h, Math.max(200, Math.min(this.cv.clientWidth * .95, innerHeight * .62))));
    const { ctx, w } = sizeCanvas(this.cv, h); this.w = w;
    /* enquanto o lápis desenha a vista não muda: a curva calcula-se uma só vez */
    const key = `${w}x${h}:${this.view.cx},${this.view.cy},${this.view.span}`;
    if (this.progress < 1 && this.cache?.key !== key) this.cache = { key, paths: [] };
    if (this.progress >= 1) this.cache = null;
    /* garante uma altura mínima visível, mesmo em ecrãs largos */
    const fit = this.opt.fitY ?? 11;
    const span = this.opt.free ? this.view.span : Math.max(this.view.span, fit * w / h * (this.view.span / this.home.span));
    ctx.save();
    this.api = paint(ctx, w, h, { ...this.view, span }, this.data, { ...this.opt, progress: this.progress, focus: this.focus, cache: this.cache });
    ctx.restore();
    if (this.invNote) this.invNote.textContent = !this.opt.inverse || this.data.branch === undefined ? "" : this.data.branch === null ? tr("Uma função constante não tem inversa.") : isFinite(this.data.branch[0]) || isFinite(this.data.branch[1]) ? tr("A parte clara não pertence à inversa: só se inverte o ramo desenhado a cheio.") : "";
    if (!this.pen) return;
    const left = this.cv.offsetLeft, top = this.cv.offsetTop, r = this.api.ruled;
    this.pen.use(this.api.tool || "lapis");
    this.pen.at(left + (this.api.tip?.x ?? -99), top + (this.api.tip?.y ?? -99));
    if (r) {
      this.ruler ||= this.host.appendChild(Object.assign(document.createElement("span"), { className: "ruler" }));
      this.ruler.style.cssText = r.up ? `left:${left + r.x}px;top:${top}px;width:30px;height:${h}px` : `left:${left}px;top:${top + r.y}px;width:${w}px;height:30px`;
      this.ruler.classList.toggle("up", !!r.up);
    } else { this.ruler?.remove(); this.ruler = null; }
  }
  /* da primeira vez que se vê, o gráfico é traçado a lápis */
  trace() {
    if (this.progress !== 0 || this.pen) return;
    /* primeiro escreve-se a página; só depois o gráfico */
    if (PAGE.busy) return void PAGE.then(() => { if (this.cv.isConnected) this.trace(); });
    const d = this.data;
    if (!(d.fns || []).length && !(d.points || []).length && !d.under && !d.over) return this.finish();
    this.pen = pencil(this.host);
    let start = null;
    const frame = now => {
      if (!this.cv.isConnected || this.progress === 1) return;
      start ??= now;
      this.progress = Math.min(1, (now - start) / (TRACE * slow()));
      if (this.progress === 1) return this.finish();
      this.draw(); followPen(this.host.getBoundingClientRect().top + scrollY + (this.api.tip?.y ?? 0)); this.raf = requestAnimationFrame(frame);
    };
    this.raf = requestAnimationFrame(frame);
  }
  finish() {
    cancelAnimationFrame(this.raf); this.io?.disconnect(); this.pen?.remove(); this.pen = null; this.ruler?.remove(); this.ruler = null;
    this.progress = 1; this.draw();
  }
}
matchMedia("(prefers-color-scheme: dark)").addEventListener("change", () => PLOTS.forEach(p => p.draw()));
new MutationObserver(() => PLOTS.forEach(p => p.draw())).observe(document.documentElement, { attributes: true, attributeFilter: ["data-theme"] });

/* ---------- peças de interface ---------- */
function el(html) { const t = document.createElement("template"); t.innerHTML = html.trim(); return t.content.firstElementChild; }
function tex(node) {
  if (window.renderMathInElement) renderMathInElement(node, { delimiters: [{ left: "$$", right: "$$", display: true }, { left: "$", right: "$", display: false }], throwOnError: false });
}
let uid = 0;
function sliders(host, list, onChange) {
  const vals = {}; const box = el(`<div class="ctls"></div>`); host.appendChild(box);
  const inputs = {};
  list.forEach(([key, label, min, max, step, val]) => {
    const id = "s" + (++uid);
    const c = el(`<div class="ctl"><label for="${id}"><span>${label}</span><output>${fmt(val)}</output></label><input type="range" id="${id}" min="${min}" max="${max}" step="${step}" value="${val}"></div>`);
    vals[key] = val; const inp = c.querySelector("input"), out = c.querySelector("output"); inputs[key] = { inp, out };
    inp.oninput = () => { vals[key] = Number(inp.value); out.textContent = fmt(vals[key]); onChange(vals); };
    box.appendChild(c);
  });
  vals.set = (k, v) => { vals[k] = v; inputs[k].inp.value = v; inputs[k].out.textContent = fmt(v); };
  return vals;
}
function facts(node, list) { node.innerHTML = list.map(([k, v]) => `<div><b>${k}</b>${v}</div>`).join(""); tex(node); }

/* pergunta de escolha múltipla: certa + distratores, sem repetições */
function Q(q, right, wrong, why, graph) {
  const opts = [right];
  for (const w of wrong) if (!opts.includes(w) && opts.length < 4) opts.push(w);
  const sh = shuffle(opts);
  return { q, opts: sh, ok: sh.indexOf(right), why, graph };
}
/* respostas numéricas: completa distratores próximos */
function QN(q, right, wrong, why, graph) {
  const w = wrong.filter(v => Math.abs(v - right) > 1e-9);
  const all = [...new Set(w.map(v => `$${T(v)}$`))];
  for (let k = 1; all.length < 3; k++) for (const v of [right + k, right - k]) { const s = `$${T(v)}$`; if (!all.includes(s) && all.length < 3) all.push(s); }
  return Q(q, `$${T(right)}$`, all, why, graph);
}

/* ---------- resolução linha por linha, escrita a lápis ---------- */
const PACE = 120;
function reveal(root, { follow = true } = {}) {
  root.reveal?.stop();
  const queue = [];
  for (const node of root.children) {
    if (node.matches("details")) { queue.push(node); if (node.open) queue.push(...node.querySelectorAll(":scope > ol > li")); }
    else if (node.matches("ol")) queue.push(...node.children);
    else if (!node.matches(".skip")) queue.push(node);
  }
  if (!queue.length || CALM.matches) return;
  queue.forEach(n => n.classList.add("pending"));
  const skip = el( tr`<button type="button" class="skip">Mostrar tudo</button>`); root.appendChild(skip);
  let timer, cancel = () => {};
  const stop = () => { clearTimeout(timer); cancel(); skip.remove(); };
  const showNode = n => n.classList.remove("pending");
  /* aparece tudo de uma vez, já sem lápis */
  const all = () => { stop(); queue.splice(0).forEach(showNode); root.querySelectorAll(".plot").forEach(g => g.plot?.finish()); };
  /* mostra um elemento: os gráficos traçam-se, as contas escrevem-se */
  const draw = (n, done) => {
    showNode(n);
    const graph = n.querySelector(".plot");
    if (graph) {
      if (FOLLOW) n.scrollIntoView({ behavior: "smooth", block: "center" });
      graph.plot?.trace(); const t = setTimeout(done, TRACE * slow() + 100); return () => clearTimeout(t);
    }
    return write(n.matches("details") ? n.querySelector("summary") : n, done);
  };
  const next = () => {
    if (!skip.isConnected) return stop();
    const n = queue.shift(); if (!n) return stop();
    /* o lápis só escreve um ecrã, a contar do início da resolução (a folha ainda pode estar a
       deslizar até lá); o que passa daí aparece logo */
    showNode(n);
    if (n.getBoundingClientRect().top - root.getBoundingClientRect().top >= innerHeight - 90) return all();
    cancel = draw(n, () => { timer = setTimeout(next, PACE * slow()); });
  };
  skip.onclick = all;
  root.reveal = { stop };
  /* só depois do clique que pediu a resolução é que o lápis passa a ser seguido */
  setTimeout(() => { FOLLOW = follow; }, 60);
  next();
  /* secções fechadas: também se escrevem quando se abrem */
  root.querySelectorAll(":scope > details:not([open])").forEach(d => d.addEventListener("toggle", () => {
    if (!d.open) return;
    const items = [...d.querySelectorAll(":scope > ol > li")];
    items.forEach(li => li.classList.add("pending"));
    const step = () => { const li = items.shift(); if (li && d.isConnected) { showNode(li); write(li, step); } };
    step();
  }, { once: true }));
}
