"use strict";
/* Fotografar uma fórmula (iPhone e iPad). O reconhecimento de letras é o do sistema (Vision, em WebView.swift),
   que lê linhas de texto e não matemática: a disposição (frações, expoentes, raízes) é vista aqui,
   pela posição das manchas de tinta, e só os troços que ficam numa linha são dados a ler. */
const FOTO = (() => {
  /* ---------- a tinta ---------- */
  /* preto e branco, comparando cada ponto com a luz à sua volta (as fotografias têm sombras) */
  function ink(rgba, w, h) {
    const gray = new Float64Array(w * h), sum = new Float64Array((w + 1) * (h + 1)), out = new Uint8Array(w * h);
    for (let i = 0; i < w * h; i++) gray[i] = .299 * rgba[4 * i] + .587 * rgba[4 * i + 1] + .114 * rgba[4 * i + 2];
    for (let y = 0; y < h; y++) { let row = 0; for (let x = 0; x < w; x++) { row += gray[y * w + x]; sum[(y + 1) * (w + 1) + x + 1] = sum[y * (w + 1) + x + 1] + row; } }
    const r = Math.max(8, Math.round(Math.max(w, h) / 24));
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      const x0 = Math.max(0, x - r), x1 = Math.min(w, x + r + 1), y0 = Math.max(0, y - r), y1 = Math.min(h, y + r + 1);
      const mean = (sum[y1 * (w + 1) + x1] - sum[y0 * (w + 1) + x1] - sum[y1 * (w + 1) + x0] + sum[y0 * (w + 1) + x0]) / ((x1 - x0) * (y1 - y0));
      out[y * w + x] = gray[y * w + x] < mean * .82 ? 1 : 0;
    }
    return out;
  }
  /* as manchas ligadas, sem o pó nem as linhas do caderno */
  function blobs(bits, w, h) {
    const seen = new Uint8Array(w * h), found = [];
    for (let s = 0; s < w * h; s++) {
      if (!bits[s] || seen[s]) continue;
      const stack = [s], pixels = []; seen[s] = 1;
      let x0 = w, x1 = 0, y0 = h, y1 = 0;
      while (stack.length) {
        const p = stack.pop(), x = p % w, y = (p - x) / w;
        pixels.push(p);
        x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y);
        for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) {
          const X = x + dx, Y = y + dy, q = Y * w + X;
          if (X >= 0 && X < w && Y >= 0 && Y < h && bits[q] && !seen[q]) { seen[q] = 1; stack.push(q); }
        }
      }
      found.push({ x0, y0, x1: x1 + 1, y1: y1 + 1, pixels });
    }
    const big = found.filter(b => b.pixels.length >= 12);
    const tall = big.map(b => b.y1 - b.y0).sort((a, b) => a - b)[Math.floor(big.length * .75)] || 0;
    return big.filter(b => {
      const bw = b.x1 - b.x0, bh = b.y1 - b.y0;
      if ((bw > w * .97 && bh < h * .04) || (bh > h * .97 && bw < w * .02)) return false; /* pauta e margem */
      return Math.max(bw, bh) >= tall * .09;
    });
  }

  /* ---------- a disposição ---------- */
  const W = b => b.x1 - b.x0, H = b => b.y1 - b.y0, midX = b => (b.x0 + b.x1) / 2, midY = b => (b.y0 + b.y1) / 2;
  const box = list => ({ x0: Math.min(...list.map(b => b.x0)), y0: Math.min(...list.map(b => b.y0)), x1: Math.max(...list.map(b => b.x1)), y1: Math.max(...list.map(b => b.y1)) });
  const flat = b => H(b) <= W(b) * .28;
  const overlap = (a, b) => Math.min(a.x1, b.x1) - Math.max(a.x0, b.x0);

  /* a árvore: uma lista de pedaços «texto» (manchas a ler juntas), «frac», «raiz» e «exp» */
  function layout(list) {
    if (!list.length) return [];
    /* raízes: uma mancha grande que abraça outras */
    const roots = list.map(r => ({ r, inside: list.filter(b => b !== r && midX(b) > r.x0 + W(r) * .15 && midX(b) < r.x1 && midY(b) > r.y0 && midY(b) < r.y1 + H(r) * .1) }))
      .filter(o => o.inside.length && !flat(o.r)).sort((a, b) => W(b.r) * H(b.r) - W(a.r) * H(a.r));
    /* frações: um traço deitado com tinta por cima e por baixo */
    const bars = list.filter(flat).map(bar => {
      const near = b => b !== bar && midX(b) > bar.x0 - 2 && midX(b) < bar.x1 + 2;
      const up = list.filter(b => near(b) && midY(b) < bar.y0), down = list.filter(b => near(b) && midY(b) > bar.y1);
      return { bar, up, down };
    }).filter(o => o.up.length && o.down.length && !(o.up.length === 1 && flat(o.up[0]) && W(o.up[0]) > W(o.bar) * .6) && !(o.down.length === 1 && flat(o.down[0]) && W(o.down[0]) > W(o.bar) * .6))
      .sort((a, b) => W(b.bar) - W(a.bar));
    const used = new Set(), items = [];
    const take = (item, members) => { if (members.some(b => used.has(b))) return; members.forEach(b => used.add(b)); items.push(item); };
    const big = [...bars.map(o => ({ size: W(o.bar), frac: o })), ...roots.map(o => ({ size: W(o.r), root: o }))].sort((a, b) => b.size - a.size);
    for (const { frac, root } of big) {
      if (frac) take({ type: "frac", up: frac.up, down: frac.down, ...box([frac.bar, ...frac.up, ...frac.down]), line: midY(frac.bar) }, [frac.bar, ...frac.up, ...frac.down]);
      else take({ type: "raiz", inside: root.inside, ...box([root.r, ...root.inside]) }, [root.r, ...root.inside]);
    }
    /* o resto: juntar o que se empilha (o ponto do i, os dois traços do =, o ÷) */
    let glyphs = list.filter(b => !used.has(b)).sort((a, b) => a.x0 - b.x0).map(b => ({ type: "g", parts: [b], x0: b.x0, y0: b.y0, x1: b.x1, y1: b.y1 }));
    for (let i = 0; i < glyphs.length; i++) for (let j = i + 1; j < glyphs.length; j++) {
      const a = glyphs[i], b = glyphs[j];
      if (!b || overlap(a, b) < Math.min(W(a), W(b)) * .6) continue;
      const gap = Math.max(a.y0, b.y0) - Math.min(a.y1, b.y1);
      if (gap > Math.max(W(a), W(b)) * .8 || gap < -Math.min(H(a), H(b)) * .5) continue;
      Object.assign(a, { parts: [...a.parts, ...b.parts] }, box([a, b]));
      glyphs.splice(j--, 1);
    }
    const all = [...glyphs, ...items].sort((a, b) => a.x0 - b.x0);
    /* expoentes: mais pequenos (ou finos) e acima do meio do que vem antes */
    const out = [];
    let run = null, base = null;
    const operator = it => it.type === "g" && (flat(it) || it.parts.length > 1 && it.parts.every(flat));
    const flush = () => { run = null; };
    /* a altura dos algarismos e letras da linha (os parênteses, estreitos, não contam) */
    const ref2 = it => Math.max(0, ...all.filter(o => o !== it && o.type === "g" && !flat(o) && W(o) >= H(o) * .45).map(H)) || Infinity;
    const ref = Math.max(0, ...all.filter(it => it.type === "g").map(H)); /* a altura de um carácter «grande» desta linha */
    for (let i = 0; i < all.length; i++) {
      const it = all[i];
      const raised = b => it.type === "g" && !operator(it) && it.y1 < b.y0 + H(b) * .55 && H(it) > ref * .3 && it.x0 > b.x0 + W(b) * .5;
      /* um sinal menos abre um expoente se o que vem a seguir também estiver em cima */
      const minus = b => operator(it) && it.y1 < b.y0 + H(b) * .3 && all[i + 1] && all[i + 1].y1 < b.y0 + H(b) * .55 && H(all[i + 1]) > ref * .3;
      if (base && (raised(base) || minus(base))) {
        const top = [it];
        /* um sinal a meio da linha já não é do expoente: tem de estar bem mais alto do que um algarismo */
        while (i + 1 < all.length && all[i + 1].y1 < base.y0 + H(base) * (operator(all[i + 1]) ? .3 : .55)) top.push(all[++i]);
        out.push({ type: "exp", parts: top.flatMap(t => t.parts || []), sub: top });
        flush(); base = null;
        continue;
      }
      /* as barras do módulo: o sistema de leitura salta-as */
      if (it.type === "g" && it.parts.length === 1 && W(it) <= H(it) * .14 && H(it) > ref2(it) * 1.15) {
        out.push({ type: "fixo", text: "|" });
        flush(); base = it;
      } else if (it.type === "g") {
        if (!run) out.push(run = { type: "texto", parts: [], glyphs: [] });
        run.parts.push(...it.parts);
        run.glyphs.push(it);
        base = operator(it) ? null : it;
      } else {
        flush();
        out.push(it.type === "frac" ? { type: "frac", up: layout(it.up), down: layout(it.down) } : { type: "raiz", inside: layout(it.inside) });
        base = it;
      }
    }
    for (const node of out) if (node.type === "exp") { node.inside = layout(node.parts); delete node.sub; delete node.parts; }
    /* um troço muito curto lê-se mal: os sinais = e − que o rodeiam reconhecem-se pela forma */
    const sign = g => g.parts.length === 2 && g.parts.every(flat) ? "=" : g.parts.length === 1 && flat(g) ? "-" : null;
    return out.flatMap(node => {
      if (node.type !== "texto") return [node];
      const { glyphs } = node, others = glyphs.filter(g => !sign(g));
      delete node.glyphs;
      if (others.length > 2 || others.length === glyphs.length) return [node];
      const pieces = [];
      let text = null;
      for (const g of glyphs) {
        if (sign(g)) { pieces.push({ type: "fixo", text: sign(g) }); text = null; continue; }
        if (!text) pieces.push(text = { type: "texto", parts: [] });
        text.parts.push(...g.parts);
      }
      return pieces;
    });
  }
  const runs = (tree, out = []) => {
    for (const n of tree) if (n.type === "texto") out.push(n); else { if (n.up) runs(n.up, out), runs(n.down, out); if (n.inside) runs(n.inside, out); }
    return out;
  };

  /* ---------- do que foi lido ao texto que a caixa entende ---------- */
  /* o sistema troca às vezes letras por outras iguais do alfabeto cirílico */
  const TWINS = { "А": "A", "В": "B", "Е": "E", "К": "K", "М": "M", "Н": "H", "О": "O", "Р": "P", "С": "C", "Т": "T", "Х": "x", "У": "y", "а": "a", "в": "b", "е": "e", "о": "o", "р": "p", "с": "c", "х": "x", "у": "y" };
  const latin = s => String(s).replace(/[\u0400-\u04ff]/g, c => TWINS[c] || c);
  function clean(s) {
    return latin(s).replace(/\s+/g, "").replace(/[×·•∙]/g, "*").replace(/[−–—‒]/g, "-").replace(/÷/g, "/").replace(/[“”"']/g, "")
      .replace(/²/g, "^2").replace(/³/g, "^3").replace(/[{\[]/g, "(").replace(/[}\]]/g, ")")
      .replace(/(\d)[oO]/g, "$10").replace(/(\d)[lI|]/g, "$11").replace(/[lI|](?=\d)/g, "1").replace(/X/g, "x").replace(/Y/g, "y")
      .replace(/(\d),(\d)/g, "$1.$2").replace(/\.(?=$|[=+\-*])/g, "");
  }
  const simple = s => /^(\d+(\.\d+)?|[a-zπ])$/i.test(s);
  const wrap = s => simple(s) || /^\([^()]*\)$/.test(s) ? s : `(${s})`;
  function write(tree) {
    let s = "";
    for (const n of tree) {
      if (n.type === "texto") s += n.text || "";
      else if (n.type === "exp") s += "^" + wrap(write(n.inside));
      else if (n.type === "raiz") s += "√(" + write(n.inside) + ")";
      else if (n.type === "fixo") s += n.text;
      else {
        const f = wrap(write(n.up)) + "/" + wrap(write(n.down)), after = write(tree.slice(tree.indexOf(n) + 1));
        /* «½x» não é «1/(2x)»: a fração leva parênteses quando há um fator a seguir */
        const g = /^[\da-zπ(√^]/i.test(after) ? `(${f})` : f;
        s += /[\da-z)]$/i.test(s) ? "*" + g : g;
      }
    }
    return s;
  }

  /* ---------- os troços a ler ---------- */
  const ANCHOR = "AB";
  /* cada troço vira uma imagem limpa; um carácter sozinho leva «AB» antes, senão o sistema não o lê */
  function tile(run, width) {
    const b = box(run.parts), scale = 96 / Math.max(H(b), 24), alone = run.parts.length <= 2;
    const lead = alone ? 190 : 0;
    const c = document.createElement("canvas");
    c.width = Math.ceil(W(b) * scale) + lead + 64; c.height = Math.max(160, Math.ceil(H(b) * scale) + 64);
    const g = c.getContext("2d");
    g.fillStyle = "#fff"; g.fillRect(0, 0, c.width, c.height);
    const src = document.createElement("canvas"); src.width = W(b); src.height = H(b);
    const s = src.getContext("2d"), data = s.createImageData(W(b), H(b));
    for (const part of run.parts) for (const p of part.pixels) {
      const x = p % width - b.x0, y = Math.floor(p / width) - b.y0;
      data.data[4 * (y * W(b) + x) + 3] = 255;
    }
    s.putImageData(data, 0, 0);
    const top = (c.height - H(b) * scale) / 2;
    g.drawImage(src, 32 + lead, top, W(b) * scale, H(b) * scale);
    if (alone) { g.fillStyle = "#000"; g.font = "100px Helvetica, Arial, sans-serif"; g.textBaseline = "middle"; g.fillText(ANCHOR, 32, c.height / 2); run.anchored = true; }
    return c.toDataURL("image/png");
  }

  /* imagem já recortada → texto; `ocr` recebe as imagens e devolve o que leu em cada uma */
  async function read(canvas, ocr) {
    const { width: w, height: h } = canvas;
    const found = blobs(ink(canvas.getContext("2d").getImageData(0, 0, w, h).data, w, h), w, h);
    if (!found.length || found.length > 300) return "";
    const tree = layout(found), list = runs(tree);
    const texts = await ocr(list.map(run => tile(run, w)));
    list.forEach((run, i) => {
      let t = latin(texts[i] || "").trim();
      if (run.anchored) t = t.replace(/^\s*A\s*[B8]\s*[—–]?(?=\s*\S)/i, m => /[—–]$/.test(m) ? "-" : "");
      run.text = clean(t);
      /* um «x» sozinho lido como «1»: o algarismo é estreito, a letra não */
      const b = box(run.parts);
      if (run.text === "1" && W(b) > H(b) * .8) run.text = "x";
    });
    return write(tree);
  }
  if (typeof document === "undefined") return { layout, clean, write, ink, blobs, runs };

  /* ---------- a fotografia, o recorte e a ponte ---------- */
  const bridge = () => window.webkit?.messageHandlers?.foto;
  const waiting = new Map();
  let next = 0;
  const ocr = images => new Promise((done, fail) => {
    const id = String(++next);
    waiting.set(id, done);
    bridge().postMessage({ id, images });
    setTimeout(() => { if (waiting.delete(id)) fail(new Error("tempo")); }, 20000);
  });
  /* a app chama isto com o que o sistema leu */
  function leu(id, texts) { const done = waiting.get(id); waiting.delete(id); done?.(texts); }

  /* escolher o retângulo com a fórmula; devolve o recorte, ou null */
  function crop(image) {
    return new Promise(done => {
      const box_ = document.body.appendChild(document.createElement("div"));
      box_.className = "recorte";
      box_.innerHTML = `<p></p><div class="foto"><canvas></canvas><div class="janela"><i data-c="nw"></i><i data-c="ne"></i><i data-c="sw"></i><i data-c="se"></i></div></div><div class="botoes"><button type="button" class="nao"></button><button type="button" class="rodar">⟳</button><button type="button" class="sim"></button></div>`;
      box_.querySelector("p").textContent = L("Ajusta o retângulo para apanhar só a fórmula.", "Fit the rectangle around the formula only.", "Ajusta el rectángulo para que abarque solo la fórmula.");
      box_.querySelector(".nao").textContent = L("Cancelar", "Cancel", "Cancelar");
      box_.querySelector(".sim").textContent = L("Ler fórmula", "Read formula", "Leer fórmula");
      box_.querySelector(".rodar").setAttribute("aria-label", L("Rodar", "Rotate", "Girar"));
      const cv = box_.querySelector("canvas"), win = box_.querySelector(".janela");
      let turns = 0, sel = { x: .08, y: .3, w: .84, h: .4 };
      const show = () => {
        const side = turns % 2, iw = side ? image.height : image.width, ih = side ? image.width : image.height;
        const k = Math.min(1, 2400 / Math.max(iw, ih));
        cv.width = Math.round(iw * k); cv.height = Math.round(ih * k);
        const g = cv.getContext("2d");
        g.translate(cv.width / 2, cv.height / 2); g.rotate(turns * Math.PI / 2); g.scale(k, k);
        g.drawImage(image, -image.width / 2, -image.height / 2);
        place();
      };
      const place = () => Object.assign(win.style, { left: sel.x * 100 + "%", top: sel.y * 100 + "%", width: sel.w * 100 + "%", height: sel.h * 100 + "%" });
      win.onpointerdown = e => {
        e.preventDefault();
        const corner = e.target.dataset.c, r = cv.getBoundingClientRect(), from = { ...sel }, x = e.clientX, y = e.clientY;
        win.setPointerCapture(e.pointerId);
        win.onpointermove = m => {
          const dx = (m.clientX - x) / r.width, dy = (m.clientY - y) / r.height, clamp = (v, a, b) => Math.max(a, Math.min(b, v));
          if (!corner) sel = { ...from, x: clamp(from.x + dx, 0, 1 - from.w), y: clamp(from.y + dy, 0, 1 - from.h) };
          else {
            let x0 = from.x, y0 = from.y, x1 = from.x + from.w, y1 = from.y + from.h;
            if (corner[1] === "w") x0 = clamp(x0 + dx, 0, x1 - .08); else x1 = clamp(x1 + dx, x0 + .08, 1);
            if (corner[0] === "n") y0 = clamp(y0 + dy, 0, y1 - .05); else y1 = clamp(y1 + dy, y0 + .05, 1);
            sel = { x: x0, y: y0, w: x1 - x0, h: y1 - y0 };
          }
          place();
        };
        win.onpointerup = win.onpointercancel = () => { win.onpointermove = null; };
      };
      const end = value => { box_.remove(); done(value); };
      box_.querySelector(".nao").onclick = () => end(null);
      box_.querySelector(".rodar").onclick = () => { turns = (turns + 1) % 4; show(); };
      box_.querySelector(".sim").onclick = () => {
        const sw = sel.w * cv.width, sh = sel.h * cv.height, k = Math.min(1, 1400 / Math.max(sw, sh));
        const out = document.createElement("canvas"); out.width = Math.round(sw * k); out.height = Math.round(sh * k);
        out.getContext("2d").drawImage(cv, sel.x * cv.width, sel.y * cv.height, sw, sh, 0, 0, out.width, out.height);
        end(out);
      };
      show();
    });
  }
  /* pede a fotografia (o iOS oferece a câmara ou a biblioteca) e chama `done` com o texto */
  function pick(status, done) {
    const input = document.createElement("input");
    input.type = "file"; input.accept = "image/*"; input.hidden = true;
    document.body.appendChild(input);
    input.onchange = async () => {
      const file = input.files[0];
      input.remove();
      if (!file) return;
      const url = URL.createObjectURL(file), image = new Image();
      try {
        image.src = url; await image.decode();
        const cut = await crop(image);
        if (!cut) return;
        status(L("A ler a fotografia…", "Reading the photo…", "Leyendo la foto…"));
        const text = await read(cut, ocr);
        if (text) { done(text); status(L("Confirma se ficou bem e corrige o que for preciso.", "Check it and fix anything that's wrong.", "Revisa y corrige lo que haga falta."), 5000); }
        else status(L("Não consegui ler. Tenta mais de perto, com boa luz e só a fórmula.", "I couldn't read it. Try closer, in good light, with only the formula.", "No pude leerlo. Prueba más cerca, con buena luz y solo la fórmula."), 6000);
      } catch (e) {
        status(L("Não consegui ler a fotografia.", "I couldn't read the photo.", "No pude leer la foto."), 5000);
      } finally { URL.revokeObjectURL(url); }
    };
    document.activeElement?.blur(); /* o teclado não pode ficar por cima do recorte */
    input.click();
  }
  return { layout, clean, write, ink, blobs, runs, read, pick, leu, available: () => !!bridge() };
})();
if (typeof module !== "undefined") module.exports = FOTO;
