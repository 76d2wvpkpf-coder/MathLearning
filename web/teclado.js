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
  /* como no iOS: apagar sempre no canto superior direito, 1 2 3 em cima, mudar de página em baixo à esquerda,
     confirmar em baixo à direita; todas as páginas têm quatro filas, para nada mudar de sítio */
  const vazia = ["", null], ponto = () => [virgula, typeof DECT === "undefined" ? virgula : DECT];
  /* a primeira fila acaba sempre no apagar; o que sobra fica em branco */
  const pagina = (nome, cols, teclas) => {
    const k = teclas.slice();
    k.splice(cols - 1, 0, APAGAR);
    return { nome, cols, teclas: k.concat(Array(Math.max(0, cols * 4 - k.length)).fill(vazia)) };
  };
  const contas = (dividir, vezes, menos, soma, abre, fecha, ultima) => pagina("123", 5, linha(
    t("1 2 3"), [dividir],
    t("4 5 6"), [vezes, abre],
    t("7 8 9"), [menos, fecha],
    [ponto(), ["0", "0"], ["x", "x"], soma, ultima]));
  const paginas = {
    /* nas fórmulas a divisão escreve-se como no caderno, em fração */
    mat: () => [
      contas(tecla("a⁄b"), tecla("×"), tecla("−"), tecla("+"), tecla("("), tecla(")"), tecla("=")),
      pagina("xⁿ √", 5, T("x²", "x³", "xⁿ", "x⁻¹", "√", "∛", "ⁿ√", "|x|", "eˣ", "10ˣ", "π", "e", "i", "°", "<", ">", "≤", "≥")),
      pagina("f(x)", 5, linha(T("sin", "cos", "tan", "ln", "sin⁻¹", "cos⁻¹", "tan⁻¹", "log"), [vazia],
        T("cot", "sec", "cosec", "log₂"), [vazia], T("sinh", "cosh", "tanh", "logₙ"))),
      pagina("∫ Σ", 5, linha(doGrupo(4), T("n!", "Cⁿₖ"))),
      /* para escrever nomes: raiz, sen, lim… */
      pagina("abc", 10, linha(t("q w e r t y u i o p a s d f g h j k l z x c v b n m"), [ESPACO], [[";", ";"]], t("( ) ^ / =")))],
    num: () => [pagina("123", 4, linha(t("1 2 3"), t("4 5 6"), [["/", "/"]], t("7 8 9"), [["−", "-"]], [ponto(), ["0", "0"]]))],
    digitos: () => [pagina("123", 4, linha(t("1 2 3"), t("4 5 6"), [vazia], t("7 8 9"), [vazia, vazia, ["0", "0"]]))],
    dados: () => [pagina("123", 4, linha(t("1 2 3"), t("4 5 6"), [ESPACO], t("7 8 9"), [[";", ";"]], [ponto(), ["0", "0"], ["−", "-"]]))],
    poli: () => [contas(["÷", "/"], ["×", "*"], ["−", "-"], ["+", "+"], ["(", "("], [")", ")"], ["^", "^"]),
      pagina("xⁿ √", 5, [["²", "²"], ["³", "³"], ["√", "√("], ["|x|", "|"], ["π", "π"], ["e", "e"], ["=", "="], ESPACO])],
    expr: () => [...paginas.poli(), pagina("f(x)", 4, ["sin", "cos", "tan", "ln", "log", "exp", "sqrt", "cbrt", "abs"].map(f => [f, f + "("]))],
    logica: () => [pagina("A∧B", 6, linha(t("A B C D E"), t("F ¬ ∧ ∨ ⊕ →"), t("↔ ( ) 0 1"), [ESPACO]))],
    letras: () => [pagina("ABC", 11, linha(t("Q W E R T Y U I O P"), t("A S D F G H J K L Ç"), [vazia, vazia, vazia], t("Z X C V B N M")))]
  };

  const painel = document.createElement("div");
  painel.className = "teclado"; painel.hidden = true;
  painel.setAttribute("role", "group"); painel.setAttribute("aria-label", L("Teclado", "Keyboard", "Teclado"));
  document.body.appendChild(painel);
  let campo = null, layout = [], aberta = 0, tipo = "";

  const serve = e => e?.matches?.("math-field, input:not([type]), input[type=text]:not([data-kb=nativo])");
  const mat = () => campo.tagName === "MATH-FIELD";
  /* sem isto aparecia também o teclado do aparelho */
  const calar = () => document.querySelectorAll("#main input:not([type]), #main input[type=text]:not([data-kb=nativo])").forEach(i => { if (i.inputMode !== "none") i.inputMode = "none"; });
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
    const p = layout[aberta];
    const fila = (classe, ...filhos) => { const d = document.createElement("div"); d.className = classe; d.append(...filhos); return d; };
    const folga = () => Object.assign(document.createElement("span"), { className: "folga" });
    /* por cima, como a barra do iOS: as setas e o OK */
    const setas = (tipo === "mat" ? [ESQ, DIR, CIMA, BAIXO] : [ESQ, DIR]).map(k => { const b = botao(k); b.className = "seta"; return b; });
    const esconder = botao([L("OK", "Done", "OK"), "@esconder"]); esconder.className = "fechar";
    if (tipo === "mat") { const sys = botao(["⌨︎", "@sistema", (/Android/.test(navigator.userAgent) ? L("Teclado do Android", "Android keyboard", "Teclado de Android") : L("Teclado do iPhone", "iPhone keyboard", "Teclado del iPhone"))]); sys.className = "seta"; setas.push(sys); }
    const grelha = fila("grelha", ...p.teclas.map(botao));
    grelha.style.setProperty("--cols", p.cols);
    const abas = layout.length > 1 ? layout.map((q, i) => { const b = botao([q.nome, `@pagina${i}`]); b.className = i === aberta ? "aba sel" : "aba"; return b; }) : [folga()];
    painel.replaceChildren(fila("topo", ...setas, folga(), esconder), grelha, fila("fila", ...abas, botao(FIM)));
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
      if (campo.typed?.insert(v)) return;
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
      if (mat()) { if (campo.typed?.back()) return; campo.executeCommand("deleteBackward"); }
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
    esconder() { campo?.blur(); fechar(); },
    sistema() { window.CALC_SWITCH?.(); }
  };
  /* como no aparelho: a tecla tocada fica realçada e, nas que escrevem, salta um balão por cima do dedo */
  function realcar(b) {
    const desde = performance.now();
    let balao = null;
    b.classList.add("carregada");
    const v = b.dataset.v;
    if (!v.startsWith("@") && v !== " ") {
      const r = b.getBoundingClientRect(), w = Math.max(r.width * 1.45, 52), x = Math.max(3, Math.min(innerWidth - w - 3, r.left + r.width / 2 - w / 2));
      balao = document.body.appendChild(Object.assign(document.createElement("div"), { className: "balao", textContent: b.textContent }));
      balao.classList.toggle("longo", b.textContent.length > 3);
      balao.style.cssText = `left:${x}px;top:${r.bottom - r.height * 2.35}px;width:${w}px;height:${r.height * 2.35}px;--esq:${r.left - x}px;--dir:${x + w - r.right}px`;
    }
    const largar = () => {
      removeEventListener("pointerup", largar); removeEventListener("pointercancel", largar);
      /* um toque muito rápido também se tem de ver */
      setTimeout(() => { b.classList.remove("carregada"); balao?.remove(); }, Math.max(0, 160 - (performance.now() - desde)));
    };
    addEventListener("pointerup", largar); addEventListener("pointercancel", largar);
  }
  /* as teclas não tiram o foco ao campo */
  painel.addEventListener("pointerdown", e => {
    e.preventDefault();
    const b = e.target.closest("button");
    if (b && !b.disabled) realcar(b);
  });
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
