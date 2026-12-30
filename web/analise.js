"use strict";
/* Detalhes do gráfico: o gráfico sozinho no ecrã, com tudo o que ajuda a lê-lo.
   As contas são numéricas e referem-se ao intervalo de x que está à vista (as mesmas de cpp/core/src/analysis.cpp). */
const ANALISE = (() => {
  function golden(f, a, b, better) {
    const k = (Math.sqrt(5) - 1) / 2;
    for (let i = 0; i < 60; i++) {
      const c = b - k * (b - a), d = a + k * (b - a);
      if (better(f(c), f(d))) b = d; else a = c;
    }
    return (a + b) / 2;
  }
  const snap = v => Math.abs(v) < 1e-7 ? 0 : Math.abs(v - Math.round(v)) < 1e-6 ? Math.round(v) : v;

  /* f no intervalo [a, b]: domínio, zeros, extremos, inflexões, monotonia, sinal, assíntotas e simetria */
  function analyse(f, a, b, n = 2000) {
    const step = (b - a) / n, xs = [], ys = [];
    for (let i = 0; i <= n; i++) { const x = a + i * step; xs.push(x); ys.push(f(x)); }
    const finite = Number.isFinite;
    const out = { from: a, to: b, domain: [], poles: [], zeros: [], maxima: [], minima: [], inflections: [], rising: [], falling: [], flat: [], positive: [], negative: [], horizontal: [], oblique: [], low: Infinity, high: -Infinity };
    const addPole = x => { x = snap(x); if (!out.poles.some(p => Math.abs(p - x) < step * 1.5)) out.poles.push(x); };
    /* onde a função deixa (ou passa) a existir */
    const edge = (inside, outside) => { for (let i = 0; i < 60; i++) { const m = (inside + outside) / 2; if (finite(f(m))) inside = m; else outside = m; } return inside; };
    const pieces = [];
    let start = null;
    for (let i = 0; i <= n; i++) {
      const ok = finite(ys[i]);
      if (ok && start === null) start = i === 0 ? a : edge(xs[i], xs[i - 1]);
      if (!ok && start !== null) { pieces.push([start, edge(xs[i - 1], xs[i])]); start = null; }
    }
    if (start !== null) pieces.push([start, b]);
    /* um salto para o infinito entre duas amostras é uma assíntota vertical */
    for (const [lo, hi] of pieces) {
      for (const x of [lo, hi]) if (x > a && x < b && Math.abs(f(x)) > 1e4) addPole(x);
      for (let i = 1; i < n; i++) {
        const x = xs[i];
        if (x <= lo || x >= hi || !finite(ys[i - 1]) || !finite(ys[i + 1])) continue;
        const h = Math.abs(ys[i]);
        if (h > 20 && h >= Math.abs(ys[i - 1]) && h >= Math.abs(ys[i + 1])) {
          const top = golden(f, xs[i - 1], xs[i + 1], (p, q) => Math.abs(p) > Math.abs(q) || !finite(p));
          if (!(Math.abs(f(top)) < 1e6)) addPole(top);
        }
      }
      for (let i = 0; i < n; i++) {
        if (xs[i] < lo || xs[i + 1] > hi || !(ys[i] * ys[i + 1] < 0)) continue;
        let p = xs[i], q = xs[i + 1];
        for (let k = 0; k < 60; k++) { const m = (p + q) / 2; if (f(p) * f(m) <= 0) q = m; else p = m; }
        if (!(Math.abs(f((p + q) / 2)) < 1e6)) addPole((p + q) / 2);
      }
    }
    /* na ponta do domínio a função pode disparar para o infinito (como o logaritmo) */
    for (const [lo, hi] of pieces) for (const [x, d] of [[lo, 1], [hi, -1]]) {
      if (x <= a || x >= b) continue;
      const u = f(x + d * 1e-3), v = f(x + d * 1e-6), w = f(x + d * 1e-9);
      if (Math.abs(w - v) > 1 && Math.abs(w - v) >= .9 * Math.abs(v - u)) addPole(Math.abs(x) < 1e-7 ? 0 : x);
    }
    /* os troços contínuos: o domínio partido nas assíntotas */
    out.poles.sort((p, q) => p - q);
    for (const [lo, hi] of pieces) {
      let from = lo;
      for (const p of out.poles.filter(p => p >= lo - step && p <= hi + step)) { if (p - from > step / 2) out.domain.push([from, p, from === lo ? "" : "pole", "pole"]); from = p; }
      if (hi - from > step / 2) out.domain.push([from, hi, from === lo ? "" : "pole", ""]);
    }
    const addZero = x => { x = snap(x); if (!out.zeros.some(z => Math.abs(z - x) < step * 2)) out.zeros.push(x); };
    for (const [lo, hi, leftPole, rightPole] of out.domain) {
      const gap = step * 1e-3, l = leftPole ? lo + gap : lo, r = rightPole ? hi - gap : hi;
      const m = Math.max(8, Math.ceil((r - l) / step)), d = (r - l) / m, px = [], py = [];
      for (let i = 0; i <= m; i++) { const x = i === m ? r : l + i * d; px.push(x); py.push(f(x)); }
      for (const y of py) if (finite(y)) { out.low = Math.min(out.low, y); out.high = Math.max(out.high, y); }
      /* crescer, decrescer ou constante, e os pontos onde muda */
      const trends = [];
      for (let i = 0; i < m; i++) { const diff = py[i + 1] - py[i]; trends.push(Math.abs(diff) <= 1e-10 * (1 + Math.abs(py[i])) ? 0 : Math.sign(diff)); }
      /* duas amostras à mesma altura, uma de cada lado de um extremo, não são um troço constante */
      for (let i = 1; i + 1 < m; i++) if (!trends[i] && trends[i - 1] && trends[i + 1]) trends[i] = trends[i - 1];
      const trend = i => trends[i];
      let begin = l, now = trend(0);
      const close = end => { (now > 0 ? out.rising : now < 0 ? out.falling : out.flat).push([snap(begin), snap(end)]); };
      for (let i = 1; i < m; i++) {
        const next = trend(i);
        if (next === now) continue;
        let at = px[i];
        if (now && next && now !== next) {
          at = snap(golden(f, px[Math.max(0, i - 2)], px[i + 1], now > 0 ? (p, q) => p > q : (p, q) => p < q));
          (now > 0 ? out.maxima : out.minima).push([at, f(at)]);
        }
        close(at); begin = at; now = next;
      }
      close(r);
      /* zeros: onde muda de sinal, e onde só toca no eixo */
      for (let i = 0; i <= m; i++) {
        if (py[i] === 0 && (i === 0 || py[i - 1] !== 0) && (i === m || py[i + 1] !== 0)) addZero(px[i]);
        if (i < m && py[i] * py[i + 1] < 0) {
          let p = px[i], q = px[i + 1];
          for (let k = 0; k < 60; k++) { const mid = (p + q) / 2; if (f(p) * f(mid) <= 0) q = mid; else p = mid; }
          addZero((p + q) / 2);
        }
      }
      if (!leftPole && lo > a && Math.abs(f(lo)) < 1e-6) addZero(lo);
      for (const [x, y] of [...out.maxima, ...out.minima]) if (Math.abs(y) < 1e-7) addZero(x);
      /* pontos de inflexão: a concavidade troca */
      const e = Math.max(1e-4, d / 4), bend = x => (f(x + e) - 2 * f(x) + f(x - e)) / (e * e);
      let sign = 0, last = 0;
      for (let i = 1; i < m; i++) {
        const c = bend(px[i]), s = Math.abs(c) < 1e-4 ? 0 : Math.sign(c);
        if (!s || !finite(c)) continue;
        if (sign && s !== sign) {
          let p = px[last], q = px[i];
          for (let k = 0; k < 40; k++) { const mid = (p + q) / 2; if (Math.sign(bend(mid)) === sign) p = mid; else q = mid; }
          const x = Math.round((p + q) / 2 * 1e4) / 1e4;
          out.inflections.push([snap(x), f(snap(x))]);
        }
        sign = s; last = i;
      }
    }
    out.zeros.sort((p, q) => p - q);
    /* junto a uma assíntota a imagem não tem limite */
    for (const p of out.poles) for (const d of [-1, 1]) {
      const u = f(p + d * 1e-3), v = f(p + d * 1e-4), w = f(p + d * 1e-5);
      if (Math.abs(w) > Math.abs(v) && Math.abs(w - v) >= .9 * Math.abs(v - u)) { if (w > 0) out.high = Infinity; else out.low = -Infinity; }
    }
    /* o sinal entre zeros e falhas */
    for (const [lo, hi] of out.domain) {
      const cuts = [lo, ...out.zeros.filter(z => z > lo + 1e-9 && z < hi - 1e-9), hi];
      for (let i = 0; i + 1 < cuts.length; i++) {
        const y = f((cuts[i] + cuts[i + 1]) / 2), span = [snap(cuts[i]), snap(cuts[i + 1])];
        if (y > 1e-12) out.positive.push(span); else if (y < -1e-12) out.negative.push(span);
      }
    }
    /* assíntotas longe da janela: horizontais e oblíquas */
    for (const side of [-1, 1]) {
      const p = f(side * 1e5), q = f(side * 1e6);
      if (!finite(p) || !finite(q)) continue;
      if (Math.abs(p - q) < 1e-3) {
        const y = snap(Math.round(q * 1e3) / 1e3);
        if (Math.abs(f(side * 37.3) - y) > 1e-9 && !out.horizontal.includes(y)) out.horizontal.push(y);
        continue;
      }
      const m = (q - p) / (side * 9e5), c = q - m * side * 1e6, r = f(side * 1e4);
      if (Math.abs(m) > 1e-6 && Math.abs(m) < 1e4 && Math.abs(c) < 1e6 && Math.abs(r - (m * side * 1e4 + c)) < .01) {
        const line = [snap(Math.round(m * 1e3) / 1e3), snap(Math.round(c * 1e2) / 1e2)];
        const straight = [3.1, 11.7].every(x => Math.abs(f(side * x) - (m * side * x + c)) < 1e-3);
        if (!straight && !out.oblique.some(o => o[0] === line[0] && o[1] === line[1])) out.oblique.push(line);
      }
    }
    const y0 = f(0);
    out.intercept = finite(y0) ? snap(y0) : null;
    let even = true, odd = true, tested = 0;
    for (let i = 1; i <= 40; i++) {
      const x = i * .2371, p = f(x), q = f(-x);
      if (!finite(p) && !finite(q)) continue;
      tested++;
      if (!(Math.abs(p - q) < 1e-7 * (1 + Math.abs(p)))) even = false;
      if (!(Math.abs(p + q) < 1e-7 * (1 + Math.abs(p)))) odd = false;
    }
    out.parity = !tested ? "" : even ? "even" : odd ? "odd" : "";
    return out;
  }
  const slope = (f, x) => (f(x + 1e-5) - f(x - 1e-5)) / 2e-5;
  if (typeof document === "undefined") return { analyse, slope };

  /* ---------- o ecrã de detalhes ---------- */
  const num = v => fmt(v, 3);
  /* f só é dada no domínio, onde as pontas que pertencem se escrevem fechadas */
  const interval = ([p, q], a, b, f) => {
    const left = p <= a + 1e-9, right = q >= b - 1e-9, closed = x => f && Number.isFinite(f(x)) && Math.abs(f(x)) < 1e6;
    return `${!left && closed(p) ? "[" : "]"}${left ? "…" : num(p)}; ${right ? "…" : num(q)}${!right && closed(q) ? "]" : "["}`;
  };
  const list = (items, empty) => items.length ? items.slice(0, 8).join(",  ") + (items.length > 8 ? " …" : "") : empty;
  let open = null;

  function close() {
    if (!open) return;
    if (typeof FALA !== "undefined") FALA.stop();
    open.plot.ro?.disconnect(); PLOTS.delete(open.plot);
    open.box.remove(); open = null;
    document.body.classList.remove("com-detalhes");
  }

  function show(source) {
    close();
    const data = source.data, fns = data.fns || [];
    const box = document.body.appendChild(document.createElement("div"));
    box.className = "detalhes"; box.setAttribute("role", "dialog"); box.setAttribute("aria-modal", "true");
    box.innerHTML = `<header><h2></h2><button type="button" class="fechar">✕ <span></span></button></header><div class="quadro"><div class="g"></div></div><aside></aside>`;
    box.querySelector("h2").textContent = L("Detalhes do gráfico", "Graph details", "Detalles del gráfico");
    box.querySelector(".fechar span").textContent = L("Fechar", "Close", "Cerrar");
    box.querySelector(".fechar").onclick = close;
    document.body.classList.add("com-detalhes");
    const quadro = box.querySelector(".quadro"), side = box.querySelector("aside");
    /* o que o gráfico traz por baixo (a caixa da inversa) também tem de caber */
    const below = () => { const g = quadro.firstElementChild, cv = g.querySelector("canvas"); return cv && cv.offsetHeight ? g.offsetHeight - cv.offsetHeight : 0; };
    const height = () => Math.max(240, quadro.clientHeight - below() - 6);
    const plot = new Plot(box.querySelector(".g"), { ...source.opt, noDetail: true, quiet: false, height: height(), inverse: source.opt.inverse });
    plot.io?.disconnect(); plot.progress = 1;
    plot.home = { ...source.home }; plot.view = { ...source.view };
    if (plot.view.spanY === undefined && source.opt.free) plot.view.spanY = source.view.spanY;
    open = { box, plot, fit: () => { plot.opt.height = height(); plot.redraw(); } };

    let chosen = 0, at = null, timer = 0, moved = false;
    const tangent = api => {
      data.over?.(api);
      const f = fns[chosen]?.f;
      if (!f || at === null) return;
      const y = f(at), m = slope(f, at);
      if (!isFinite(y)) return;
      if (isFinite(m)) { const w = (api.x1 - api.x0) * .18; api.line(api.X(at - w), api.Y(y - m * w), api.X(at + w), api.Y(y + m * w), css("--green"), 2.500); }
      const ctx = api.ctx;
      ctx.fillStyle = css("--green"); ctx.beginPath(); ctx.arc(api.X(at), api.Y(y), 6, 0, 7); ctx.fill();
    };
    const draw = () => { plot.opt.height = height(); plot.set({ ...data, over: tangent }); plot.opt.height = height(); plot.draw(); };

    if (!fns.length) {
      side.innerHTML = `<section><p></p></section>`;
      side.querySelector("p").textContent = L("Arrasta para mover, usa + e − para ampliar e toca duas vezes num ponto destacado para ver as coordenadas.", "Drag to move, use + and − to zoom, and double tap a highlighted point to see its coordinates.", "Arrastra para mover, usa + y − para ampliar y toca dos veces un punto destacado para ver sus coordenadas.");
      draw();
      return;
    }
    side.innerHTML = `<div class="curvas"></div><section class="ponto-movel"><h3></h3><input type="range" min="0" max="1000" value="500"><p class="valor" aria-live="polite"></p><p class="leitura"></p></section><div class="factos"></div><section><h3></h3><div class="tablewrap"><table></table></div></section><p class="hint"></p>`;
    const [moving, , table] = side.querySelectorAll("section h3, section h3, table");
    side.querySelector(".ponto-movel h3").textContent = L("Um ponto a percorrer a curva", "A point moving along the curve", "Un punto que recorre la curva");
    side.querySelector("section:last-of-type h3").textContent = L("Tabela de valores", "Table of values", "Tabla de valores");
    const slider = side.querySelector("input"), facts = side.querySelector(".factos"), value = side.querySelector(".valor"), reading = side.querySelector(".leitura"), grid = side.querySelector("table");
    slider.setAttribute("aria-label", "x");
    const colour = fn => fn.color || "--coral";
    if (fns.length > 1) fns.slice(0, 4).forEach((fn, k) => {
      const b = side.querySelector(".curvas").appendChild(document.createElement("button"));
      b.type = "button"; b.textContent = fn.label || `f${k + 1}(x)`; b.style.borderColor = `var(${colour(fn)})`;
      b.setAttribute("aria-pressed", k === 0);
      b.onclick = () => { chosen = k; side.querySelectorAll(".curvas button").forEach((o, j) => o.setAttribute("aria-pressed", j === k)); update(); };
    });
    const visible = () => [plot.api.x0, plot.api.x1];
    const point = () => {
      const f = fns[chosen].f, [a, b] = visible();
      at = a + (b - a) * slider.value / 1000;
      at = Math.round(at / ((b - a) / 500)) * ((b - a) / 500);
      const y = f(at), m = slope(f, at);
      value.textContent = `x = ${num(at)}    f(x) = ${num(y)}${isFinite(m) && isFinite(y) ? `    ${L("declive", "slope", "pendiente")} = ${num(m)}` : ""}`;
      reading.textContent = !isFinite(y) ? L("Aqui a função não está definida.", "The function is not defined here.", "Aquí la función no está definida.")
        : Math.abs(m) < 5e-3 ? L("A reta tangente está deitada: a função nem sobe nem desce neste ponto.", "The tangent line is flat: the function neither rises nor falls here.", "La recta tangente está horizontal: la función ni sube ni baja aquí.")
        : m > 0 ? L("Declive positivo: aqui, quando x aumenta, f(x) aumenta.", "Positive slope: here, as x increases, f(x) increases.", "Pendiente positiva: aquí, cuando x aumenta, f(x) aumenta.")
        : L("Declive negativo: aqui, quando x aumenta, f(x) diminui.", "Negative slope: here, as x increases, f(x) decreases.", "Pendiente negativa: aquí, cuando x aumenta, f(x) disminuye.");
      plot.redraw();
    };
    const update = () => {
      if (!open || open.box !== box || !plot.api) return;
      const f = fns[chosen].f, [a, b] = visible(), r = analyse(f, a, b);
      const pairs = items => items.map(([x, y]) => `(${num(x)}; ${num(y)})`);
      const spans = items => items.map(s => interval(s, a, b));
      const none = L("nenhum neste intervalo", "none in this interval", "ninguno en este intervalo");
      const rows = [
        [L("Domínio (no que se vê)", "Domain (in view)", "Dominio (en lo visible)"), list(r.domain.map(s => interval(s, a, b, f)), "∅")],
        [L("Imagem (no que se vê)", "Range (in view)", "Imagen (en lo visible)"), r.low <= r.high ? `${isFinite(r.low) ? "[" + num(r.low) : "]−∞"}; ${isFinite(r.high) ? num(r.high) + "]" : "+∞["}` : "∅"],
        [L("Zeros", "Zeros", "Ceros"), list(r.zeros.map(x => `x = ${num(x)}`), none)],
        [L("Corta o eixo Oy em", "Crosses the y-axis at", "Corta el eje Oy en"), r.intercept === null ? L("não corta", "it does not", "no lo corta") : `(0; ${num(r.intercept)})`],
        [L("Máximos locais", "Local maxima", "Máximos locales"), list(pairs(r.maxima), none)],
        [L("Mínimos locais", "Local minima", "Mínimos locales"), list(pairs(r.minima), none)],
        [L("Cresce em", "Increasing on", "Crece en"), list(spans(r.rising), "—")],
        [L("Decresce em", "Decreasing on", "Decrece en"), list(spans(r.falling), "—")],
        ...(r.flat.length ? [[L("Constante em", "Constant on", "Constante en"), list(spans(r.flat), "—")]] : []),
        [L("Positiva em", "Positive on", "Positiva en"), list(spans(r.positive), "—")],
        [L("Negativa em", "Negative on", "Negativa en"), list(spans(r.negative), "—")],
        [L("Pontos de inflexão", "Inflection points", "Puntos de inflexión"), list(pairs(r.inflections), none)],
        [L("Assíntotas", "Asymptotes", "Asíntotas"), list([...r.poles.map(x => `x = ${num(x)}`), ...r.horizontal.map(y => `y = ${num(y)}`), ...r.oblique.map(([m, c]) => `y = ${num(m)}x ${c < 0 ? "−" : "+"} ${num(Math.abs(c))}`)], L("nenhuma", "none", "ninguna"))],
        [L("Simetria", "Symmetry", "Simetría"), r.parity === "even" ? L("par: espelho no eixo Oy", "even: mirrored in the y-axis", "par: espejo en el eje Oy") : r.parity === "odd" ? L("ímpar: simétrica em relação à origem", "odd: symmetric about the origin", "impar: simétrica respecto al origen") : L("nem par nem ímpar", "neither even nor odd", "ni par ni impar")]
      ];
      facts.textContent = "";
      for (const [name, text] of rows) {
        const p = facts.appendChild(document.createElement("p")), title = p.appendChild(document.createElement("small"));
        title.textContent = name; p.append(text);
      }
      const step = niceStep(b - a, 420), first = Math.ceil((a + b) / 2 / step - 3) * step;
      grid.innerHTML = "<tr><th>x</th></tr><tr><th>f(x)</th></tr>";
      for (let i = 0; i < 7; i++) {
        const x = first + i * step;
        grid.rows[0].insertCell().textContent = num(x);
        grid.rows[1].insertCell().textContent = num(f(x));
      }
      side.querySelector(".hint").textContent = L(`Os valores são calculados numericamente para x entre ${num(a)} e ${num(b)}. Arrasta ou amplia o gráfico para ver outras zonas.`, `Values are computed numerically for x between ${num(a)} and ${num(b)}. Drag or zoom the graph to see other regions.`, `Los valores se calculan numéricamente para x entre ${num(a)} y ${num(b)}. Arrastra o amplía el gráfico para ver otras zonas.`);
      point();
      if (typeof FALA !== "undefined") FALA.add(side);
    };
    slider.oninput = point;
    /* mover ou ampliar o gráfico refaz as contas, quando ele sossega */
    const redraw = plot.draw.bind(plot);
    let seen = "";
    plot.draw = () => {
      redraw();
      const key = plot.api ? `${plot.api.x0.toFixed(4)}:${plot.api.x1.toFixed(4)}` : "";
      if (key && key !== seen) { seen = key; clearTimeout(timer); timer = setTimeout(update, 160); }
    };
    draw();
  }
  addEventListener("keydown", e => { if (e.key === "Escape") close(); });
  addEventListener("hashchange", close);
  addEventListener("resize", () => { if (open) { open.fit(); } });
  return { analyse, slope, show, close };
})();
if (typeof module !== "undefined") module.exports = ANALISE;
