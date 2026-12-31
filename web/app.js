"use strict";
const main = document.getElementById("main"), nav = document.getElementById("nav"), menuBtn = document.getElementById("menuBtn");
const GROUPS = [G_NUM, G_ALG, G_GEO, tr("Funções"), tr("Sucessões"),  tr("Trigonometria e números"),  tr("Cálculo"), tr("Álgebra linear"), G_COMB, G_EST, G_BOOL, G_PROG];
let best = {};
try { best = JSON.parse(localStorage.getItem("mathlearning.best") || "{}") || {}; } catch (e) {}
function saveBest(id, pct) { if (!(best[id] >= pct)) { best[id] = pct; try { localStorage.setItem("mathlearning.best", JSON.stringify(best)); } catch (e) {} drawNav(); } }

/* o menu são marcadores de livro: constroem-se uma vez, depois só muda o que está marcado */
function drawNav() {
  const cur = route().id;
  if (!nav.firstChild) {
    let n = 0;
    const link = (id, label, hue) => `<a class="mark" href="#${id}" data-id="${id}" style="--h:${hue};--i:${n++}"><span>${label}</span><small></small></a>`;
    nav.innerHTML = link("inicio", tr("Início"), 4) + link("laboratorio", tr("Calcular expressão"), 36) + link("teste-geral", tr("Teste geral"), 330) +
      GROUPS.map((g, k) => `<h3>${g}</h3>` + TOPICS.filter(t => t.group === g).map(t => link(t.id, t.title, [215, 188, 145, 270, 22, 100, 315, 55, 240][k % 9])).join("")).join("");
  }
  nav.querySelectorAll("a[data-id]").forEach(a => {
    const id = a.dataset.id, small = a.lastElementChild;
    a.toggleAttribute("aria-current", id === cur);
    if (id === cur) a.setAttribute("aria-current", "page");
    small.textContent = best[id] !== undefined ? `${best[id]}%` : "";
  });
}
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
    host.innerHTML =  tr`<div class="card"><p>Pergunta ${i + 1} de ${list.length} · ${score} certa(s)</p><div class="bar"><i style="width:${i / list.length * 100}%"></i></div><h2>${q.q}</h2><div class="g"></div><div class="opts">${q.opts.map(o => `<button type="button">${o}</button>`).join("")}</div><div class="after" aria-live="polite"></div></div>`;
    tex(host);
    if (q.graph) { const p = new Plot(host.querySelector(".g"), { span: q.graph.span, piAxis: q.graph.piAxis, height: 240, quiet: true, label:  tr("Gráfico da pergunta") }); p.set(q.graph); p.read.remove(); p.read = document.createElement("div"); }
    const btns = [...host.querySelectorAll(".opts button")];
    btns.forEach((b, k) => b.onclick = () => {
      const ok = k === q.ok; if (ok) score++;
      btns.forEach((x, j) => { x.disabled = true; if (j === q.ok) { x.classList.add("ok"); x.insertAdjacentText("beforeend", "  ✓"); } });
      if (!ok) { b.classList.add("no"); b.insertAdjacentText("beforeend", "  ✗"); }
      const after = host.querySelector(".after");
      after.innerHTML = `<div class="fb ${ok ? "ok" : "no"}"><strong>${ok ?  tr("Certo!") :  tr("Ainda não.")}</strong> ${q.why}</div><button type="button" class="primary">${i + 1 < list.length ?  tr("Próxima pergunta") :  tr("Ver resultado")}</button>`;
      tex(after);
      after.querySelector("button").onclick = () => { i++; i < list.length ? show() : end(); };
      after.querySelector("button").focus({ preventScroll: true });
    });
  };
  const end = () => {
    const pct = Math.round(score / list.length * 100); saveBest(id, pct);
    host.innerHTML =  tr`<div class="card"><h2>Acertaste ${score} de ${list.length} (${pct}%)</h2><p>${pct >= 85 ?  tr("Excelente, dominas este teste.") : pct >= 50 ?  tr("Bom caminho. Revê as explicações das que falhaste e tenta outra vez.") :  tr("Volta a «Perceber» e a «Explorar», depois tenta de novo. É assim que se aprende.")}</p><button type="button" class="primary">Novo teste</button></div>`;
    host.querySelector("button").onclick = start;
  };
  host.innerHTML =  tr`<div class="card"><h2>Testa o que aprendeste</h2><p>${total} perguntas com números gerados na hora, por isso cada teste é diferente.${best[id] !== undefined ?  tr` O teu melhor resultado: <strong>${best[id]}%</strong>.` : ""}</p><button type="button" class="primary">Começar teste</button></div>`;
  host.querySelector("button").onclick = start;
}

/* ---------- exemplo ---------- */
function example(host, ex) {
  const card = el( tr`<div class="card"><h2>Cria o teu exemplo</h2><p>Escreve os valores (podes usar vírgula ou frações como 1/2) e vê a resolução passo a passo.</p><form novalidate><div class="fields"></div><div class="row"><button type="submit" class="primary">Resolver</button><button type="button" class="rand">Gerar ao acaso</button>${(ex.presets || []).map(p => `<button type="button" class="preset">${p[0].replace(/</g, "&lt;")}</button>`).join("")}</div></form><p class="error" role="alert"></p><div class="out" aria-live="polite"></div></div>`);
  host.appendChild(card);
  if (ex.fields.length > 6) card.querySelector(".fields").classList.add("grid4");
  const box = card.querySelector(".fields"), err = card.querySelector(".error"), out = card.querySelector(".out");
  const inputs = {};
  ex.fields.forEach(([k, label, def, type]) => {
    const l = el(`<label>${label}<input id="ex${++uid}" autocomplete="off" data-kb="${type === "expr" ? ex.kb || "expr" : type === "digits" ? "digitos" : "num"}" ${type === "expr" ? 'class="wide"' : ""}></label>`);
    inputs[k] = l.querySelector("input"); inputs[k].value = def; box.appendChild(l);
  });
  const run = (animate = true) => {
    out.reveal?.stop(); err.textContent = ""; out.innerHTML = "";
    try {
      const v = {};
      for (const [k, label, , type] of ex.fields) {
        const raw = inputs[k].value.trim();
        if (type === "expr") v[k] = raw;
        else if (type === "digits") { if (!/^\d{0,8}$/.test(raw)) throw new Error( tr`«${label}» aceita apenas algarismos (até 8).`); v[k] = raw; }
        else { v[k] = parseNum(raw); if (!isFinite(v[k]) || Math.abs(v[k]) > 1e6) throw new Error( tr`«${label}» precisa de um número (até um milhão).`); }
      }
      const r = ex.make(v);
      out.innerHTML =  tr`<h3>Resolução</h3><ol class="steps">${r.steps.map(s => `<li>${s}</li>`).join("")}</ol>`;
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
/* introdução em estilo de manual (i18n/intro-*.js); as tabelas vêm do próprio tema */
function introHtml(t) {
  const text = window.INTRO?.[t.id], table = String(t.intro || "").match(/<div class="tablewrap">[\s\S]*<\/div>/)?.[0] || "";
  return text ? text.replace("<!--tabela-->", table) : t.intro;
}
/* cabeçalho de cada folha: número da lição e data, como no caderno */
const licao = titulo => `<p class="licao"><span>${titulo}</span><span>${new Date().toLocaleDateString(LANG, { day: "numeric", month: "long", year: "numeric" })}</span></p>`;
const TABS = [["perceber",  tr("Introdução")], ["teoria", tr("Teoria")], ["explorar",  tr("Explorar")], ["exemplo",  tr("Exemplo")], ["teste",  tr("Teste")]];
function topicPage(t, tab) {
  if (!TABS.some(x => x[0] === tab)) tab = "perceber";
  main.innerHTML =  tr`${licao( tr`Lição n.º ${TOPICS.indexOf(t) + 1}`)}<h1>${t.title}</h1><p><b>Sumário:</b> ${t.sub}.</p><div class="tabs" role="tablist">${TABS.map(([k, l]) => `<button type="button" role="tab" aria-selected="${k === tab}" data-k="${k}">${l}</button>`).join("")}</div><div id="pane"></div>`;
  window.inverseMode = tab === "explorar" || tab === "exemplo" ? INVERSE[t.id] : null;
  /* o tema do logaritmo já desenha a exponencial, que é a inversa */
  if (t.id === "logaritmo" && tab === "explorar") window.inverseMode = null;
  main.querySelectorAll("[data-k]").forEach(b => b.onclick = () => { location.hash = `${t.id}-${b.dataset.k}`; });
  const pane = document.getElementById("pane"), idx = TOPICS.indexOf(t);
  if (tab === "perceber") {
    const next = TOPICS[idx + 1];
    pane.innerHTML =  tr`<div class="card">${introHtml(t)}</div><div class="row"><a class="btn primary" href="#${t.id}-explorar">Explorar o gráfico</a>${next ?  tr`<a class="btn" href="#${next.id}">Tema seguinte: ${next.title}</a>` : ""}</div>`;
    /* fora do tr: a chave da tradução não muda */
    pane.querySelector(".card").classList.add("manual");
    if (t.nograph) pane.querySelector(".row .btn").textContent = L("Explorar", "Explore", "Explorar");
    if (window.INVERSA?.[t.id]) pane.querySelector(".card").insertAdjacentHTML("beforeend", `<div class="inversa">${window.INVERSA[t.id]}</div>`);
    tex(pane);
  } else if (tab === "teoria") {
    const c = el(`<div class="card teoria">${window.TEORIA?.[t.id] || ""}</div>`); pane.appendChild(c); tex(c);
  } else if (tab === "explorar") {
    const c = el( tr`<div class="card"><p>Varia os parâmetros e analisa o efeito no gráfico. O gráfico pode ser arrastado e ampliado; o cursor indica as coordenadas.</p></div>`); pane.appendChild(c); if (t.nograph) c.firstElementChild.remove(); t.lab(c);
  } else if (tab === "exemplo") example(pane, t.example);
  else quiz(pane, t.id, t.quiz, 6);
}
function home() {
  const done = TOPICS.filter(t => best[t.id] >= 70).length;
  main.innerHTML =  tr`${licao( tr("Caderno de Matemática"))}<h1>Funções, sucessões, cálculo e álgebra</h1><p>Cada tema inclui uma introdução, a teoria, um gráfico interativo, exemplos resolvidos e um teste. Testes concluídos com 70% ou mais: <strong>${done}</strong> de ${TOPICS.length}.</p><a class="card calclink" href="#laboratorio"><strong>Calcular expressão</strong><span>Escreve uma função ou equação e vê a resolução passo a passo e o gráfico.</span></a>` +
    GROUPS.map(g => `<h2>${g}</h2><div class="tiles">${TOPICS.filter(t => t.group === g).map(t => `<a class="tile" href="#${t.id}">${t.thumb ? `<canvas data-id="${t.id}"></canvas>` : `<div class="sym" aria-hidden="true">${t.sym}</div>`}<span>${t.title}</span><small>${t.sub}${best[t.id] !== undefined ? ` · ${best[t.id]}%` : ""}</small></a>`).join("")}</div>`).join("");
  main.querySelector("h1").textContent = L("Matemática e programação", "Mathematics and programming", "Matemáticas y programación");
  main.querySelector("h1 + p").innerHTML = `${L("Cada tema inclui uma introdução, a teoria, uma exploração interativa, exemplos resolvidos e um teste. Testes concluídos com 70% ou mais:", "Each topic has an introduction, the theory, an interactive exploration, worked examples and a test. Tests passed with 70% or more:", "Cada tema incluye una introducción, la teoría, una exploración interactiva, ejemplos resueltos y un test. Tests superados con 70% o más:")} <strong>${done}</strong> ${L("de", "of", "de")} ${TOPICS.length}.`;
  thumbs();
}
function thumbs() {
  main.querySelectorAll("canvas[data-id]").forEach(cv => {
    const t = TOPICS.find(x => x.id === cv.dataset.id), { ctx, w, h } = sizeCanvas(cv, 96);
    paint(ctx, w, h, { cx: 0, cy: 0, span: 12 }, { fns: [{ f: t.thumb, width: 2.6 }] }, { bare: true });
  });
}
function general() {
  main.innerHTML =  tr`${licao( tr("Ficha de avaliação"))}<h1>Teste geral</h1><p>Doze perguntas misturadas de todos os temas.</p><div id="pane"></div>`;
  quiz(document.getElementById("pane"), "geral", shuffle(TOPICS).slice(0, 12).map(t => () => pick(t.quiz)()), 12);
}
let writtenId = null;
function render() {
  PAGE.hold();
  PLOTS.forEach(p => p.ro.disconnect()); PLOTS.clear();
  const r = route(), t = TOPICS.find(x => x.id === r.id);
  window.inverseMode = null;
  nav.classList.remove("open"); menuBtn.setAttribute("aria-expanded", false);
  if (t) topicPage(t, r.tab); else if (r.id === "laboratorio") calculator(); else if (r.id === "teste-geral") general(); else home();
  drawNav();
  const page = route().id;
  if (page !== render.page && !document.startViewTransition) { main.classList.remove("turn"); void main.offsetWidth; main.classList.add("turn"); }
  render.page = page;
  /* ao trocar só de separador, escreve-se o que mudou */
  writePage((writtenId === route().id && document.getElementById("pane")) || main);
  writtenId = route().id;
  if (!PAGE.busy) rise(main.querySelectorAll(".tile"));
}
/* os cartões surgem à medida que se desliza a folha */
const riser = window.IntersectionObserver && new IntersectionObserver(seen => seen.filter(s => s.isIntersecting).forEach((s, i) => { s.target.style.transitionDelay = i * 45 + "ms"; s.target.classList.add("seen"); setTimeout(() => { s.target.classList.remove("wait", "seen"); s.target.style.transitionDelay = ""; }, 900); riser.unobserve(s.target); }));
function rise(nodes) {
  if (!riser || CALM.matches || lighten("folha")) return;
  nodes.forEach(n => { n.classList.add("wait"); riser.observe(n); });
}
let lastId = "";
window.addEventListener("hashchange", () => {
  const id = route().id, change = () => { render(); if (id !== lastId) window.scrollTo(0, 0); lastId = id; };
  /* entre páginas diferentes, a folha enrola-se */
  if (document.startViewTransition && !CALM.matches && id !== lastId) curlPage(change); else change();
});
window.addEventListener("resize", thumbs);
lastId = route().id;
render();
/* os gráficos usam a letra do caderno assim que ela carrega */
redrawLetters();

/* com a aplicação já no ecrã e parada, o editor de fórmulas fica preparado */
setTimeout(() => (window.requestIdleCallback || setTimeout)(() => loadMathLive().catch(() => {})), 2500);
