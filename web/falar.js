"use strict";
/* Falar: um botão ao lado de cada texto e fórmula lê em voz alta o que lá está, com a matemática dita como se diz.
   As palavras e as regras são as mesmas de cpp/core/src/speech.cpp. */
const FALA = (() => {
  const WORDS = {
    pt: { "+": "mais", "-": "menos", "*": "vezes", "/": "a dividir por", "=": "igual a", "<": "menor que", ">": "maior que", ne: "diferente de", le: "menor ou igual a", ge: "maior ou igual a", approx: "aproximadamente", pm: "mais ou menos", equiv: "equivalente a", to: "tende para", map: "para", implies: "então", iff: "se e só se", in: "pertence a", notin: "não pertence a", subset: "está contido em", cup: "união", cap: "interseção", setminus: "menos", emptyset: "conjunto vazio", forall: "para todo", exists: "existe", land: "e", lor: "ou", neg: "não", oplus: "ou exclusivo", infty: "infinito", deg: "graus", "%": "por cento", "!": "fatorial", prime: "linha", square: "ao quadrado", cube: "ao cubo", power: "elevado a", index: "índice", over: "sobre", frac: "a fração com numerador", den: "e denominador", sqrt: "raiz quadrada de", cbrt: "raiz cúbica de", root: "raiz de índice", of: "de", abs: "módulo de", open: "abre parênteses", close: "fecha parênteses", sopen: "abre parênteses retos", sclose: "fecha parênteses retos", bopen: "abre chaveta", bclose: "fecha chaveta", lim: "limite", when: "quando", int: "integral", sum: "somatório", prod: "produtório", from: "de", until: "até", wrt: "em ordem a", deriv: "derivada em ordem a", period: "período", bar: "barra", vec: "vetor", hat: "chapéu", matrix: "matriz", row: "linha", choose: "combinações de", taken: "a", arc: "arco", such: "tal que", angle: "ângulo",
      sin: "seno", cos: "cosseno", tan: "tangente", cot: "cotangente", sec: "secante", csc: "cossecante", sinh: "seno hiperbólico", cosh: "cosseno hiperbólico", tanh: "tangente hiperbólica", ln: "logaritmo natural", log: "logaritmo", base: "de base", exp: "exponencial", max: "máximo", min: "mínimo", gcd: "máximo divisor comum", mod: "módulo", comma: "vírgula" },
    en: { "+": "plus", "-": "minus", "*": "times", "/": "divided by", "=": "equals", "<": "is less than", ">": "is greater than", ne: "is not equal to", le: "is less than or equal to", ge: "is greater than or equal to", approx: "approximately", pm: "plus or minus", equiv: "is equivalent to", to: "goes to", map: "to", implies: "implies", iff: "if and only if", in: "belongs to", notin: "does not belong to", subset: "is a subset of", cup: "union", cap: "intersection", setminus: "without", emptyset: "the empty set", forall: "for all", exists: "there exists", land: "and", lor: "or", neg: "not", oplus: "exclusive or", infty: "infinity", deg: "degrees", "%": "percent", "!": "factorial", prime: "prime", square: "squared", cube: "cubed", power: "to the power of", index: "sub", over: "over", frac: "the fraction with numerator", den: "and denominator", sqrt: "the square root of", cbrt: "the cube root of", root: "the root of index", of: "of", abs: "the absolute value of", open: "open parenthesis", close: "close parenthesis", sopen: "open bracket", sclose: "close bracket", bopen: "open brace", bclose: "close brace", lim: "the limit", when: "as", int: "the integral", sum: "the sum", prod: "the product", from: "from", until: "to", wrt: "with respect to", deriv: "the derivative with respect to", period: "repeating", bar: "bar", vec: "vector", hat: "hat", matrix: "matrix", row: "row", choose: "combinations of", taken: "choose", arc: "arc", such: "such that", angle: "angle",
      sin: "sine", cos: "cosine", tan: "tangent", cot: "cotangent", sec: "secant", csc: "cosecant", sinh: "hyperbolic sine", cosh: "hyperbolic cosine", tanh: "hyperbolic tangent", ln: "natural log", log: "log", base: "base", exp: "exponential", max: "maximum", min: "minimum", gcd: "greatest common divisor", mod: "modulo", comma: "point" },
    es: { "+": "más", "-": "menos", "*": "por", "/": "dividido entre", "=": "igual a", "<": "menor que", ">": "mayor que", ne: "distinto de", le: "menor o igual que", ge: "mayor o igual que", approx: "aproximadamente", pm: "más menos", equiv: "equivalente a", to: "tiende a", map: "en", implies: "entonces", iff: "si y solo si", in: "pertenece a", notin: "no pertenece a", subset: "está contenido en", cup: "unión", cap: "intersección", setminus: "menos", emptyset: "conjunto vacío", forall: "para todo", exists: "existe", land: "y", lor: "o", neg: "no", oplus: "o exclusivo", infty: "infinito", deg: "grados", "%": "por ciento", "!": "factorial", prime: "prima", square: "al cuadrado", cube: "al cubo", power: "elevado a", index: "sub", over: "sobre", frac: "la fracción con numerador", den: "y denominador", sqrt: "raíz cuadrada de", cbrt: "raíz cúbica de", root: "raíz de índice", of: "de", abs: "el valor absoluto de", open: "abre paréntesis", close: "cierra paréntesis", sopen: "abre corchetes", sclose: "cierra corchetes", bopen: "abre llaves", bclose: "cierra llaves", lim: "el límite", when: "cuando", int: "la integral", sum: "el sumatorio", prod: "el producto", from: "de", until: "a", wrt: "respecto de", deriv: "la derivada respecto de", period: "período", bar: "barra", vec: "vector", hat: "gorro", matrix: "matriz", row: "fila", choose: "combinaciones de", taken: "de", arc: "arco", such: "tal que", angle: "ángulo",
      sin: "seno", cos: "coseno", tan: "tangente", cot: "cotangente", sec: "secante", csc: "cosecante", sinh: "seno hiperbólico", cosh: "coseno hiperbólico", tanh: "tangente hiperbólica", ln: "logaritmo natural", log: "logaritmo", base: "en base", exp: "exponencial", max: "máximo", min: "mínimo", gcd: "máximo común divisor", mod: "módulo", comma: "coma" }
  };
  const NAMES = { cdot: "*", times: "*", ast: "*", div: "/", pm: "pm", mp: "pm", le: "le", leq: "le", ge: "ge", geq: "ge", lt: "<", gt: ">", ne: "ne", neq: "ne", approx: "approx", equiv: "equiv", to: "to", rightarrow: "to", mapsto: "map", Rightarrow: "implies", Leftrightarrow: "iff", leftrightarrow: "iff", in: "in", notin: "notin", subset: "subset", subseteq: "subset", cup: "cup", cap: "cap", setminus: "setminus", emptyset: "emptyset", varnothing: "emptyset", forall: "forall", exists: "exists", land: "land", wedge: "land", lor: "lor", vee: "lor", neg: "neg", lnot: "neg", oplus: "oplus", infty: "infty", circ: "deg", degree: "deg", mid: "such", angle: "angle", bmod: "mod" };
  const GREEK = { pi: "pi", Delta: "delta", delta: "delta", theta: "teta", alpha: "alfa", beta: "beta", gamma: "gama", lambda: "lambda", mu: "miu", sigma: "sigma", Sigma: "sigma", epsilon: "épsilon", varepsilon: "épsilon", phi: "fi", varphi: "fi", omega: "ómega" };
  const GREEK_EN = { teta: "theta", alfa: "alpha", gama: "gamma", miu: "mu", épsilon: "epsilon", fi: "phi", ómega: "omega" };
  const FUNCTIONS = ["sin", "cos", "tan", "cot", "sec", "csc", "sinh", "cosh", "tanh", "ln", "log", "exp", "max", "min", "gcd"];
  const ALIAS = { sen: "sin", tg: "tan", cotg: "cot", cosec: "csc", arcsin: "arc sin", arccos: "arc cos", arctan: "arc tan" };
  /* em português, as letras das fórmulas dizem-se pelo nome: a voz não as confunde com palavras */
  const LETTERS = { a: "á", b: "bê", c: "cê", d: "dê", e: "é", f: "éfe", g: "gê", h: "agá", j: "jota", k: "capa", l: "éle", m: "éme", n: "éne", o: "ó", p: "pê", q: "quê", r: "érre", s: "ésse", t: "tê", v: "vê", w: "dâblio", x: "xis", y: "ípsilon", z: "zê" };
  const SKIP = ["mleft", "mright", "big", "Big", "bigl", "bigr", "displaystyle", "limits", "nolimits", "textstyle", "left", "right"];
  const WRAP = ["mathrm", "textbf", "mathbf", "mathit", "boldsymbol", "boxed", "underline"];

  const short = code => code.slice(0, 2) === "en" ? "en" : code.slice(0, 2) === "es" ? "es" : "pt";
  const tidy = s => s.replace(/\s+/g, " ").replace(/ ([,.;:?])/g, "$1").replace(/([,;:])(\s*[,;])+/g, "$1").replace(/,\./g, ".").replace(/^[\s,;]+|[\s,;]+$/g, "");

  /* concordâncias: «a, b pertencem», «igual à fração» */
  function agree(s, lang) {
    if (lang === "pt") return s.replace(/\bde a fração/g, "da fração").replace(/igual a a fração/g, "igual à fração").replace(/igual a á(?= )/g, "igual a, á").replace(/(\S+, \S+) pertence a/g, "$1 pertencem a");
    if (lang === "es") return s.replace(/(\S, \S) pertenece a/g, "$1 pertenecen a");
    return s.replace(/(\S, \S) belongs to/g, "$1 belong to");
  }

  /* LaTeX → frase */
  function math(latex, code) {
    const lang = short(code), w = WORDS[lang];
    const tk = String(latex).match(/\\[a-zA-Z]+|\\.|[0-9]+(?:(?:\{,\}|[.,])[0-9]+)*|\{,\}|\s+|[\s\S]/g) || [];
    let i = 0, integral = false;
    const letter = t => lang === "pt" && /^[a-zA-Z]$/.test(t) ? LETTERS[t.toLowerCase()] || t : t;
    const blank = () => { while (/^\s+$/.test(tk[i] || "") || tk[i] === "\\," || tk[i] === "\\;" || tk[i] === "\\!") i++; };
    const simple = s => s.split(" ").length <= 1 || new RegExp(`^\\S+ (${w.square}|${w.cube})$`).test(s);
    const few = s => s.split(" ").length <= 3;
    /* o que vem num grupo {…}, ou o símbolo seguinte */
    const group = () => { blank(); if (tk[i] !== "{") return atom(""); i++; const out = list(["}"]); i++; return out; };
    const raw = () => {
      blank();
      if (tk[i] !== "{") return tk[i++] || "";
      i++; let out = "", depth = 0;
      while (i < tk.length && (depth || tk[i] !== "}")) { depth += tk[i] === "{" ? 1 : tk[i] === "}" ? -1 : 0; out += tk[i++]; }
      i++; return out;
    };
    /* os limites de um somatório, integral ou limite */
    const bounds = () => {
      const out = {};
      for (;;) {
        blank();
        if (tk[i] === "_") { i++; out.low = group(); } else if (tk[i] === "^") { i++; out.high = group(); } else return out;
      }
    };
    const power = e => e === w.deg ? w.deg : e === "2" ? w.square : e === "3" ? w.cube : e === w.prime ? w.prime : `${w.power} ${e}${simple(e) ? "" : ","}`;
    /* o argumento de uma função: se for curto, dispensam-se os parênteses */
    function argument() {
      blank();
      if (tk[i] === "\\left" || tk[i] === "\\mleft") i++;
      if (tk[i] !== "(") return "";
      i++;
      const inner = list([")"]); i++;
      return few(inner) ? inner : `${w.open}, ${inner}, ${w.close},`;
    }
    function call(name) {
      let arc = false, extra = "";
      for (;;) {
        blank();
        if (tk[i] === "_") { i++; extra += ` ${w.base} ${group()}`; }
        else if (tk[i] === "^") { i++; const e = group(); if (e === `${w["-"]} 1`) arc = true; else extra += " " + power(e); }
        else break;
      }
      const said = (arc ? w.arc + " " : "") + w[name] + extra;
      const inner = argument();
      return `${said} ${w.of}${inner ? " " + inner : ""}`;
    }
    function atom(previous) {
      const t = tk[i++];
      if (t === undefined) return "";
      if (/^\s+$/.test(t)) return "";
      if (/^[0-9]/.test(t)) return t.replace(/\{,\}/g, ",");
      if (t === "{") { const out = list(["}"]); i++; return out; }
      if (t === "^") return power(group());
      if (t === "_") { const e = group(); return `${w.index} ${e}`; }
      if (t === "&") return ",";
      if (t === "{,}") return w.comma;
      if (t === "~") return "";
      if (t === "-" || t === "−") return w["-"];
      if (t === "'" || t === "′") return w.prime;
      if (t === ";") return ";";
      if (t === ":") return ",";
      if (t === "(") {
        const inner = list([")"]); i++;
        if (/^([fghpqPQ]|éfe|gê|agá|pê|quê)$/.test(previous) || previous.endsWith(" " + w.prime)) return `${w.of} ${few(inner) ? inner : `${w.open}, ${inner}, ${w.close},`}`;
        return `, ${w.open}, ${inner}, ${w.close},`;
      }
      if (t === "[") return `, ${w.sopen},`;
      if (t === "]") return `, ${w.sclose},`;
      if (t === "|") { const inner = list(["|"]); i++; return `${w.abs} ${inner},`; }
      if (integral && t === "d" && /^[a-z]$/i.test(tk[i] || "")) return `, ${w.wrt} ${letter(tk[i++])}`;
      if (w[t]) return w[t];
      if (t[0] !== "\\") return letter(t);
      const c = t.slice(1);
      if (/^[dtc]?frac$/.test(c)) {
        const top = raw(), bottom = raw();
        const d = /^\s*(d|\\differentialD)\s*$/.test(top) && bottom.match(/^\s*(?:d|\\differentialD)\s*([a-zA-Z])\s*$/);
        if (d) { const inner = argument(); return `${w.deriv} ${letter(d[1])}, ${w.of}${inner ? " " + inner : ""}`; }
        const a = math(top, code), b = math(bottom, code);
        return simple(a) && simple(b) ? `${a} ${w.over} ${b}` : `${w.frac} ${a}, ${w.den} ${b},`;
      }
      if (c === "sqrt") {
        blank();
        let n = "";
        if (tk[i] === "[") { i++; n = list(["]"]); i++; }
        const a = group(), name = !n ? w.sqrt : n === "3" ? w.cbrt : `${w.root} ${n} ${w.of}`;
        return `${name} ${a}${simple(a) ? "" : ","}`;
      }
      if (c === "binom") { const a = group(), b = group(); return `${w.choose} ${a}, ${w.taken} ${b},`; }
      if (c === "overline") { const a = group(); return /^[0-9]+$/.test(a) ? `${w.period} ${a}` : `${a} ${w.bar}`; }
      if (c === "bar") return `${group()} ${w.bar}`;
      if (c === "vec" || c === "overrightarrow") return `${w.vec} ${group()}`;
      if (c === "hat" || c === "widehat") return `${group()} ${w.hat}`;
      if (c === "text" || c === "textrm") return raw();
      if (c === "operatorname") { const name = raw(), known = ALIAS[name] || name; const [a, b] = known.split(" "); return b ? `${w.arc} ${call(b)}` : FUNCTIONS.includes(a) ? call(a) : a; }
      if (FUNCTIONS.includes(c)) return call(c);
      if (/^arc(sin|cos|tan)$/.test(c)) return `${w.arc} ${call(c.slice(3))}`;
      if (c === "lim") {
        const { low } = bounds();
        return `${w.lim}${low ? `, ${w.when} ${low},` : ""} ${w.of}`;
      }
      if (c === "int" || c === "sum" || c === "prod") {
        if (c === "int") integral = true;
        const { low, high } = bounds();
        return `${w[c]}${low ? ` ${w.from} ${low}` : ""}${high ? ` ${w.until} ${high}` : ""} ${w.of}`;
      }
      if (c === "mathbb") return group();
      if (c === "begin") {
        const kind = raw();
        if (tk[i] === "{") raw();
        const rows = [list(["\\\\", "\\end"])];
        while (tk[i] === "\\\\") { i++; rows.push(list(["\\\\", "\\end"])); }
        i++; raw();
        const said = rows.filter(r => r);
        return /matrix|array/.test(kind) ? `${w.matrix}, ${said.map((r, k) => `${w.row} ${k + 1}: ${r}`).join("; ")}.` : said.join("; ") + ".";
      }
      if (c === "placeholder") { blank(); if (tk[i] === "{") raw(); return ""; }
      if (c === "exponentialE") return letter("e");
      if (c === "imaginaryI") return "i";
      if (c === "differentialD") return integral && /^[a-z]$/i.test(tk[i] || "") ? `, ${w.wrt} ${letter(tk[i++])}` : letter("d");
      if (c === "lvert") { const inner = list(["\\rvert"]); i++; return `${w.abs} ${inner},`; }
      if (c === "{") return `, ${w.bopen},`;
      if (c === "}") return `, ${w.bclose},`;
      if (c === "%") return w["%"];
      if (c === "\\") return ";";
      if (WRAP.includes(c)) return group();
      if (SKIP.includes(c)) { if (tk[i] === ".") i++; return ""; }
      if (c in NAMES) return w[NAMES[c]];
      if (c in GREEK) return lang === "en" ? GREEK_EN[GREEK[c]] || GREEK[c] : GREEK[c];
      if (/^[,;:! ]$|^q?quad$/.test(c)) return c === "quad" || c === "qquad" ? "," : "";
      return /^[a-zA-Z]+$/.test(c) ? c : "";
    }
    function list(ends) {
      const out = [];
      while (i < tk.length && !ends.includes(tk[i])) {
        const said = atom(out.length ? out[out.length - 1] : "");
        if (said) out.push(said);
      }
      return tidy(out.join(" "));
    }
    /* f: A → B lê-se «f, de A para B» */
    const arrow = String(latex).match(/^\s*([a-zA-Z])\s*(?::|\\colon)([^:]+?)\\(?:to|rightarrow)(?![a-zA-Z])([\s\S]+)$/);
    if (arrow) return `${math(arrow[1], code)}, ${w.from} ${math(arrow[2], code)} ${w.map} ${math(arrow[3], code)}`;
    let all = "";
    while (i < tk.length) { all += " " + list([]); i++; }
    return agree(tidy(all), lang);
  }

  /* os sinais que aparecem no meio do texto */
  const SIGNS = [["²", "square"], ["³", "cube"], ["√", "sqrt"], ["∛", "cbrt"], ["≤", "le"], ["≥", "ge"], ["≠", "ne"], ["≈", "approx"], ["±", "pm"], ["×", "*"], ["·", "*"], ["÷", "/"], ["=", "="], ["+", "+"], ["−", "-"], [" - ", "-"], [" < ", "<"], [" > ", ">"], ["→", "to"], ["⇒", "implies"], ["⇔", "iff"], ["∞", "infty"], ["∈", "in"], ["∉", "notin"], ["∪", "cup"], ["∩", "cap"], ["∅", "emptyset"], ["∀", "forall"], ["∃", "exists"], ["∧", "land"], ["∨", "lor"], ["¬", "neg"], ["°", "deg"], ["%", "%"]];
  function prose(text, code) {
    const w = WORDS[short(code)];
    let s = String(text);
    s = s.replace(/n\.º/g, "número").replace(/π/g, " pi ").replace(/Δ/g, " delta ").replace(/ℝ/g, "R").replace(/ℕ/g, "N").replace(/ℤ/g, "Z").replace(/ℚ/g, "Q").replace(/ℂ/g, "C").replace(/(\d)\.º/g, "$1º");
    for (const [sign, name] of SIGNS) s = s.split(sign).join(` ${w[name]} `);
    return tidy(s.replace(/\^/g, ` ${w.power} `).replace(/[«»✓✗▸▾→←↑↓⌫]/g, " "));
  }
  if (typeof document === "undefined") return { math, prose };

  /* ---------- os botões ---------- */
  const SPEAKER = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 9.500h3.500L12 5.500v13l-4.500-4H4zM15.500 9c1.300 1.600 1.300 4.400 0 6M18 6.500c2.800 3 2.800 8 0 11"/></svg>';
  const BLOCKS = "h1, h2, h3, p, li, .formula, .katex-display, .answer > div, .mono";
  const texOf = k => k.querySelector('annotation[encoding="application/x-tex"]')?.textContent ?? "";
  /* na app da Apple fala o sistema (WebView.swift), com as vozes naturais; no navegador, a do navegador */
  const native = window.webkit?.messageHandlers?.fala;
  const synth = window.speechSynthesis;
  let playing = null;

  /* o que se lê de um bloco: o texto como se vê, com cada fórmula dita por extenso */
  function read(el) {
    if (el.tagName === "MATH-FIELD") return math(el.value, lang());
    if (el.matches?.(".katex, .katex-display")) return math(texOf(el), lang());
    return readBox(el.cloneNode(true));
  }
  function readBox(box) {
    const code = lang(), said = [];
    const keep = s => `\u0001${said.push(s) - 1}\u0001`;
    box.querySelectorAll(".falar, .ler-tudo, .licao, .copiar, .tabs, .kgroup, button, svg, canvas, input, select").forEach(n => n.remove());
    box.querySelectorAll(".katex").forEach(k => k.replaceWith(keep(math(texOf(k), code))));
    box.querySelectorAll("math-field").forEach(k => k.remove());
    box.querySelectorAll("p, li, h1, h2, h3, div, tr, br").forEach(n => n.after(". "));
    box.querySelectorAll("td, th").forEach(n => n.after(", "));
    return tidy(prose(box.textContent, code).replace(/\u0001(\d+)\u0001/g, (_, k) => ` ${said[k]} `).replace(/([.,;:!?])(\s*\.)+/g, "$1")).replace(/(\bcom \S{1,3}(?:, \S{1,3})*) pertencem a/g, "$1 pertencentes a");
  }
  function lang() { return document.documentElement.lang || "pt-PT"; }
  /* a voz precisa do país: «en» e «es» não chegam */
  function voz() { return { en: "en-US", es: "es-ES" }[lang()] || lang(); }

  function voice(code) {
    const all = synth.getVoices().filter(v => !/eloquence|speech\.synthesis\.voice|espeak/i.test(v.voiceURI + v.name)), wanted = code.toLowerCase();
    const same = all.filter(v => v.lang.replace("_", "-").toLowerCase() === wanted);
    const near = same.length ? same : all.filter(v => v.lang.slice(0, 2).toLowerCase() === wanted.slice(0, 2));
    return near.find(v => /premium|enhanced|natural/i.test(v.name + v.voiceURI)) || near.find(v => v.localService) || near[0] || null;
  }
  function stop() {
    if (!playing) return;
    playing.stopper?.remove();
    playing.button?.classList.remove("on");
    playing.target?.classList.remove("a-ler");
    playing = null;
    if (native) native.postMessage({ cmd: "stop" }); else synth?.cancel();
  }
  /* o sistema avisa que chegou ao fim */
  function acabou() {
    playing?.stopper?.remove();
    playing?.button?.classList.remove("on");
    playing?.target?.classList.remove("a-ler");
    playing = null;
  }
  /* uma vez: como ter uma voz mais natural */
  function dica() {
    try { if (localStorage.getItem("mathlearning.dicaVoz")) return; localStorage.setItem("mathlearning.dicaVoz", "1"); } catch (e) {}
    const note = document.body.appendChild(document.createElement("div"));
    note.className = "dica-voz"; note.setAttribute("role", "status");
    note.textContent = L("Para uma voz mais natural, descarrega uma voz «melhorada» ou «premium» nas Definições do aparelho: Acessibilidade → Conteúdo falado → Vozes. É gratuito.", "For a more natural voice, download an “enhanced” or “premium” voice in your device settings: Accessibility → Spoken Content → Voices. It is free.", "Para una voz más natural, descarga una voz «mejorada» o «premium» en los Ajustes: Accesibilidad → Contenido leído → Voces. Es gratis.") + " ✕";
    note.onclick = () => note.remove();
  }
  /* lê por frases: as vozes do sistema engasgam-se com textos muito compridos */
  function say(text, target, button) {
    stop();
    if (!(native || synth) || !text) return;
    if (native) {
      playing = { target, button };
      target?.classList.add("a-ler");
      button?.classList.add("on");
      native.postMessage({ cmd: "say", text, lang: voz() });
      return;
    }
    const code = voz(), v = voice(code), parts = text.match(/[^.;!?]+(?:[.;!?]+(?!\s)|[.;!?]*)[\s]*/g) || [text];
    const chunks = [];
    for (const part of parts) {
      if (chunks.length && (chunks[chunks.length - 1] + part).length < 180) chunks[chunks.length - 1] += part;
      else chunks.push(part);
    }
    const mine = playing = { target, button };
    target?.classList.add("a-ler");
    button?.classList.add("on");
    chunks.forEach((chunk, k) => {
      const u = new SpeechSynthesisUtterance(chunk.trim());
      u.lang = code; u.rate = .95; if (v) u.voice = v;
      u.onend = () => { if (playing === mine && k === chunks.length - 1) stop(); };
      u.onerror = () => { if (playing === mine) stop(); };
      (mine.said ||= []).push(u); // guardadas, para o sistema não as deitar fora antes de acabarem
      synth.speak(u);
    });
  }

  /* o que está selecionado, mesmo que sejam vários parágrafos; uma fórmula apanhada a meio conta inteira */
  function readSelection() {
    const s = getSelection();
    if (!s.rangeCount || s.isCollapsed) return "";
    const r = s.getRangeAt(0).cloneRange();
    const inside = n => (n.nodeType === 1 ? n : n.parentElement)?.closest(".katex-display, .katex");
    const a = inside(r.startContainer), b = inside(r.endContainer);
    if (a) r.setStartBefore(a);
    if (b) r.setEndAfter(b);
    const box = document.createElement("div");
    box.appendChild(r.cloneContents());
    return readBox(box);
  }
  /* a página toda, pela ordem em que se vê */
  function readPage() {
    const main = document.getElementById("main");
    const all = [...main.querySelectorAll(BLOCKS)].filter(el => el.getClientRects().length && !el.closest("button, a, label, summary, nav, .licao, .kgroup, .gloss, .hist, .copiar, .troca") && !el.parentElement.closest(BLOCKS));
    return all.map(el => read(el)).filter(Boolean).map(t => /[.!?;:]$/.test(t) ? t : t + ".").join(" ");
  }

  let chip = null, chosen = "";
  const unchip = () => { chip?.remove(); chip = null; };
  function selection() {
    const main = document.getElementById("main"), s = getSelection();
    const text = main && s.rangeCount && !s.isCollapsed && main.contains(s.getRangeAt(0).commonAncestorContainer) ? readSelection() : "";
    if (!text) return unchip();
    chosen = text;
    if (!chip) {
      chip = document.body.appendChild(document.createElement("button"));
      chip.type = "button"; chip.className = "ler-selecao";
      chip.innerHTML = SPEAKER + "<span></span>";
      chip.lastChild.textContent = L("Ler seleção", "Read selection", "Leer selección");
      /* no toque, o botão não pode desfazer a seleção */
      chip.onpointerdown = e => e.preventDefault();
      chip.onclick = () => { say(chosen, null, null); unchip(); stopper(); };
    }
  }
  /* enquanto lê uma seleção ou a página, um botão para calar */
  function stopper() {
    if (!playing || playing.button) return;
    const b = document.body.appendChild(document.createElement("button"));
    b.type = "button"; b.className = "ler-selecao"; b.innerHTML = SPEAKER + "<span></span>";
    b.lastChild.textContent = L("Parar leitura", "Stop reading", "Detener lectura");
    b.onclick = stop;
    playing.stopper = b;
  }

  function add(main = document.getElementById("main")) {
    if (!main || !(native || synth)) return;
    main.querySelectorAll(BLOCKS + (main.id === "main" ? ", math-field" : ", section h3, .factos p")).forEach(el => {
      const field = el.tagName === "MATH-FIELD";
      const host = field ? el.parentElement : el;
      if (host.querySelector(":scope > .falar") || el.closest("button, a, label, summary, nav, .kgroup, .licao, .gloss, .hist, .copiar, .troca")) return;
      if (!field && (el.parentElement.closest(BLOCKS) || el.querySelector("button, input, select, math-field") || !el.textContent.trim())) return;
      const b = document.createElement("button");
      b.type = "button"; b.className = "falar"; b.innerHTML = SPEAKER;
      b.title = L("Falar", "Speak", "Hablar"); b.setAttribute("aria-label", b.title);
      b.onclick = e => {
        e.preventDefault(); e.stopPropagation();
        if (playing?.button === b) stop(); else say(read(el), field ? el : host, b);
      };
      if (field) el.after(b); else host.appendChild(b);
    });
    const title = main.querySelector("h1");
    if (title && main.id === "main" && !main.querySelector(".ler-tudo")) {
      const all = document.createElement("button");
      all.type = "button"; all.className = "falar ler-tudo"; all.innerHTML = SPEAKER + "<span></span>";
      all.lastChild.textContent = L("Ler tudo", "Read all", "Leer todo");
      all.onclick = () => { stop(); say(readPage(), null, null); stopper(); };
      title.after(all);
    }
  }
  synth?.getVoices();
  addEventListener("hashchange", () => { stop(); unchip(); });
  let waiting = 0;
  document.addEventListener("selectionchange", () => { clearTimeout(waiting); waiting = setTimeout(selection, 250); });
  addEventListener("pagehide", stop);
  addEventListener("DOMContentLoaded", () => {
    const main = document.getElementById("main");
    if (!main) return;
    let due = false;
    new MutationObserver(() => { if (!due) { due = true; queueMicrotask(() => { due = false; add(); }); } }).observe(main, { childList: true, subtree: true });
    add();
  });
  return { math, prose, read, readSelection, readPage, say, stop, add, acabou, dica };
})();
if (typeof module !== "undefined") module.exports = FALA;
