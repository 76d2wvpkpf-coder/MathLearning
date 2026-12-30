"use strict";
/* iPhone e iPad: um teclado em baixo, como o do aparelho, só com o que cada campo aceita.
   O campo diz qual quer em data-kb (num, digitos, expr, poli, dados, logica, letras); as fórmulas usam «mat». */
(() => {
  if (!matchMedia("(pointer: coarse)").matches) return;
  document.documentElement.classList.add("tk");
  const virgula = L(",", ".", ","), mais = L("Próximo", "Next", "Siguiente");

  /* uma tecla: [o que se vê, o que escreve, nome para quem ouve]; «@…» é um comando */
  const APAGAR = ["⌫", "@apagar", L("Apagar", "Delete", "Borrar")], ESQ = ["←", "@esq", L("Cursor para a esquerda", "Cursor left", "Cursor a la izquierda")],
    DIR = ["→", "@dir", L("Cursor para a direita", "Cursor right", "Cursor a la derecha")], CIMA = ["↑", "@cima", L("Subir (numerador)", "Up (numerator)", "Subir (numerador)")],
    BAIXO = ["↓", "@baixo", L("Descer (denominador)", "Down (denominator)", "Bajar (denominador)")], FIM = ["⏎", "@enter", L("Confirmar", "Enter", "Confirmar")],
    ESPACO = ["␣", " ", L("Espaço", "Space", "Espacio")];
  const t = v => v.split(" ").map(c => [c, c]);
  const linha = (...k) => k.flat(1);
  const num = (a, b, c) => [...t(a), ...t(b), ...t(c)];

  /* fórmulas: as mesmas teclas que a calculadora tem na página */
  const doGrupo = (i, fora = []) => (typeof KEYS === "undefined" ? [] : KEYS[i].keys).filter(k => !fora.includes(k[0])).map(([l, ins, d]) => [l, ins ?? l, d]);
  const tecla = l => { for (let i = 0; i < KEYS.length; i++) { const k = KEYS[i].keys.find(k => k[0] === l); if (k) return [k[0], k[1] ?? k[0], k[2]]; } return [l, l]; };
  const T = (...l) => l.map(tecla);
  const controlos = [ESQ, DIR, CIMA, BAIXO, APAGAR, FIM], vazia = ["", null];
  /* as páginas do mesmo teclado têm a mesma altura: o que sobra fica em branco */
  const cheia = (cols, teclas) => teclas.concat(Array(Math.max(0, cols * 4 - teclas.length)).fill(vazia));
  const outra = (nome, cols, teclas) => ({ nome, cols, teclas: cheia(cols, teclas), extra: controlos });
  /* a primeira página: só os algarismos e as contas de sempre */
  const contas = (abre, fecha, vezes, dividir, menos, mais_, igual, quinta) => ({ nome: "123", cols: 5, extra: [], teclas: linha(
    [abre, fecha, igual, ["x", "x"], APAGAR],
    t("7 8 9"), [dividir, ESQ],
    t("4 5 6"), [vezes, DIR],
    t("1 2 3"), [menos, quinta],
    [vazia, ["0", "0"], [virgula, typeof DECT === "undefined" ? virgula : DECT], mais_, FIM]) });
  const paginas = {
    mat: () => [
      { ...contas(tecla("("), tecla(")"), tecla("×"), tecla("÷"), tecla("−"), tecla("+"), tecla("="), tecla("a⁄b")) },
      outra("xⁿ √", 5, T("x²", "x³", "xⁿ", "x⁻¹", "√", "∛", "ⁿ√", "|x|", "eˣ", "10ˣ", "π", "e", "i", "°", "<", ">", "≤", "≥")),
      outra("f(x)", 3, linha(T("sin", "cos", "tan", "sin⁻¹", "cos⁻¹", "tan⁻¹", "ln", "log", "log₂", "logₙ"))),
      outra("trig", 3, T("cot", "sec", "cosec", "sinh", "cosh", "tanh")),
      outra("∫ Σ", 4, linha(doGrupo(4), T("n!", "Cⁿₖ")))],
    num: () => [{ nome: "123", cols: 5, teclas: linha(t("1 2 3"), [["−", "-"], APAGAR], t("4 5 6"), [["/", "/"], ESQ], t("7 8 9"), [[virgula, virgula], DIR], [["", null], ["0", "0"], ["", null], ["", null], FIM]), extra: [] }],
    digitos: () => [{ nome: "123", cols: 4, teclas: linha(t("1 2 3"), [APAGAR], t("4 5 6"), [ESQ], t("7 8 9"), [DIR], [["", null], ["0", "0"], ["", null], FIM]), extra: [] }],
    dados: () => [{ nome: "123", cols: 4, teclas: linha(t("1 2 3"), [APAGAR], t("4 5 6"), [ESPACO], t("7 8 9"), [[";", ";"]], [[virgula, virgula], ["0", "0"], ["−", "-"]], [FIM]), extra: [ESQ, DIR] }],
    poli: () => [contas(["(", "("], [")", ")"], ["×", "*"], ["÷", "/"], ["−", "-"], ["+", "+"], ["=", "="], ["^", "^"]),
      outra("xⁿ √", 4, [["²", "²"], ["³", "³"], ["√", "√("], ["|x|", "|"], ["π", "π"], ["e", "e"], ESPACO])],
    expr: () => [...paginas.poli(), outra("f(x)", 3, ["sin", "cos", "tan", "ln", "log", "exp", "sqrt", "cbrt", "abs"].map(f => [f, f + "("]))],
    logica: () => [{ nome: "A∧B", cols: 6, teclas: linha(t("A B C D E F"), t("¬ ∧ ∨ ⊕ → ↔"), t("( ) 0 1"), [ESPACO, APAGAR]), extra: [ESQ, DIR, FIM] }],
    letras: () => [{ nome: "ABC", cols: 10, teclas: linha(t("Q W E R T Y U I O P"), t("A S D F G H J K L Ç"), [["", null]], t("Z X C V B N M"), [APAGAR, ["", null]]), extra: [ESQ, DIR, FIM] }]
  };

  const painel = document.createElement("div");
  painel.className = "teclado"; painel.hidden = true;
  painel.setAttribute("role", "group"); painel.setAttribute("aria-label", L("Teclado", "Keyboard", "Teclado"));
  document.body.appendChild(painel);
  let campo = null, layout = [], aberta = 0, tipo = "";

  const serve = e => e?.matches?.("math-field, input:not([type]), input[type=text]");
  const mat = () => campo.tagName === "MATH-FIELD";
  /* sem isto aparecia também o teclado do aparelho */
  const calar = () => document.querySelectorAll("#main input:not([type]), #main input[type=text]").forEach(i => { if (i.inputMode !== "none") i.inputMode = "none"; });
  new MutationObserver(calar).observe(document.getElementById("main"), { childList: true, subtree: true });

  const botao = ([rotulo, valor, nome]) => {
    const b = document.createElement("button");
    b.type = "button"; b.textContent = rotulo;
    if (valor === null) { b.className = "vazia"; b.disabled = true; return b; }
    if (nome) b.setAttribute("aria-label", nome);
    if (valor.startsWith("@") || valor === " ") b.className = valor === "@enter" ? "ok" : "cinza";
    b.dataset.v = valor;
    return b;
  };
  function desenhar() {
    const p = layout[aberta], topo = document.createElement("div"), grelha = document.createElement("div");
    topo.className = "topo"; grelha.className = "grelha"; grelha.style.setProperty("--cols", p.cols);
    if (layout.length > 1) layout.forEach((q, i) => {
      const b = botao([q.nome, `@pagina${i}`]); b.className = i === aberta ? "aba sel" : "aba"; topo.appendChild(b);
    });
    topo.appendChild(Object.assign(document.createElement("span"), { className: "folga" }));
    const esconder = botao([L("OK", "Done", "OK"), "@esconder"]); esconder.className = "fechar"; topo.appendChild(esconder);
    p.teclas.forEach(k => grelha.appendChild(botao(k)));
    const fundo = document.createElement("div");
    fundo.className = "fila"; p.extra.forEach(k => fundo.appendChild(botao(k)));
    painel.replaceChildren(topo, grelha, ...(p.extra.length ? [fundo] : []));
    arrumar();
  }
  /* a página ganha espaço em baixo e o campo não fica tapado */
  function arrumar() {
    const alto = painel.hidden ? 0 : painel.offsetHeight;
    document.body.style.paddingBottom = alto ? `${alto}px` : "";
    if (!alto || !campo) return;
    const r = campo.getBoundingClientRect(), livre = innerHeight - alto - 12;
    if (r.bottom > livre) scrollBy({ top: r.bottom - livre, behavior: "smooth" });
  }
  function abrir(e) {
    campo = e;
    const novo = e.tagName === "MATH-FIELD" ? "mat" : paginas[e.dataset.kb] ? e.dataset.kb : "num";
    if (novo !== tipo || painel.hidden) { tipo = novo; layout = paginas[novo](); aberta = 0; painel.hidden = false; desenhar(); }
    else arrumar();
  }
  function fechar() { painel.hidden = true; campo = null; document.body.style.paddingBottom = ""; }

  function escrever(v) {
    if (mat()) {
      if (["=", "<", ">", "\\le ", "\\ge "].includes(v)) leaveGroups(campo);
      campo.insert(v, { focus: true, selectionMode: "placeholder", format: "latex" });
    } else {
      const a = campo.selectionStart ?? campo.value.length, b = campo.selectionEnd ?? a;
      campo.setRangeText(v, a, b, "end");
    }
    campo.dispatchEvent(new Event("input", { bubbles: true }));
  }
  const comandos = {
    apagar() {
      if (mat()) campo.executeCommand("deleteBackward");
      else { const a = campo.selectionStart, b = campo.selectionEnd; if (!b) return; campo.setRangeText("", a === b ? a - 1 : a, b, "end"); }
      campo.dispatchEvent(new Event("input", { bubbles: true }));
    },
    esq() { if (mat()) campo.executeCommand("moveToPreviousChar"); else { const p = Math.max(0, campo.selectionStart - 1); campo.setSelectionRange(p, p); } },
    dir() { if (mat()) campo.executeCommand("moveToNextChar"); else { const p = Math.min(campo.value.length, campo.selectionEnd + 1); campo.setSelectionRange(p, p); } },
    cima() { if (mat()) campo.executeCommand("moveUp"); },
    baixo() { if (mat()) campo.executeCommand("moveDown"); },
    enter() {
      const e = campo, form = e.closest("form");
      /* nas grelhas passa à casa seguinte */
      if (e.dataset.m) { const casas = [...document.querySelectorAll("#main input[data-m]")], n = casas[casas.indexOf(e) + 1]; if (n) { n.focus(); n.select(); return; } }
      e.blur(); fechar();
      if (form) form.requestSubmit(); else e.dispatchEvent(new Event("change", { bubbles: true }));
    },
    esconder() { campo?.blur(); fechar(); }
  };
  /* as teclas não tiram o foco ao campo */
  painel.addEventListener("pointerdown", e => e.preventDefault());
  painel.addEventListener("mousedown", e => e.preventDefault());
  painel.addEventListener("click", e => {
    const v = e.target.closest("button")?.dataset.v;
    if (v === undefined) return;
    if (v.startsWith("@pagina")) { aberta = +v.slice(7); return desenhar(); }
    if (v === "@esconder") return comandos.esconder();
    if (!campo?.isConnected) return fechar();
    if (v.startsWith("@")) comandos[v.slice(1)]();
    else escrever(v);
  });
  document.addEventListener("focusin", e => { if (serve(e.target)) abrir(e.target); });
  document.addEventListener("focusout", () => setTimeout(() => { if (!serve(document.activeElement)) fechar(); }, 60));
  addEventListener("hashchange", fechar);
})();
