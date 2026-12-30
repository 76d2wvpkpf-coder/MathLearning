"use strict";
/* Copiar textos e expressões em toda a app: o texto seleciona-se como sempre (as fórmulas saem escritas em linha),
   e tocar numa fórmula mostra «Copiar» e «LaTeX». */
const COPIAR = (() => {
  const SIGNS = { cdot: "·", times: "×", div: "÷", pm: "±", mp: "∓", le: " ≤ ", leq: " ≤ ", ge: " ≥ ", geq: " ≥ ", lt: "<", gt: ">", ne: " ≠ ", neq: " ≠ ", approx: " ≈ ", setminus: " ∖ ", equiv: "≡", to: "→", rightarrow: "→", Rightarrow: "⇒", Leftrightarrow: "⇔", leftrightarrow: "↔", infty: "∞", pi: "π", Delta: "Δ", delta: "δ", theta: "θ", alpha: "α", beta: "β", lambda: "λ", mu: "μ", sigma: "σ", Sigma: "Σ", epsilon: "ε", varphi: "φ", phi: "φ", sum: "Σ", int: "∫", prod: "∏", partial: "∂", circ: "°", degree: "°", in: "∈", notin: "∉", subset: "⊂", cup: "∪", cap: "∩", emptyset: "∅", varnothing: "∅", forall: "∀", exists: "∃", land: "∧", wedge: "∧", lor: "∨", vee: "∨", neg: "¬", lnot: "¬", oplus: "⊕", ldots: "…", dots: "…", cdots: "…", angle: "∠", prime: "′", lvert: "|", rvert: "|", vert: "|", mid: "|", langle: "⟨", rangle: "⟩", "{": "{", "}": "}", "|": "‖", "%": "%", "\\": "; " };
  const BB = { R: "ℝ", N: "ℕ", Z: "ℤ", Q: "ℚ", C: "ℂ" };
  const SKIP = ["left", "right", "mleft", "mright", "big", "Big", "bigl", "bigr", "displaystyle", "limits", "nolimits", "textstyle"];
  const WRAP = ["mathrm", "text", "textbf", "mathbf", "mathit", "operatorname", "boldsymbol", "vec", "overline", "hat", "bar", "boxed", "underline"];
  /* LaTeX → texto de uma linha, no mesmo jeito em que se escreve na caixa; o que não conhece fica com o nome */
  function plain(latex) {
    const tk = String(latex).match(/\\[a-zA-Z]+|\\.|\s+|[^\\]/g) || [];
    let i = 0;
    const group = () => {
      while (/^\s+$/.test(tk[i] || "")) i++;
      if (tk[i] !== "{") return atom();
      i++; const out = list("}"); i++; return out;
    };
    const wrap = s => /^-?[\p{L}\d.,°∞π]+$/u.test(s) || /^\(.*\)$/.test(s) ? s : `(${s})`;
    function atom() {
      const t = tk[i++];
      if (t === undefined) return "";
      if (t === "{") { const out = list("}"); i++; return out; }
      if (t === "^") { const e = group(); return e === "°" ? "°" : e === "2" ? "²" : e === "3" ? "³" : "^" + wrap(e); }
      if (t === "_") return "_" + wrap(group());
      if (t === "&") return ", ";
      if (t === "~") return " ";
      if (t[0] !== "\\") return t;
      const c = t.slice(1);
      if (/^[dt]?frac$/.test(c)) { const a = group(), b = group(); return `${wrap(a)}/${wrap(b)}`; }
      if (c === "binom") { const a = group(), b = group(); return `C(${a}; ${b})`; }
      if (c === "sqrt") {
        let n = "";
        if (tk[i] === "[") { i++; n = list("]"); i++; }
        const a = group();
        return !n ? `√(${a})` : n === "3" ? `∛(${a})` : `(${a})^(1/${wrap(n)})`;
      }
      if (c === "mathbb") { const a = group(); return BB[a] || a; }
      if (c === "begin") { group(); if (tk[i] === "{") group(); return "["; }
      if (c === "end") { group(); return "]"; }
      if (c === "placeholder") { if (tk[i] === "{") group(); return "▢"; }
      if (c === "exponentialE") return "e";
      if (c === "imaginaryI") return "i";
      if (c === "differentialD") return "d";
      if (SKIP.includes(c)) { if (tk[i] === ".") i++; return ""; }
      if (WRAP.includes(c)) return group();
      if (c in SIGNS) return SIGNS[c];
      if (/^[,;:! ]$|^q?quad$/.test(c)) return " ";
      return c + (/^\s*(\\left|\(|\{)/.test(tk.slice(i, i + 2).join("")) ? "" : " ");
    }
    function list(end) { let out = ""; while (i < tk.length && tk[i] !== end) out += atom(); return out; }
    return list().replace(/\s+/g, " ").trim();
  }
  const texOf = k => k.querySelector('annotation[encoding="application/x-tex"]')?.textContent ?? "";

  function copy(text) {
    const old = () => {
      const a = document.createElement("textarea");
      a.value = text; a.setAttribute("readonly", ""); a.style.cssText = "position:fixed;left:0;top:0;opacity:0";
      document.body.appendChild(a); a.select(); a.setSelectionRange(0, text.length); document.execCommand("copy"); a.remove();
    };
    if (navigator.clipboard?.writeText) navigator.clipboard.writeText(text).catch(old); else old();
  }

  /* selecionar e copiar: as fórmulas, em vez de saírem aos pedaços, saem escritas em linha */
  document.addEventListener("copy", e => {
    const path = e.composedPath(), field = path.find(n => n.tagName === "MATH-FIELD");
    if (field) {
      const sel = field.selectionIsCollapsed ? "" : field.getValue(field.selection, "latex");
      e.clipboardData.setData("text/plain", plain(sel || field.value));
      e.preventDefault(); e.stopPropagation();
      return;
    }
    const s = getSelection();
    if (!s.rangeCount || s.isCollapsed || /^(INPUT|TEXTAREA)$/.test(document.activeElement?.tagName)) return;
    const r = s.getRangeAt(0).cloneRange();
    const inside = n => (n.nodeType === 1 ? n : n.parentElement)?.closest(".katex-display, .katex");
    const a = inside(r.startContainer), b = inside(r.endContainer);
    if (a) r.setStartBefore(a);
    if (b) r.setEndAfter(b);
    const box = document.createElement("div");
    box.appendChild(r.cloneContents());
    if (!box.querySelector(".katex")) return;
    box.querySelectorAll(".katex").forEach(k => k.replaceWith(plain(texOf(k))));
    /* fora da página não há linhas: põem-se à mão no fim de cada bloco */
    box.querySelectorAll("p, li, h1, h2, h3, div, tr, summary, br").forEach(n => n.after("\n"));
    e.clipboardData.setData("text/plain", box.textContent.replace(/[ \t]+/g, " ").replace(/\s*\n\s*/g, "\n").trim());
    e.preventDefault();
  }, true);

  /* tocar numa fórmula */
  let chip = null;
  const drop = () => { chip?.remove(); chip = null; };
  document.addEventListener("click", e => {
    if (e.target.closest(".copiar")) return;
    drop();
    /* entre as letras da fórmula o toque cai no parágrafo: vale a fórmula que estiver debaixo do dedo */
    const under = k => [...k.getClientRects()].some(r => e.clientX >= r.left && e.clientX <= r.right && e.clientY >= r.top - 4 && e.clientY <= r.bottom + 4);
    const k = e.target.closest?.(".katex") || [...(e.target.querySelectorAll?.(":scope > .katex, :scope > * > .katex") || [])].find(under);
    if (!k || e.target.closest("button, a, label, summary, math-field") || !getSelection().isCollapsed) return;
    const tex_ = texOf(k);
    if (!tex_) return;
    chip = document.body.appendChild(document.createElement("div"));
    chip.className = "copiar";
    for (const [label, value] of [[L("Copiar", "Copy", "Copiar"), plain(tex_)], ["LaTeX", tex_]]) {
      const b = chip.appendChild(document.createElement("button"));
      b.type = "button"; b.textContent = label;
      b.onclick = () => { copy(value); b.textContent = L("Copiado ✓", "Copied ✓", "Copiado ✓"); setTimeout(drop, 700); };
    }
    const speak = chip.appendChild(document.createElement("button"));
    speak.type = "button"; speak.textContent = L("Falar", "Speak", "Hablar");
    speak.onclick = () => { FALA.say(FALA.math(tex_, document.documentElement.lang || "pt-PT"), k); drop(); };
    const r = k.getBoundingClientRect();
    chip.style.left = `${Math.max(6, Math.min(innerWidth - chip.offsetWidth - 6, r.left + r.width / 2 - chip.offsetWidth / 2))}px`;
    chip.style.top = `${scrollY + (r.top > 100 ? r.top - chip.offsetHeight - 6 : r.bottom + 6)}px`;
  });
  addEventListener("hashchange", drop);
  return { plain, copy };
})();
