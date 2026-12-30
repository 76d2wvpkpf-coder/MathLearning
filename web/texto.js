"use strict";
/* «Escrever em texto»: o que se escreve numa linha (x^3, raiz(x), int(x^2; 0; 2)…) passa para os sinais do caderno.
   É tolerante: o que ainda falta aparece como uma caixa por preencher. */
const TEXTO = (() => {
  /* palavras que valem por sinais */
  const WORDS = [
    [/\*\*/g, "^"], [/<=/g, "≤"], [/>=/g, "≥"], [/->/g, "→"], [/[−–]/g, "-"],
    [/\bao\s+quadrado\b/g, "²"], [/\bao\s+cubo\b/g, "³"], [/\belevad[oa]\s+(a|à|ao)(?=[\s(\d]|$)/g, "^"],
    [/\bra[ií]z\s+quadrada\s+de\b/g, "√"], [/\bra[ií]z\s+c[úu]bica\s+de\b/g, "∛"], [/\bra[ií]z\s+de\b/g, "√"],
    [/\b(a\s+)?dividir\s+por\b|\bdividido\s+por\b|\bsobre\b/g, "/"], [/\bvezes\b/g, "*"], [/\bmais\b/g, "+"], [/\bmenos\b/g, "-"],
    [/\bsomat[óo]rio\b/g, "sum"], [/\bm[óo]dulo\b/g, "abs"], [/\b(infinito|inf)\b/g, "∞"], [/\bgraus?\b/g, "°"]
  ];
  const NAMES = ["derivada", "integral", "primitiva", "limite", "fatorial", "arcsen", "arcsin", "arccos", "arctan", "arctg", "cosec", "sinh", "senh", "cosh", "tanh", "cotg", "asin", "acos", "atan", "sqrt", "cbrt", "raiz", "comb",
    "sin", "sen", "cos", "tan", "cot", "sec", "csc", "log", "abs", "exp", "int", "lim", "sum", "tgh", "tg", "ln", "pi"];
  const ALIAS = { arcsen: "asin", arcsin: "asin", arccos: "acos", arctan: "atan", arctg: "atan", sen: "sin", tg: "tan", senh: "sinh", tgh: "tanh", cosec: "csc", cotg: "cot", sqrt: "raiz", integral: "int", primitiva: "int", limite: "lim" };
  const FN = { sin: "\\sin", cos: "\\cos", tan: "\\tan", cot: "\\cot", sec: "\\sec", csc: "\\csc", sinh: "\\sinh", cosh: "\\cosh", tanh: "\\tanh", asin: "\\arcsin", acos: "\\arccos", atan: "\\arctan", ln: "\\ln", log: "\\log" };
  const HOLE = "\\placeholder{}";
  /* marca onde está o cursor dentro do que ainda se está a escrever */
  const CARET = "⌶";

  function tokens(src) {
    let s = String(src).toLowerCase();
    for (const [re, to] of WORDS) s = s.replace(re, to);
    const out = [];
    for (const [t] of s.matchAll(/\d+(?:[.,]\d+)?|\p{L}+|\S/gu)) {
      if (!/^[a-zà-ÿ]{2,}$/.test(t)) { out.push(t); continue; }
      /* «2xsin» → x, sin: os nomes de função separam-se; o resto são letras */
      for (let i = 0; i < t.length;) {
        const name = NAMES.find(n => t.startsWith(n, i));
        if (name) { out.push(name); i += name.length; } else out.push(t[i++]);
      }
    }
    return out;
  }

  function convert(tk) {
    let i = 0;
    const peek = () => tk[i];
    const eat = t => tk[i] === t && (i++, true);
    const starts = t => t !== undefined && (/^[\d\p{L}π∞√∛(⌶]/u.test(t));
    const parens = x => `\\left(${x}\\right)`;
    /* numa fração, numa raiz ou num expoente os parênteses de fora já não são precisos */
    const bare = node => node.inner ?? node.tex;
    const node = (tex, inner) => ({ tex, inner });

    function relation() {
      let out = sum();
      for (;;) {
        const op = { "=": "=", "<": "<", ">": ">", "≤": "\\le ", "≥": "\\ge ", "→": "\\to " }[peek()];
        if (!op) return out;
        i++; out += op + sum();
      }
    }
    function sum() {
      let out = sign() + term();
      while (peek() === "+" || peek() === "-") { const op = tk[i++]; out += op + sign() + term(); }
      return out;
    }
    function sign() { let s = ""; while (peek() === "-" || peek() === "+") s += tk[i++]; return s; }
    function term() {
      let done = "", run = [postfix()];
      const flush = () => { done += run.map(n => n.tex).join(""); run = []; };
      for (;;) {
        const t = peek();
        if (t === "/" || t === ":") {
          i++;
          /* como na calculadora: o que vem antes, sem sinais pelo meio, fica por cima do traço */
          const top = run.length === 1 ? bare(run[0]) : run.map(n => n.tex).join("");
          const s = sign(), below = postfix();
          run = [node(`\\frac{${top}}{${s ? s + below.tex : bare(below)}}`)];
        } else if (t === "*" || t === "·" || t === "×" || t === "÷") {
          i++; flush();
          done += t === "×" ? "\\times " : t === "÷" ? "\\div " : "\\cdot ";
          const s = sign(); run = [postfix()]; done += s;
        } else if (starts(t)) run.push(postfix());
        else { flush(); return done; }
      }
    }
    function postfix() {
      let out = atom();
      for (;;) {
        const t = peek();
        if (t === "^") { i++; out = node(`${out.tex}^{${exponent()}}`); }
        else if (t === "²" || t === "³") { i++; out = node(`${out.tex}^{${t === "²" ? 2 : 3}}`); }
        else if (t === "!") { i++; out = node(out.tex + "!"); }
        else if (t === "°") { i++; out = node(out.tex + "^{\\circ}"); }
        else if (t === "_") { i++; out = node(`${out.tex}_{${bare(atom())}}`); }
        else return out;
      }
    }
    function exponent() {
      const s = sign(), a = postfix();
      return s ? s + a.tex : bare(a);
    }
    /* os argumentos de «nome(a; b; c)», cada um com os seus símbolos; a vírgula seguida de espaço também separa */
    function args() {
      if (!eat("(")) return null;
      const list = [[]];
      for (let depth = 0; i < tk.length; i++) {
        const t = tk[i];
        if (t === "(") depth++;
        else if (t === ")") { if (!depth--) { i++; break; } }
        else if ((t === ";" || t === ",") && !depth) { list.push([]); continue; }
        list[list.length - 1].push(t);
      }
      return list;
    }
    const sub = list => list && list.length ? convert(list) : HOLE;
    /* o argumento de uma função: entre parênteses ou o que vier a seguir («sin 2x») */
    function argument() {
      const list = args();
      if (list) return sub(list[0]);
      if (!starts(peek())) return HOLE;
      const first = postfix();
      return /^\d/.test(first.tex) && /^\p{L}$/u.test(peek() || "") ? first.tex + postfix().tex : bare(first);
    }
    function atom() {
      const t = peek();
      if (t === undefined || /^[)+\-*\/=<>≤≥^;|!:·×÷]$/.test(t) && t !== "|") return node(HOLE);
      i++;
      if (t === CARET) return node("\\top ");
      if (/^\d/.test(t)) return node(t.replace(",", "{,}"));
      if (t === "(") { const inside = relation(); eat(")"); return node(parens(inside), inside); }
      if (t === "|") { const inside = relation(); eat("|"); return node(`\\left|${inside}\\right|`); }
      if (t === "√" || t === "∛") { return node(`\\sqrt${t === "∛" ? "[3]" : ""}{${bare(postfix())}}`); }
      if (t === "π" || t === "pi") return node("\\pi ");
      if (t === "∞") return node("\\infty ");
      if (t === "d" && tk[i] === "/" && tk[i + 1] === "d" && tk[i + 2] === "x") { i += 3; return node(`\\frac{d}{dx}${parens(argument())}`); }
      const name = ALIAS[t] || t;
      /* enquanto só há o nome, fica o nome: transforma-se ao abrir o parêntese */
      if (peek() === CARET) {
        if (FN[name]) return node(FN[name] + " ");
        if (/^(derivada|cbrt|raiz|abs|exp|fatorial|comb|int|lim|sum)$/.test(name)) return node(`\\mathrm{${t}}`);
      }
      if (name === "derivada") return node(`\\frac{d}{dx}${parens(argument())}`);
      if (name === "cbrt") return node(`\\sqrt[3]{${argument()}}`);
      if (name === "raiz") {
        const list = args();
        if (!list) return node(`\\sqrt{${starts(peek()) ? bare(postfix()) : HOLE}}`);
        return node(list.length > 1 ? `\\sqrt[${sub(list[0])}]{${sub(list[1])}}` : `\\sqrt{${sub(list[0])}}`);
      }
      if (name === "abs") return node(`\\left|${argument()}\\right|`);
      if (name === "exp") return node(`e^{${argument()}}`);
      if (name === "fatorial") { const a = argument(); return node((/^[\d\p{L}]+$/u.test(a) ? a : parens(a)) + "!"); }
      if (name === "comb" || name === "c" && peek() === "(" && tk.indexOf(";", i) > 0) { const l = args() || [[]]; return node(`\\binom{${sub(l[0])}}{${sub(l[1])}}`); }
      if (name === "int") {
        const l = args() || [[]];
        return node(`\\int${l.length > 1 ? `_{${sub(l[1])}}^{${sub(l[2])}}` : ""} ${sub(l[0])}\\,dx`);
      }
      if (name === "lim") {
        const l = args() || [[]];
        let to = l[1] || [], side = "";
        const end = to.at(-1) === CARET ? to.length - 2 : to.length - 1;
        if (end > 0 && (to[end] === "+" || to[end] === "-")) { side = `^{${to[end]}}`; to = to.filter((_, k) => k !== end); }
        return node(`\\lim_{x\\to ${sub(to)}${side}} ${sub(l[0])}`);
      }
      if (name === "sum" || t === "σ") {
        const l = args() || [[]], f = l[0] || [], v = f.includes("n") ? "n" : f.includes("k") ? "k" : f.includes("x") ? "x" : "n";
        return node(`\\sum_{${v}=${sub(l[1])}}^{${sub(l[2])}} ${sub(l[0])}`);
      }
      if (FN[name]) {
        let base = "", power = "";
        if (name === "log" && eat("_")) base = bare(atom());
        else if (name === "log" && /^\d+$/.test(peek() || "") && tk[i + 1] === "(") base = tk[i++];
        if (eat("^")) power = exponent();
        const l = args();
        let x;
        if (l && name === "log" && l.length > 1) { base = sub(l[0]); x = sub(l[1]); }
        else x = l ? sub(l[0]) : argument();
        if (power === "-1" && ["sin", "cos", "tan"].includes(name)) return node(`${FN["a" + name]}${parens(x)}`);
        const call = `${FN[name]}${base ? `_{${base}}` : ""}${parens(x)}`;
        return node(power ? `${parens(call)}^{${power}}` : call);
      }
      return node(/^\p{L}$/u.test(t) ? t : HOLE);
    }

    let out = relation();
    while (i < tk.length) { const t = tk[i++]; if (t !== ")") out += relation(); }   /* o que sobrar não se perde */
    return out;
  }
  const toLatex = src => String(src).trim() ? convert(tokens(src)) : "";

  /* ---------- escrever na própria caixa ----------
     A caixa guarda o que foi escrito, tecla a tecla, e mostra sempre a sua conversão: assim o apagar
     recua pela ordem em que se escreveu (x³ → x^ → x). Quem toca a meio passa a editar a fórmula. */
  /* as teclas do ecrã, em texto; as que abrem várias caixas (∫ₐᵇ, lim, Σ…) ficam como estão */
  const KEYTEXT = { "\\div ": "÷", "\\times ": "×", "#@^{#?}": "^", "\\pi ": "π", "\\frac{#@}{#?}": "/", "#@^{2}": "²", "#@^{3}": "³", "#@^{-1}": "^-1",
    "\\sqrt{#0}": "raiz(", "\\sqrt[3]{#0}": "∛(", "\\left|#0\\right|": "|", "e^{#?}": "e^(", "10^{#?}": "10^(", "^{\\circ}": "°", "\\le ": "≤", "\\ge ": "≥",
    "\\log_{2}\\left(#0\\right)": "log_2(", "\\frac{d}{dx}\\left(#0\\right)": "derivada(", "\\int #0\\,dx": "int(", "#@!": "!", "\\infty": "∞" };
  const keyText = ins => {
    if (ins in KEYTEXT) return KEYTEXT[ins];
    const fn = /^\\(ln|log|sin|cos|tan|arcsin|arccos|arctan|cot|sec|csc|sinh|cosh|tanh)\\left\(#0\\right\)$/.exec(ins);
    if (fn) return (fn[1].startsWith("arc") ? "a" + fn[1].slice(3) : fn[1]) + "(";
    return ins.length === 1 ? ins : null;
  };
  /* o que acabou de se transformar, como a correção automática do iPhone */
  const SWAPS = [[/(raiz|sqrt|√)\($/, "√"], [/(cbrt|∛)\($/, "∛"], [/abs\($/, "|x|"], [/(derivada\(|d\/dx)$/, "d⁄dx"], [/(integral|primitiva|int)\($/, "∫"], [/(limite|lim)\($/, "lim"],
    [/(somat[óo]rio|sum)\($/, "Σ"], [/infinito$|inf$/, "∞"], [/pi$/, "π"], [/<=$/, "≤"], [/>=$/, "≥"], [/->$/, "→"], [/ao quadrado$/, "x²"], [/ao cubo$/, "x³"], [/sobre$|dividido por$/, "a⁄b"],
    [/vezes$|\*$/, "·"], [/\bmais$/, "+"], [/\bmenos$/, "−"], [/\^-?[\dxn]$|\*\*$/, "xⁿ"], [/\/$/, "a⁄b"], [/(arcsen|arcsin|asin|arccos|acos|arctan|atan|sinh|cosh|tanh|sen|sin|cos|tan|tg|cot|sec|ln|log)\($/, "ƒ"]];
  function flash(mf, src) {
    const hit = SWAPS.map(([re, to]) => [re.exec(src.toLowerCase()), to]).find(h => h[0]);
    if (!hit) return;
    const from = hit[0][0].replace(/\($/, ""), to = hit[1] === "ƒ" ? from : hit[1];
    document.querySelectorAll(".troca").forEach(e => e.remove());
    mf.classList.remove("trocou"); void mf.offsetWidth; mf.classList.add("trocou");
    const box = mf.getBoundingClientRect(), chip = document.body.appendChild(document.createElement("div"));
    chip.className = "troca"; chip.setAttribute("aria-hidden", "true");
    chip.innerHTML = "<s></s><b></b>"; chip.firstChild.textContent = from; chip.lastChild.textContent = to;
    chip.style.left = `${box.left + scrollX + 12}px`; chip.style.top = `${box.top + scrollY - 30}px`;
    setTimeout(() => chip.remove(), 1300);
  }
  function box(mf, initial, changed) {
    let src = typeof initial === "string" ? initial : null, shown = null, caret = -1;
    function render() {
      mf.setValue(src ? convert(tokens(src + CARET)) : "", { silenceNotifications: true });
      let at = -1;
      for (let i = 0; i <= mf.lastOffset && at < 0; i++) if (mf.getElementInfo(i)?.latex === "\\top") at = i;
      if (at >= 0) { mf.position = at; mf.executeCommand("deleteBackward"); }
      shown = mf.value; caret = mf.position;
      changed();
    }
    /* continua a ser «escrita»? só se ninguém tiver mexido na fórmula por outro lado */
    const typing = () => {
      if (!mf.value) { src = ""; return true; }
      return src !== null && mf.value === shown && (mf.position === caret || mf.position === mf.lastOffset) && mf.selectionIsCollapsed;
    };
    const api = {
      type(text) {
        if (!typing()) { src = null; return false; }
        src += text; render(); flash(mf, src); return true;
      },
      back() {
        if (!typing() || !src) { src = null; return false; }
        src = [...src].slice(0, -1).join(""); render(); return true;
      },
      insert(ins) { const t = keyText(ins); if (t === null) { src = null; return false; } return api.type(t); },
      set(text) { src = text; render(); },
      forget() { src = null; },
      source: () => src !== null && mf.value === shown ? src : null
    };
    mf.typed = api;
    mf.addEventListener("keydown", e => {
      if (e.metaKey || e.ctrlKey || e.isComposing) return;
      const done = e.key === "Backspace" ? api.back() : e.key.length === 1 && api.type(e.key);
      if (done) { e.preventDefault(); e.stopImmediatePropagation(); }
    }, { capture: true });
    /* os acentos mortos (o «^» no teclado português) só chegam no fim da composição */
    mf.addEventListener("compositionend", e => { if (src !== null && e.data) setTimeout(() => { src += e.data; render(); flash(mf, src); }); });
    mf.addEventListener("paste", e => {
      const text = e.clipboardData?.getData("text/plain");
      if (text && !/\\/.test(text) && typing()) { e.preventDefault(); e.stopImmediatePropagation(); api.type(text); }
    }, { capture: true });
    if (src) { render(); }
    return api;
  }

  /* ---------- o glossário ---------- */
  const T = (pt, en, es) => L(pt, en, es);
  const GLOSSARY = () => [
    [T("Contas", "Arithmetic", "Operaciones"), [["2 + 3 - 1", T("somar e subtrair", "add and subtract", "sumar y restar")], ["2*x", T("multiplicar (também 2x ou «vezes»)", "multiply (also 2x)", "multiplicar (también 2x)")],
      ["(x+1)/(x-2)", T("fração (também «sobre»)", "fraction", "fracción")], ["(2+3)*4", T("parênteses", "brackets", "paréntesis")], ["1,5 + 2.25", T("casas decimais", "decimals", "decimales")]]],
    [T("Potências e raízes", "Powers and roots", "Potencias y raíces"), [["x^3", T("x elevado ao cubo (também x**3 ou «x ao cubo»)", "x cubed (also x**3)", "x al cubo (también x**3)")], ["x^2", T("ao quadrado", "squared", "al cuadrado")],
      ["2^(x+1)", T("expoente com várias partes", "longer exponent", "exponente con varias partes")], ["x^-1", T("inverso", "reciprocal", "inverso")], ["raiz(x+4)", T("raiz quadrada (também sqrt)", "square root (also sqrt)", "raíz cuadrada (también sqrt)")],
      ["cbrt(8)", T("raiz cúbica", "cube root", "raíz cúbica")], ["raiz(5; x)", T("raiz de índice 5", "5th root", "raíz de índice 5")], ["abs(2x-3)", T("módulo (também |2x-3|)", "absolute value (also |2x-3|)", "valor absoluto (también |2x-3|)")]]],
    [T("Constantes", "Constants", "Constantes"), [["2pi", "π"], ["exp(x)", T("exponencial de base e", "natural exponential", "exponencial de base e")], ["3 + 2i", T("número complexo", "complex number", "número complejo")], ["lim(1/x; inf)", T("infinito (também infinito ou ∞), por exemplo num limite", "infinity (also ∞), e.g. in a limit", "infinito (también ∞), por ejemplo en un límite")]]],
    [T("Funções", "Functions", "Funciones"), [["ln(x)", T("logaritmo natural", "natural logarithm", "logaritmo natural")], ["log(x)", T("logaritmo de base 10", "base-10 logarithm", "logaritmo de base 10")], ["log_2(x)", T("logaritmo de base 2 (também log2(x))", "base-2 logarithm", "logaritmo de base 2")],
      ["sen(x)", T("seno (também sin); o mesmo para cos, tg, cot, sec, cosec", "sine; also cos, tan, cot, sec, csc", "seno; también cos, tg, cot, sec, csc")], ["asin(x)", T("arco seno (também arcsen ou sin^-1)", "arcsine", "arcoseno")], ["sinh(x)", T("seno hiperbólico; também cosh e tanh", "hyperbolic sine; also cosh, tanh", "seno hiperbólico; también cosh, tanh")], ["sin(90 graus)", T("ângulo em graus (também 90°)", "angle in degrees (also 90°)", "ángulo en grados (también 90°)")]]],
    [T("Equações e inequações", "Equations and inequalities", "Ecuaciones e inecuaciones"), [["x^2 - 5x + 6 = 0", T("equação", "equation", "ecuación")], ["x^2 - 4 <= 0", T("menor ou igual", "less than or equal", "menor o igual")], ["2x + 1 >= 5", T("maior ou igual", "greater than or equal", "mayor o igual")], ["ln(x) < 1", T("menor", "less than", "menor")]]],
    [T("Cálculo", "Calculus", "Cálculo"), [["d/dx(x^3 - 3x)", T("derivada (também «derivada(…)»)", "derivative", "derivada")], ["int(x^2)", T("primitiva", "antiderivative", "primitiva")], ["int(x^2; 0; 2)", T("integral de 0 a 2", "integral from 0 to 2", "integral de 0 a 2")],
      ["lim(sen(x)/x; 0)", T("limite quando x tende para 0", "limit as x tends to 0", "límite cuando x tiende a 0")], ["lim(1/x; 0+)", T("limite pela direita", "right-hand limit", "límite por la derecha")], ["sum(n^2; 1; 5)", T("somatório de n = 1 a 5", "sum from n = 1 to 5", "sumatorio de n = 1 a 5")]]],
    [T("Contagem", "Counting", "Conteo"), [["5!", T("fatorial (também fatorial(5))", "factorial", "factorial")], ["C(5; 2)", T("combinações de 5, 2 a 2", "5 choose 2", "combinaciones de 5 sobre 2")]]]
  ];

  function glossary() {
    main.innerHTML = `${licao(tr("Exercícios"))}<h1>${tr("Calcular expressão")}</h1>${ABAS.bar("glossario")}
      <div class="card"><p>${T("Tudo o que está aqui pode ser escrito diretamente na caixa da expressão, onde se transforma logo. Toca num exemplo para o experimentar. Os argumentos separam-se com «;».", "Everything listed here can be typed straight into the expression box, where it turns into notation. Tap an example to try it. Separate arguments with “;”.", "Todo lo que aparece aquí se puede escribir en la caja de la expresión, donde se transforma al momento. Toca un ejemplo para probarlo. Los argumentos se separan con «;».")}</p></div>` +
      GLOSSARY().map(([title, rows]) => `<div class="card gloss"><h2>${title}</h2>${rows.map(([src, what]) => `<button type="button" data-src="${src.replace(/</g, "&lt;")}"><code>${src.replace(/</g, "&lt;")}</code><span class="seta" aria-hidden="true">→</span><span class="mat">$\\displaystyle ${toLatex(src).replace(/</g, "&lt;")}$</span><small>${what}</small></button>`).join("")}</div>`).join("");
    ABAS.wire(); tex(main);
    main.querySelectorAll("[data-src]").forEach(b => b.onclick = () => { api.pending = b.dataset.src; location.hash = "laboratorio"; });
  }
  const api = { toLatex, glossary, box, pending: null };
  return api;
})();
