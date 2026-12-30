"use strict";
/* Sugestões enquanto se escreve: completam o nome que vai a meio, propõem o que costuma vir a seguir
   e vão buscar ao histórico as expressões que começam da mesma maneira. O mesmo que cpp/core/src/plaintext.cpp. */
const SUGERIR = (() => {
  const NOMES = [["raiz sqrt", "raiz(", "√"], ["cbrt", "cbrt(", "∛"], ["sen sin seno", "sen(", "sen"], ["cos cosseno", "cos(", "cos"], ["tan tg tangente", "tan(", "tan"],
    ["ln", "ln(", "ln"], ["log logaritmo", "log(", "log"], ["asin arcsen arcsin", "asin(", "arcsen"], ["acos arccos", "acos(", "arccos"], ["atan arctan arctg", "atan(", "arctg"],
    ["abs modulo módulo", "abs(", "|x|"], ["exp", "exp(", "eˣ"], ["derivada", "derivada(", "d⁄dx"], ["int integral primitiva", "int(", "∫"], ["lim limite", "lim(", "lim"],
    ["sum somatorio somatório", "sum(", "Σ"], ["pi", "pi", "π"], ["infinito inf", "inf", "∞"], ["fatorial", "fatorial(", "n!"]];
  function list(src, history = []) {
    const out = [], add = (label, next) => { if (next !== src && !out.some(o => o.next === next)) out.push({ label, next }); };
    const word = /[a-zà-ÿ]+$/i.exec(src)?.[0].toLowerCase() ?? "";
    const head = src.slice(0, src.length - word.length);
    if (word) NOMES.forEach(([names, text, label]) => { if (names.split(" ").some(n => n.startsWith(word))) add(label, head + text); });
    /* o histórico primeiro que o resto: poupa mais */
    const past = src ? history.filter(h => h.length > src.length && h.startsWith(src)).slice(0, 2) : [];
    const completing = out.length > 0;
    if (!completing) {
      const open = [...src].reduce((n, c) => n + (c === "(" ? 1 : c === ")" ? -1 : 0), 0);
      const then = (label, text) => add(label, src + text);
      if (!src) [["x", "x"], ["x²", "x^2"], ["√", "raiz("], ["(", "("], ["sen", "sen("], ["ln", "ln("], ["∫", "int("], ["lim", "lim("], ["d⁄dx", "derivada("]].forEach(([l, t]) => then(l, t));
      else if (/[\dxπ)²³|!∞e]$/i.test(src)) {
        if (open > 0) then(")", ")");
        if (open > 0 && /(int|lim|sum|c)\([^()]*$/i.test(src)) then(";", "; ");
        if (/x\)*$/i.test(src)) { then("x²", "²"); then("x³", "³"); }
        then("xⁿ", "^"); then("a⁄b", "/"); then("+", "+"); then("−", "-"); if (!open && !/[=<>≤≥]/.test(src)) then("= 0", "=0");
      } else [["x", "x"], ["(", "("], ["√", "raiz("], ["π", "pi"], ["sen", "sen("], ["cos", "cos("], ["ln", "ln("]].forEach(([l, t]) => then(l, t));
    }
    return [...past.map(h => ({ label: "↺ " + h, next: h })), ...out].slice(0, 8);
  }
  return { list };
})();
