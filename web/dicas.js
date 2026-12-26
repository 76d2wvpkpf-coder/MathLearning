"use strict";
/* ===== Legendas: passar o rato (ou tocar) numa tecla ou num símbolo diz o que é ===== */
const TIPS = (() => {
  const box = document.createElement("div");
  box.className = "dica"; box.setAttribute("role", "tooltip"); box.hidden = true;
  let timer;
  const hide = () => { clearTimeout(timer); box.hidden = true; };
  function show(text, rect, time) {
    clearTimeout(timer);
    if (!box.isConnected) document.body.appendChild(box);
    box.textContent = text; box.hidden = false;
    const w = box.offsetWidth, h = box.offsetHeight;
    box.style.left = Math.max(6, Math.min(innerWidth - w - 6, rect.left + rect.width / 2 - w / 2)) + "px";
    box.style.top = (rect.top - h - 8 > 4 ? rect.top - h - 8 : rect.bottom + 8) + "px";
    if (time) timer = setTimeout(hide, time);
  }
  /* o que cada símbolo quer dizer, pelo seu LaTeX */
  const RULES = [
    [/^\\frac\{(d|\\mathrm\{d\}|\\differentialD)\}/, tr("derivada em ordem a x")], [/^\\[dt]?frac/, tr("fração (divisão)")],
    [/^\\sqrt\[3\]/, tr("raiz cúbica")], [/^\\sqrt\[/, tr("raiz de índice n")], [/^\\sqrt/, tr("raiz quadrada")],
    [/^\\int(\\limits)?[_^]/, tr("integral definido")], [/^\\int/, tr("primitiva")], [/^\\lim/, tr("limite")], [/^\\sum/, tr("somatório")], [/^\\binom/, tr("combinações")],
    [/^\\arcsin/, tr("arco seno (inverso do seno)")], [/^\\arccos/, tr("arco cosseno (inverso do cosseno)")], [/^\\arctan/, tr("arco tangente (inverso da tangente)")],
    [/^\\sinh/, tr("seno hiperbólico")], [/^\\cosh/, tr("cosseno hiperbólico")], [/^\\tanh/, tr("tangente hiperbólica")],
    [/^\\sin/, tr("seno")], [/^\\cos/, tr("cosseno")], [/^\\tan/, tr("tangente")], [/^\\cot/, tr("cotangente")], [/^\\sec/, tr("secante")], [/^\\csc/, tr("cossecante")],
    [/^\\ln/, tr("logaritmo natural (base e)")], [/^\\log_/, tr("logaritmo de base n")], [/^\\log/, tr("logaritmo de base 10")],
    [/^(\\pi)$/, tr("π: perímetro a dividir pelo diâmetro")], [/^(e|\\exponentialE)$/, tr("número e ≈ 2,718")], [/^(i|\\imaginaryI)$/, tr("unidade imaginária: i² = −1")],
    [/^x$/, tr("variável x")], [/^n$/, tr("índice do somatório")], [/^\\infty/, tr("infinito")], [/^(\^?\{?\\circ\}?|°)$/, tr("graus")],
    [/^(\\left)?(\||\\vert|\\lvert|\\rvert)/, tr("módulo (valor absoluto)")], [/^(\\left)?(\(|\)|\\lparen|\\rparen|\\right\))/, tr("parênteses")],
    [/^\+$/, tr("somar")], [/^[-−]$/, tr("subtrair (ou sinal negativo)")], [/^(\\times|\\cdot|\*)$/, tr("multiplicar")], [/^(\\div|\/|:)$/, tr("dividir")],
    [/^=$/, tr("igual")], [/^(<|\\lt)$/, tr("menor que")], [/^(>|\\gt)$/, tr("maior que")], [/^\\leq?$/, tr("menor ou igual a")], [/^\\geq?$/, tr("maior ou igual a")],
    [/^!$/, tr("fatorial")], [/^(\{,\}|,|\.)$/, tr("vírgula decimal")], [/^\d$/, tr("algarismo")], [/[\^]\{?2\}?$/, tr("ao quadrado")], [/\^/, tr("potência (expoente)")], [/_/, tr("índice ou base")]
  ];
  const name = latex => { const s = String(latex).trim().replace(/^\{(.*)\}$/, "$1"), hit = RULES.find(r => r[0].test(s)); return hit ? hit[1] : ""; };

  /* as teclas: com o rato aparece ao passar; com o dedo, ao tocar */
  function keys(root) {
    root.querySelectorAll("button[data-ins],button[data-act]").forEach(b => {
      const text = b.getAttribute("aria-label") || (b.dataset.act === "clear" ? tr("Limpar") : name(b.dataset.ins.replace(/#[@0?]/g, "").replace(/\{\}/g, "")) || b.textContent);
      b.dataset.tip = text; b.removeAttribute("title");
      b.addEventListener("pointerenter", e => { if (e.pointerType === "mouse") show(b.dataset.tip, b.getBoundingClientRect()); });
      b.addEventListener("pointerleave", e => { if (e.pointerType === "mouse") hide(); });
      b.addEventListener("pointerup", e => { if (e.pointerType !== "mouse") show(b.dataset.tip, b.getBoundingClientRect(), 1600); });
      b.addEventListener("focus", () => { if (b.matches(":focus-visible")) show(b.dataset.tip, b.getBoundingClientRect()); });
      b.addEventListener("blur", hide);
    });
  }
  /* a expressão escrita: procura o símbolo mais pequeno que está por baixo do dedo */
  function field(mf) {
    const at = (x, y) => {
      const atoms = [];
      for (let o = 1; o <= mf.lastOffset; o++) { const info = mf.getElementInfo(o), r = info?.bounds; if (r && info.latex && r.width > 0) atoms.push({ r, latex: info.latex }); }
      if (!atoms.length) return null;
      /* o MathLive guarda a altura de antes de se deslizar a página: acerta-se pelo centro do campo */
      const box = mf.getBoundingClientRect(), dy = box.top + box.height / 2 - (Math.min(...atoms.map(a => a.r.top)) + Math.max(...atoms.map(a => a.r.bottom))) / 2;
      let best = null;
      for (const { r, latex } of atoms) {
        if (x < r.left - 2 || x > r.right + 2 || y < r.top + dy - 4 || y > r.bottom + dy + 4) continue;
        const area = r.width * r.height, text = name(latex);
        if (text && (!best || area < best.area)) best = { area, text, r: new DOMRect(r.left, r.top + dy, r.width, r.height) };
      }
      return best;
    };
    const tell = (e, time) => { const hit = at(e.clientX, e.clientY); if (hit) show(hit.text, hit.r, time); else hide(); };
    mf.addEventListener("pointermove", e => { if (e.pointerType === "mouse" && !e.buttons) tell(e); }, { capture: true });
    mf.addEventListener("pointerleave", e => { if (e.pointerType === "mouse") hide(); });
    mf.addEventListener("pointerup", e => tell(e, e.pointerType === "mouse" ? 0 : 2200), { capture: true });
    mf.addEventListener("input", hide);
  }
  addEventListener("scroll", hide, { passive: true, capture: true });
  addEventListener("hashchange", hide);
  return { keys, field, name, hide };
})();
