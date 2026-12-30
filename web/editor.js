"use strict";
/* Campo de escrita «como no caderno» (MathLive) e tradução do que se escreve para o motor de cálculo. */

/* LaTeX do campo → texto que o CAS entende */
function latexToText(latex) {
  const tk = String(latex).match(/\\[a-zA-Z]+|\\.|[^\s]/g) || [];
  let i = 0;
  const FN = { sin: "sin", cos: "cos", tan: "tan", tg: "tan", ln: "ln", log: "log", exp: "exp", arcsin: "asin", arccos: "acos", arctan: "atan", pi: "pi", cot: "cot", sec: "sec", csc: "csc", sinh: "sinh", cosh: "cosh", tanh: "tanh" };
  const SYM = { cdot: "*", times: "*", ast: "*", div: "/", colon: "/", le: "≤", leq: "≤", leqslant: "≤", ge: "≥", geq: "≥", geqslant: "≥", lt: "<", gt: ">", degree: "°", circ: "°", exponentialE: " e ", lvert: "|", rvert: "|", vert: "|", mid: "|", lbrack: "(", rbrack: ")", lparen: "(", rparen: ")", minus: "-", imaginaryI: " i " };
  const SPACE = [",", ";", ":", "!", " "];
  const word = () => { let w = ""; if (tk[i] === "{") { i++; while (i < tk.length && tk[i] !== "}") w += tk[i++]; i++; } else w = tk[i++] || ""; return w; };
  const arg = () => { if (tk[i] === "{") { i++; const s = list("}"); i++; return s; } return atom(); };
  function atom() {
    const t = tk[i++];
    if (t === undefined) throw new Error( tr("Falta preencher uma parte da expressão."));
    if (t === "{") { const s = list("}"); i++; return s; }
    if (t === "^") { const e = arg().trim(); return e === "°" ? "°" : `^(${e})`; }
    if (t === "_") return `_${arg().trim()}`;
    if (t === "'") throw new Error( tr("Não uses plicas: a derivada é calculada automaticamente."));
    if (t[0] !== "\\") return t;
    const c = t.slice(1);
    if (c === "frac" || c === "dfrac" || c === "tfrac") { const a = arg(), b = arg(); if (!a.trim() || !b.trim()) throw new Error( tr("Falta preencher a fração.")); return `((${a})/(${b}))`; }
    if (c === "binom") { const a = arg(), b = arg(); if (!a.trim() || !b.trim()) throw new Error( tr("Falta um dos números da combinação.")); return ` comb(${a})(${b})`; }
    if (c === "exclam") return "!";
    if (c === "sqrt") {
      let n = "";
      if (tk[i] === "[") { i++; n = list("]").trim(); i++; }
      const a = arg(); if (!a.trim()) throw new Error( tr("Falta o que está dentro da raiz."));
      return !n || n === "2" ? ` sqrt(${a})` : n === "3" ? ` cbrt(${a})` : `((${a})^(1/(${n})))`;
    }
    if (c === "left" || c === "right" || c === "mleft" || c === "mright") { const d = tk[i++]; return d === "." ? "" : d === "[" ? "(" : d === "]" ? ")" : d === "(" || d === ")" || d === "|" ? d : d && SYM[d.slice(1)] || ""; }
    if (c === "operatorname" || c === "mathrm" || c === "text" || c === "mathit") { const w = word(); return ` ${FN[w] || ({ sen: "sin", arcsen: "asin", arctg: "atan" })[w] || w} `; }
    if (c === "placeholder") { if (tk[i] === "[") { while (tk[i++] !== "]" && i < tk.length); } if (tk[i] === "{") word(); throw new Error( tr("Falta preencher uma caixa.")); }
    if (FN[c]) return ` ${FN[c]} `;
    if (c in SYM) return SYM[c];
    if (SPACE.includes(c)) return " ";
    if (c === "quad" || c === "qquad" || c === "displaystyle") return " ";
    throw new Error( tr`Ainda não sei calcular com o símbolo «${c}».`);
  }
  function list(end) {
    let out = "";
    while (i < tk.length && tk[i] !== end) {
      /* {,} é a vírgula decimal */
      const s = atom();
      /* sin^{-1} é o arco seno */
      out = /\^\(-1\)$/.test("^" === tk[i - 1] ? "" : s) && /(sin|cos|tan) $/.test(out) ? out.replace(/(sin|cos|tan) $/, "a$1 ") : out + s;
    }
    return out;
  }
  return list().trim();
}
/* texto simples → LaTeX (exemplos e expressões guardadas) */
function textToLatex(src) {
  try {
    const p = CAS.parse(src), op = { "=": "=", "<": "<", ">": ">", "≤": "\\le ", "≥": "\\ge " }[p.op];
    return p.op ? `${CAS.tex(p.lhs)}${op}${CAS.tex(p.rhs)}` : CAS.tex(p.lhs);
  } catch (e) { return ""; }
}
/* o editor de fórmulas pesa mais do que o resto da aplicação junto: só se carrega quando é preciso */
let mathLiveLoading;
function loadMathLive() {
  return mathLiveLoading ||= new Promise((ok, fail) => {
    const s = Object.assign(document.createElement("script"), { src: "vendor/mathlive/mathlive.min.js" });
    s.onload = () => { MathLive.MathfieldElement.fontsDirectory = "vendor/mathlive/fonts"; MathLive.MathfieldElement.soundsDirectory = null; ok(); };
    s.onerror = () => { mathLiveLoading = null; s.remove(); fail(new Error("MathLive")); };
    document.head.appendChild(s);
  });
}
function mathField(label) {
  const mf = new MathLive.MathfieldElement();
  mf.setAttribute("aria-label", label);
  mf.mathVirtualKeyboardPolicy = "manual";
  return mf;
}
/* sai da fração, raiz ou expoente onde o cursor está */
function leaveGroups(mf) {
  for (let i = 0; i < 6 && mf.getElementInfo(mf.position)?.depth > 0; i++) mf.executeCommand("moveAfterParent");
}
/* depois de estar na página */
function setupMathField(mf, latex) {
  /* o cursor vê-se bem: mais grosso, a cor de caneta vermelha, e também quando se escreve com o teclado do aparelho */
  mf.shadowRoot?.appendChild(Object.assign(document.createElement("style"), { textContent: ".ML__caret::after,.ML__text-caret::after{border-right-width:3px!important;border-color:var(--coral)!important}:host([data-escreve]) .ML__caret::after,:host([data-escreve]) .ML__text-caret::after{visibility:visible!important}" }));
  mf.menuItems = [];
  mf.smartMode = false;
  const short = { ...mf.inlineShortcuts, log: "\\log", asin: "\\arcsin", acos: "\\arccos", atan: "\\arctan", sen: "\\sin", tg: "\\tan", raiz: "\\sqrt{#?}", cot: "\\cot", sec: "\\sec", cosec: "\\csc", sinh: "\\sinh", cosh: "\\cosh", tanh: "\\tanh", "<=": "\\le", ">=": "\\ge", "**": "^{#?}", abs: "\\left|#?\\right|", inf: "\\infty" };
  delete short.xx;
  mf.inlineShortcuts = short;
  mf.value = latex;
  TIPS.field(mf);
  /* «|» abre o módulo (e volta a carregar fecha-o); =, < e > escrevem-se fora do expoente ou da fração */
  const depth = () => mf.getElementInfo(mf.position)?.depth ?? 0;
  const bars = [];
  mf.addEventListener("keydown", e => {
    if (e.key === "|") {
      e.preventDefault(); e.stopPropagation();
      if (bars.length && depth() >= bars[bars.length - 1]) { bars.pop(); mf.executeCommand("moveAfterParent"); }
      else { bars.length = 0; mf.insert("\\left|#?\\right|", { selectionMode: "placeholder", format: "latex" }); bars.push(depth()); }
      mf.dispatchEvent(new Event("input"));
    } else if (e.key === "=" || e.key === "<" || e.key === ">") {
      leaveGroups(mf);
    }
  }, { capture: true });
}
