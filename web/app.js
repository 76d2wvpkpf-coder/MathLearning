"use strict";
const main = document.getElementById("main"), nav = document.getElementById("nav"), menuBtn = document.getElementById("menuBtn");
const GROUPS = ["Funções", "Trigonometria e números", "Cálculo"];
let best = {};
try { best = JSON.parse(localStorage.getItem("mathlearning.best") || "{}") || {}; } catch (e) {}
function saveBest(id, pct) { if (!(best[id] >= pct)) { best[id] = pct; try { localStorage.setItem("mathlearning.best", JSON.stringify(best)); } catch (e) {} drawNav(); } }

function drawNav() {
  const kept = document.getElementById("nav").scrollTop;
  queueMicrotask(() => { document.getElementById("nav").scrollTop = kept; });
  const cur = route().id;
  const link = (id, label, extra = "") => `<a href="#${id}" ${cur === id ? 'aria-current="page"' : ""}><span>${label}</span>${extra}</a>`;
  nav.innerHTML = link("inicio", "Início") + link("laboratorio", "Calculadora gráfica") + link("teste-geral", "Teste geral") +
    GROUPS.map(g => `<h3>${g}</h3>` + TOPICS.filter(t => t.group === g).map(t => link(t.id, t.title, best[t.id] !== undefined ? `<small>${best[t.id]}%</small>` : "")).join("")).join("");
}
menuBtn.onclick = () => { const o = nav.classList.toggle("open"); menuBtn.setAttribute("aria-expanded", o); if (o) window.scrollTo(0, 0); };
function route() { const [id, ...rest] = (location.hash.slice(1) || "inicio").split("-"); const full = location.hash.slice(1); if (full === "teste-geral") return { id: full }; return { id: id, tab: rest[0] }; }

/* ---------- teste ---------- */
function quiz(host, id, gens, total) {
  let list = [], i = 0, score = 0;
  const start = () => {
    list = [];
    let bag = [];
    const seen = new Set();
    for (let tries = 0; list.length < total && tries < 200; tries++) {
      if (!bag.length) bag = shuffle(gens);
      const q = bag.pop()(); const key = q.q + (q.graph ? q.opts[q.ok] : "");
      if (!seen.has(key)) { seen.add(key); list.push(q); }
    }
    i = 0; score = 0; show();
  };
  const show = () => {
    const q = list[i];
    host.innerHTML = `<div class="card"><p>Pergunta ${i + 1} de ${list.length} · ${score} certa(s)</p><div class="bar"><i style="width:${i / list.length * 100}%"></i></div><h2>${q.q}</h2><div class="g"></div><div class="opts">${q.opts.map(o => `<button type="button">${o}</button>`).join("")}</div><div class="after" aria-live="polite"></div></div>`;
    tex(host);
    if (q.graph) { const p = new Plot(host.querySelector(".g"), { span: q.graph.span, piAxis: q.graph.piAxis, height: 240, label: "Gráfico da pergunta" }); p.set(q.graph); p.read.remove(); p.read = document.createElement("div"); }
    const btns = [...host.querySelectorAll(".opts button")];
    btns.forEach((b, k) => b.onclick = () => {
      const ok = k === q.ok; if (ok) score++;
      btns.forEach((x, j) => { x.disabled = true; if (j === q.ok) { x.classList.add("ok"); x.insertAdjacentText("beforeend", "  ✓"); } });
      if (!ok) { b.classList.add("no"); b.insertAdjacentText("beforeend", "  ✗"); }
      const after = host.querySelector(".after");
      after.innerHTML = `<div class="fb ${ok ? "ok" : "no"}"><strong>${ok ? "Certo!" : "Ainda não."}</strong> ${q.why}</div><button type="button" class="primary">${i + 1 < list.length ? "Próxima pergunta" : "Ver resultado"}</button>`;
      tex(after);
      after.querySelector("button").onclick = () => { i++; i < list.length ? show() : end(); };
      after.querySelector("button").focus({ preventScroll: true });
    });
  };
  const end = () => {
    const pct = Math.round(score / list.length * 100); saveBest(id, pct);
    host.innerHTML = `<div class="card"><h2>Acertaste ${score} de ${list.length} (${pct}%)</h2><p>${pct >= 85 ? "Excelente, dominas este teste." : pct >= 50 ? "Bom caminho. Revê as explicações das que falhaste e tenta outra vez." : "Volta a «Perceber» e a «Explorar», depois tenta de novo. É assim que se aprende."}</p><button type="button" class="primary">Novo teste</button></div>`;
    host.querySelector("button").onclick = start;
  };
  host.innerHTML = `<div class="card"><h2>Testa o que aprendeste</h2><p>${total} perguntas com números gerados na hora, por isso cada teste é diferente.${best[id] !== undefined ? ` O teu melhor resultado: <strong>${best[id]}%</strong>.` : ""}</p><button type="button" class="primary">Começar teste</button></div>`;
  host.querySelector("button").onclick = start;
}

/* ---------- exemplo ---------- */
function example(host, ex) {
  const card = el(`<div class="card"><h2>Cria o teu exemplo</h2><p>Escreve os valores (podes usar vírgula ou frações como 1/2) e vê a resolução passo a passo.</p><form novalidate><div class="fields"></div><div class="row"><button type="submit" class="primary">Resolver</button><button type="button" class="rand">Gerar ao acaso</button>${(ex.presets || []).map(p => `<button type="button" class="preset">${p[0].replace(/</g, "&lt;")}</button>`).join("")}</div></form><p class="error" role="alert"></p><div class="out" aria-live="polite"></div></div>`);
  host.appendChild(card);
  const box = card.querySelector(".fields"), err = card.querySelector(".error"), out = card.querySelector(".out");
  const inputs = {};
  ex.fields.forEach(([k, label, def, type]) => {
    const l = el(`<label>${label}<input id="ex${++uid}" autocomplete="off" ${type === "expr" ? 'class="wide"' : ""}></label>`);
    inputs[k] = l.querySelector("input"); inputs[k].value = def; box.appendChild(l);
  });
  const run = (animate = true) => {
    out.reveal?.stop(); err.textContent = ""; out.innerHTML = "";
    try {
      const v = {};
      for (const [k, label, , type] of ex.fields) {
        const raw = inputs[k].value.trim();
        if (type === "expr") v[k] = raw;
        else if (type === "digits") { if (!/^\d{0,8}$/.test(raw)) throw new Error(`«${label}» aceita apenas algarismos (até 8).`); v[k] = raw; }
        else { v[k] = parseNum(raw); if (!isFinite(v[k]) || Math.abs(v[k]) > 1e6) throw new Error(`«${label}» precisa de um número (até um milhão).`); }
      }
      const r = ex.make(v);
      out.innerHTML = `<h3>Resolução</h3><ol class="steps">${r.steps.map(s => `<li>${s}</li>`).join("")}</ol>`;
      tex(out);
      if (r.fns || r.over || r.under) {
        const g = el(`<div></div>`); out.appendChild(g);
        const view = r.view || {};
        const p = new Plot(g, { cx: view.cx, cy: r.cy ?? view.cy, span: view.span, piAxis: r.piAxis, fitY: r.view ? 0 : undefined });
        if (view.spanY) { p.opt.free = true; p.home.spanY = p.view.spanY = view.spanY; }
        p.set(r);
      }
      reveal(out, { follow: animate });
    } catch (e) { err.textContent = e.message; }
  };
  card.querySelector("form").onsubmit = e => { e.preventDefault(); run(); };
  card.querySelector(".rand").onclick = () => { const v = ex.rand(); for (const k in v) inputs[k].value = v[k]; run(); };
  card.querySelectorAll(".preset").forEach((b, n) => b.onclick = () => { const v = ex.presets[n][1]; for (const k in v) inputs[k].value = v[k]; run(); });
  run(false);
}

/* ---------- páginas ---------- */
/* cabeçalho de cada folha: número da lição e data, como no caderno */
const licao = titulo => `<p class="licao"><span>${titulo}</span><span>${new Date().toLocaleDateString("pt-PT", { day: "numeric", month: "long", year: "numeric" })}</span></p>`;
const TABS = [["perceber", "Perceber"], ["explorar", "Explorar"], ["exemplo", "Exemplo"], ["teste", "Teste"]];
function topicPage(t, tab) {
  if (!TABS.some(x => x[0] === tab)) tab = "perceber";
  main.innerHTML = `${licao(`Lição n.º ${TOPICS.indexOf(t) + 1}`)}<h1>${t.title}</h1><p><b>Sumário:</b> ${t.sub}.</p><div class="tabs" role="tablist">${TABS.map(([k, l]) => `<button type="button" role="tab" aria-selected="${k === tab}" data-k="${k}">${l}</button>`).join("")}</div><div id="pane"></div>`;
  /* as fórmulas do tema também se escrevem */
  queueMicrotask(() => writeAll(main.querySelectorAll("#pane .formula")));
  main.querySelectorAll("[data-k]").forEach(b => b.onclick = () => { location.hash = `${t.id}-${b.dataset.k}`; });
  const pane = document.getElementById("pane"), idx = TOPICS.indexOf(t);
  if (tab === "perceber") {
    const next = TOPICS[idx + 1];
    pane.innerHTML = `<div class="card">${t.intro}</div><div class="row"><a class="btn primary" href="#${t.id}-explorar">Explorar o gráfico</a>${next ? `<a class="btn" href="#${next.id}">Tema seguinte: ${next.title}</a>` : ""}</div>`;
    tex(pane);
  } else if (tab === "explorar") {
    const c = el(`<div class="card"><p>Mexe nos controlos e observa o que muda. No gráfico podes arrastar, usar + e − e passar o cursor para ler valores.</p></div>`); pane.appendChild(c); t.lab(c);
  } else if (tab === "exemplo") example(pane, t.example);
  else quiz(pane, t.id, t.quiz, 6);
}
function home() {
  const done = TOPICS.filter(t => best[t.id] >= 70).length;
  main.innerHTML = `${licao("Caderno de Matemática")}<h1>Aprende matemática a ver as funções mexer</h1><p>Em cada tema: percebe a ideia, explora o gráfico, cria um exemplo e faz o teste. Já passaste <strong>${done}</strong> de ${TOPICS.length} testes com 70% ou mais.</p><a class="card calclink" href="#laboratorio"><strong>Calculadora gráfica</strong><span>Escreve uma função ou equação e vê a resolução passo a passo e o gráfico.</span></a>` +
    GROUPS.map(g => `<h2>${g}</h2><div class="tiles">${TOPICS.filter(t => t.group === g).map(t => `<a class="tile" href="#${t.id}">${t.thumb ? `<canvas data-id="${t.id}"></canvas>` : `<div class="sym" aria-hidden="true">${t.sym}</div>`}<span>${t.title}</span><small>${t.sub}${best[t.id] !== undefined ? ` · ${best[t.id]}%` : ""}</small></a>`).join("")}</div>`).join("");
  thumbs();
}
function thumbs() {
  main.querySelectorAll("canvas[data-id]").forEach(cv => {
    const t = TOPICS.find(x => x.id === cv.dataset.id), { ctx, w, h } = sizeCanvas(cv, 96);
    paint(ctx, w, h, { cx: 0, cy: 0, span: 12 }, { fns: [{ f: t.thumb, width: 2.6 }] }, { bare: true });
  });
}
function general() {
  main.innerHTML = `${licao("Ficha de avaliação")}<h1>Teste geral</h1><p>Doze perguntas misturadas de todos os temas.</p><div id="pane"></div>`;
  quiz(document.getElementById("pane"), "geral", shuffle(TOPICS).slice(0, 12).map(t => () => pick(t.quiz)()), 12);
}
function render() {
  PLOTS.forEach(p => p.ro.disconnect()); PLOTS.clear();
  const r = route(), t = TOPICS.find(x => x.id === r.id);
  nav.classList.remove("open"); menuBtn.setAttribute("aria-expanded", false);
  if (t) topicPage(t, r.tab); else if (r.id === "laboratorio") calculator(); else if (r.id === "teste-geral") general(); else home();
  drawNav();
  const page = route().id;
  if (page !== render.page && !document.startViewTransition) { main.classList.remove("turn"); void main.offsetWidth; main.classList.add("turn"); }
  render.page = page;
  rise(main.querySelectorAll(".tile"));
}
/* os cartões surgem à medida que se desliza a folha */
const riser = window.IntersectionObserver && new IntersectionObserver(seen => seen.filter(s => s.isIntersecting).forEach((s, i) => { s.target.style.transitionDelay = i * 45 + "ms"; s.target.classList.add("seen"); setTimeout(() => { s.target.classList.remove("wait", "seen"); s.target.style.transitionDelay = ""; }, 900); riser.unobserve(s.target); }));
function rise(nodes) {
  if (!riser || CALM.matches) return;
  nodes.forEach(n => { n.classList.add("wait"); riser.observe(n); });
}
let lastId = "";
window.addEventListener("hashchange", () => {
  const id = route().id, change = () => { render(); if (id !== lastId) window.scrollTo(0, 0); lastId = id; };
  /* entre páginas diferentes, a folha vira */
  if (document.startViewTransition && !CALM.matches && id !== lastId) document.startViewTransition(change); else change();
});
window.addEventListener("resize", thumbs);
lastId = route().id;
render();
/* os gráficos usam a letra do caderno assim que ela carrega */
redrawLetters();
