"use strict";
/* ===== Álgebra booleana ===== */
const G_BOOL = L("Álgebra booleana", "Boolean algebra", "Álgebra booleana");

/* expressões: ¬ ! ~ '   ∧ & * ·   ∨ | +   ⊕ ^   → ->   ↔ <->  e letras coladas (AB = A∧B) */
function lerBool(src) {
  const s = src.replace(/<->|↔/g, "=").replace(/->|→/g, ">").replace(/¬|~/g, "!").replace(/∧|\*|·|\.|&&|&/g, "&").replace(/∨|\+|\|\||\|/g, "|").replace(/⊕/g, "^").replace(/’|′/g, "'").replace(/\s/g, "").toUpperCase();
  let i = 0; const vars = new Set();
  const erro = () => { throw new Error(L("Não entendi a expressão. Exemplo: (A ∨ ¬B) ∧ C", "I could not read the expression. Example: (A ∨ ¬B) ∧ C", "No entendí la expresión. Ejemplo: (A ∨ ¬B) ∧ C")); };
  const bin = (next, ops) => () => { let a = next(); while (ops[s[i]]) { const op = s[i++]; a = { op, a, b: next() }; } return a; };
  const atom = () => {
    let n;
    if (s[i] === "!") { i++; return { op: "!", a: atom() }; }
    if (s[i] === "(") { i++; n = iff(); if (s[i++] !== ")") erro(); }
    else if (/[A-F]/.test(s[i] || "")) { vars.add(s[i]); n = { v: s[i++] }; }
    else if (s[i] === "0" || s[i] === "1") n = { k: s[i++] === "1" };
    else erro();
    while (s[i] === "'") { i++; n = { op: "!", a: n }; }
    return n;
  };
  const and = () => { let a = atom(); while (s[i] === "&" || /[A-F(!01]/.test(s[i] || "")) { if (s[i] === "&") i++; a = { op: "&", a, b: atom() }; } return a; };
  const xor = bin(and, { "^": 1 }), or = bin(xor, { "|": 1 }), imp = bin(or, { ">": 1 }), iff = bin(imp, { "=": 1 });
  const tree = iff(); if (i < s.length) erro();
  if (vars.size > 4) throw new Error(L("Usa no máximo 4 variáveis.", "Use at most 4 variables.", "Usa como máximo 4 variables."));
  return { tree, vars: [...vars].sort() };
}
const vale = (n, env) => n.v ? env[n.v] : "k" in n ? n.k : n.op === "!" ? !vale(n.a, env) : ({ "&": (a, b) => a && b, "|": (a, b) => a || b, "^": (a, b) => a !== b, ">": (a, b) => !a || b, "=": (a, b) => a === b })[n.op](vale(n.a, env), vale(n.b, env));
const texBool = (n, up = 0) => {
  if (n.v) return n.v;
  if ("k" in n) return n.k ? "1" : "0";
  if (n.op === "!") return R`\overline{${texBool(n.a)}}`;
  const [p, sym] = { "=": [1, R`\leftrightarrow`], ">": [2, R`\rightarrow`], "|": [3, R`\lor`], "^": [4, R`\oplus`], "&": [5, R`\land`] }[n.op];
  const t = `${texBool(n.a, p)} ${sym} ${texBool(n.b, p + 1)}`;
  return p < up ? `(${t})` : t;
};
const linhas = vars => Array.from({ length: 2 ** vars.length }, (_, m) => Object.fromEntries(vars.map((v, k) => [v, !!(m >> (vars.length - 1 - k) & 1)])));
/* Quine–McCluskey: soma de produtos mínima (até 4 variáveis) */
function minimizar(vars, ones) {
  const n = vars.length;
  if (!ones.length) return "0";
  if (ones.length === 2 ** n) return "1";
  let level = ones.map(m => ({ v: m, mask: 0 })), primes = [];
  while (level.length) {
    const next = new Map(), used = new Set();
    level.forEach((a, i) => level.forEach((b, j) => { const d = a.v ^ b.v; if (j > i && a.mask === b.mask && d && !(d & (d - 1))) { used.add(i); used.add(j); const t = { v: a.v & ~d, mask: a.mask | d }; next.set(t.v + "," + t.mask, t); } }));
    primes.push(...level.filter((_, i) => !used.has(i))); level = [...next.values()];
  }
  const covers = (p, m) => (m & ~p.mask) === p.v, lits = p => n - p.mask.toString(2).replace(/0/g, "").length;
  let best = null;
  const search = (left, chosen) => {
    const cost = chosen.reduce((s, p) => s + 10 + lits(p), 0);
    if (best && cost >= best.cost) return;
    if (!left.length) { best = { cost, chosen }; return; }
    primes.filter(p => covers(p, left[0])).forEach(p => search(left.filter(m => !covers(p, m)), [...chosen, p]));
  };
  search(ones, []);
  return best.chosen.map(p => vars.map((v, k) => { const bit = 1 << (n - 1 - k); return p.mask & bit ? "" : p.v & bit ? v : R`\overline{${v}}`; }).join("")).join(" + ");
}
function tabela(src) {
  const { tree, vars } = lerBool(src), rows = linhas(vars), out = rows.map(e => vale(tree, e));
  const html = table([...vars.map(v => `$${v}$`), `$${texBool(tree)}$`], rows.map((e, i) => [...vars.map(v => +e[v]), `<b class="${out[i] ? "um" : "zero"}">${+out[i]}</b>`]));
  const ones = out.map((v, i) => v ? i : -1).filter(i => i >= 0);
  const tipo = ones.length === rows.length ? L("tautologia (sempre verdadeira)", "tautology (always true)", "tautología (siempre verdadera)") : !ones.length ? L("contradição (sempre falsa)", "contradiction (always false)", "contradicción (siempre falsa)") : L("contingência", "contingency", "contingencia");
  const minterm = i => vars.map(v => rows[i][v] ? v : R`\overline{${v}}`).join("");
  return { tree, vars, rows, ones, html, tipo, sop: ones.map(minterm).join(" + ") || "0", min: minimizar(vars, ones) };
}

pagina({
  id: "booleana", group: G_BOOL, sym: "∧∨¬",
  title: L("Tabelas de verdade", "Truth tables", "Tablas de verdad"),
  sub: L("Operadores lógicos", "Logical operators", "Operadores lógicos"),
  lab(host) {
    const box = el(`<div><label>${L("Expressão", "Expression", "Expresión")}<input class="wide" data-kb="logica" value="(A ∨ B) ∧ ¬C" autocapitalize="characters" autocomplete="off"></label><div class="row">${["¬", "∧", "∨", "⊕", "→", "↔", "(", ")", "A", "B", "C", "D"].map(k => `<button type="button">${k}</button>`).join("")}</div><div class="res" aria-live="polite"></div></div>`);
    host.appendChild(box);
    const input = box.querySelector("input"), res = box.querySelector(".res");
    const update = () => { try { const t = tabela(input.value); res.innerHTML = `${t.html}<p>${L("É uma", "It is a", "Es una")} ${t.tipo}.</p><p>${L("Forma mínima:", "Minimal form:", "Forma mínima:")} $${t.min}$</p>`; tex(res); } catch (e) { res.innerHTML = `<p class="error">${esc(e.message)}</p>`; } };
    box.querySelectorAll("button").forEach(b => b.onclick = () => { const a = input.selectionStart ?? input.value.length, z = input.selectionEnd ?? a; input.value = input.value.slice(0, a) + b.textContent + input.value.slice(z); input.setSelectionRange(a + 1, a + 1); update(); });
    input.oninput = update; update();
  },
  example: {
    kb: "logica",
    fields: [["x", L("Expressão", "Expression", "Expresión"), "A → (B ∨ C)", "expr"]],
    rand: () => ({ x: pick(["¬(A ∧ B)", "A ∨ (A ∧ B)", "(A → B) ↔ (¬B → ¬A)", "A ⊕ B ⊕ C", "AB + A'C + BC", "¬A ∨ (B ∧ C)", "A ∧ ¬A"]) }),
    make({ x }) {
      const t = tabela(x);
      return { steps: [
        L("Expressão:", "Expression:", "Expresión:") + ` $${texBool(t.tree)}$.`,
        L(`Com ${t.vars.length} variáveis há $2^{${t.vars.length}}=${t.rows.length}$ linhas.`, `With ${t.vars.length} variables there are $2^{${t.vars.length}}=${t.rows.length}$ rows.`, `Con ${t.vars.length} variables hay $2^{${t.vars.length}}=${t.rows.length}$ filas.`) + t.html,
        L("Classificação:", "Classification:", "Clasificación:") + ` ${t.tipo}.`,
        L("Forma canónica (soma de mintermos):", "Canonical form (sum of minterms):", "Forma canónica (suma de minitérminos):") + ` $${t.sop}$.`,
        L("Forma simplificada:", "Simplified form:", "Forma simplificada:") + ` $${t.min}$.`
      ] };
    }
  },
  quiz: [
    () => { const a = rint(0, 1), b = rint(0, 1), c = rint(0, 1), r = +((a || b) && !c); return Q(L(`Com $A=${a}$, $B=${b}$, $C=${c}$, quanto vale $(A\\lor B)\\land\\overline{C}$?`, `With $A=${a}$, $B=${b}$, $C=${c}$, what is $(A\\lor B)\\land\\overline{C}$?`, `Con $A=${a}$, $B=${b}$, $C=${c}$, ¿cuánto vale $(A\\lor B)\\land\\overline{C}$?`), `$${r}$`, [`$${1 - r}$`, L("indefinido", "undefined", "indefinido")], L("Calcula primeiro dentro dos parênteses e a negação.", "Work out the brackets and the negation first.", "Calcula primero los paréntesis y la negación.")); },
    () => Q(L("Pelas leis de De Morgan, $\\overline{A\\land B}$ é igual a", "By De Morgan's laws, $\\overline{A\\land B}$ equals", "Por las leyes de De Morgan, $\\overline{A\\land B}$ es igual a"), R`$\overline{A}\lor\overline{B}$`, [R`$\overline{A}\land\overline{B}$`, R`$A\lor B$`, R`$\overline{A}\land B$`], L("A negação troca ∧ por ∨.", "Negation swaps ∧ and ∨.", "La negación intercambia ∧ y ∨.")),
    () => Q(L("Quando é que $A\\rightarrow B$ é falsa?", "When is $A\\rightarrow B$ false?", "¿Cuándo es falsa $A\\rightarrow B$?"), "$A=1,\\ B=0$", ["$A=0,\\ B=1$", "$A=0,\\ B=0$", "$A=1,\\ B=1$"], L("Só quando o antecedente é verdadeiro e o consequente falso.", "Only when the antecedent is true and the consequent false.", "Solo cuando el antecedente es verdadero y el consecuente falso.")),
    () => { const n = rint(2, 6); return QN(L(`Quantas linhas tem a tabela de verdade de uma expressão com ${n} variáveis?`, `How many rows does the truth table of an expression with ${n} variables have?`, `¿Cuántas filas tiene la tabla de verdad de una expresión con ${n} variables?`), 2 ** n, [2 * n, n * n, n + 2], `$2^{${n}}=${2 ** n}$`); }
  ]
},
D(L("Proposições e valores lógicos", "Propositions and truth values", "Proposiciones y valores lógicos"), L("Em álgebra booleana as variáveis só tomam dois valores: <strong>0</strong> (falso) e <strong>1</strong> (verdadeiro).", "In Boolean algebra variables take only two values: <strong>0</strong> (false) and <strong>1</strong> (true).", "En álgebra booleana las variables solo toman dos valores: <strong>0</strong> (falso) y <strong>1</strong> (verdadero).")) +
table(["$A$", "$B$", R`$\overline{A}$`, R`$A\land B$`, R`$A\lor B$`, R`$A\oplus B$`, R`$A\rightarrow B$`, R`$A\leftrightarrow B$`], [[0, 0, 1, 0, 0, 0, 1, 1], [0, 1, 1, 0, 1, 1, 1, 0], [1, 0, 0, 0, 1, 1, 0, 0], [1, 1, 0, 1, 1, 0, 1, 1]]) +
H(L("Operadores", "Operators", "Operadores"), L("Negação (NOT), conjunção (AND) e disjunção (OR) são os operadores de base.", "Negation (NOT), conjunction (AND) and disjunction (OR) are the basic operators.", "Negación (NOT), conjunción (AND) y disyunción (OR) son los operadores básicos."), L("XOR é verdadeiro quando os dois valores são diferentes.", "XOR is true when the two values differ.", "XOR es verdadero cuando los dos valores son distintos."), L("Precedência: ¬, ∧, ⊕, ∨, →, ↔.", "Precedence: ¬, ∧, ⊕, ∨, →, ↔.", "Precedencia: ¬, ∧, ⊕, ∨, →, ↔.")),
D(L("Tautologia, contradição e equivalência", "Tautology, contradiction and equivalence", "Tautología, contradicción y equivalencia"), L("Uma expressão é uma tautologia se for sempre 1 e uma contradição se for sempre 0. Duas expressões são equivalentes se tiverem a mesma tabela de verdade.", "An expression is a tautology if it is always 1 and a contradiction if it is always 0. Two expressions are equivalent if they have the same truth table.", "Una expresión es una tautología si siempre vale 1 y una contradicción si siempre vale 0. Dos expresiones son equivalentes si tienen la misma tabla de verdad.")) +
M(L("Como construir uma tabela de verdade", "How to build a truth table", "Cómo construir una tabla de verdad"), L("Lista as $2^n$ combinações das $n$ variáveis, contando em binário.", "List the $2^n$ combinations of the $n$ variables, counting in binary.", "Enumera las $2^n$ combinaciones de las $n$ variables, contando en binario."), L("Calcula as subexpressões de dentro para fora.", "Evaluate subexpressions from the inside out.", "Calcula las subexpresiones de dentro hacia fuera."), L("A última coluna é o resultado.", "The last column is the result.", "La última columna es el resultado.")));

const GRAY = [0, 1, 3, 2];
pagina({
  id: "karnaugh", group: G_BOOL, sym: "K",
  title: L("Simplificação e circuitos", "Simplification and circuits", "Simplificación y circuitos"),
  sub: L("Leis, mapas de Karnaugh e portas lógicas", "Laws, Karnaugh maps and logic gates", "Leyes, mapas de Karnaugh y puertas lógicas"),
  lab(host) {
    const ones = new Set([3, 5, 7, 11, 15]), vars = ["A", "B", "C", "D"], bits = g => (g >> 1) + "" + (g & 1);
    host.appendChild(el(`<p>${L("Mapa de Karnaugh de 4 variáveis: toca nas casas para mudar a saída.", "4-variable Karnaugh map: tap the cells to change the output.", "Mapa de Karnaugh de 4 variables: toca las casillas para cambiar la salida.")}</p>`));
    const g = el(`<div class="karnaugh"></div>`), out = el(`<div class="formula" aria-live="polite"></div>`); host.appendChild(g); host.appendChild(out);
    const draw = () => {
      g.innerHTML = `<span>AB\\CD</span>${GRAY.map(c => `<span>${bits(c)}</span>`).join("")}` + GRAY.map(r => `<span>${bits(r)}</span>` + GRAY.map(c => { const m = r * 4 + c; return `<button type="button" data-m="${m}" aria-pressed="${ones.has(m)}">${+ones.has(m)}</button>`; }).join("")).join("");
      out.innerHTML = `$F=${minimizar(vars, [...ones].sort((a, b) => a - b))}$`; tex(out);
      g.querySelectorAll("button").forEach(b => b.onclick = () => { const m = +b.dataset.m; ones.has(m) ? ones.delete(m) : ones.add(m); draw(); });
    };
    draw();
  },
  example: {
    kb: "dados",
    fields: [["m", L("Mintermos (0 a 15)", "Minterms (0 to 15)", "Minitérminos (0 a 15)"), "0 2 8 10", "expr"]],
    rand: () => ({ m: shuffle(Array.from({ length: 16 }, (_, i) => i)).slice(0, rint(3, 8)).sort((a, b) => a - b).join(" ") }),
    make({ m }) {
      const ones = [...new Set(m.split(/[;,\s]+/).filter(Boolean).map(Number))].sort((a, b) => a - b);
      if (!ones.length || ones.some(x => !Number.isInteger(x) || x < 0 || x > 15)) throw new Error(L("Escreve números inteiros de 0 a 15.", "Type whole numbers from 0 to 15.", "Escribe números enteros de 0 a 15."));
      const vars = ["A", "B", "C", "D"], bin = x => x.toString(2).padStart(4, "0"), min = minimizar(vars, ones);
      return { steps: [
        L("Cada mintermo é uma linha da tabela em binário (ABCD):", "Each minterm is a table row in binary (ABCD):", "Cada minitérmino es una fila de la tabla en binario (ABCD):") + " " + ones.map(x => `${x} = ${bin(x)}`).join(", ") + ".",
        L("Agrupam-se casas vizinhas do mapa em blocos de 1, 2, 4 ou 8; em cada bloco desaparecem as variáveis que mudam.", "Adjacent cells of the map are grouped in blocks of 1, 2, 4 or 8; in each block the changing variables disappear.", "Se agrupan casillas vecinas del mapa en bloques de 1, 2, 4 u 8; en cada bloque desaparecen las variables que cambian."),
        L("Função mínima:", "Minimal function:", "Función mínima:") + ` $F=${min}$.`
      ] };
    }
  },
  quiz: [
    () => Q(L("A que é igual $A+A\\,B$?", "What does $A+A\\,B$ equal?", "¿A qué es igual $A+A\\,B$?"), "$A$", ["$B$", "$AB$", "$A+B$"], L("Lei da absorção.", "Absorption law.", "Ley de absorción.")),
    () => Q(L("A que é igual $A+\\overline{A}\\,B$?", "What does $A+\\overline{A}\\,B$ equal?", "¿A qué es igual $A+\\overline{A}\\,B$?"), "$A+B$", ["$A$", "$B$", "$AB$"], R`$A+\overline{A}B=(A+\overline{A})(A+B)$`),
    () => Q(L("Qual destas portas é universal (permite construir todas as outras)?", "Which of these gates is universal (can build all the others)?", "¿Cuál de estas puertas es universal (permite construir todas las demás)?"), "NAND", ["AND", "OR", "XOR"], L("NAND (tal como NOR) é funcionalmente completa.", "NAND (like NOR) is functionally complete.", "NAND (igual que NOR) es funcionalmente completa.")),
    () => Q(L("Num mapa de Karnaugh, um bloco de 4 casas num mapa de 4 variáveis dá um termo com quantas variáveis?", "In a 4-variable Karnaugh map, a block of 4 cells gives a term with how many variables?", "En un mapa de Karnaugh de 4 variables, un bloque de 4 casillas da un término con cuántas variables?"), "2", ["1", "3", "4"], L("Cada duplicação do bloco elimina uma variável.", "Each doubling of the block removes one variable.", "Cada duplicación del bloque elimina una variable."))
  ]
},
D(L("Leis da álgebra booleana", "Laws of Boolean algebra", "Leyes del álgebra booleana"), L("Usa-se $+$ para OU, o produto para E e a barra para a negação.", "We write $+$ for OR, a product for AND and a bar for negation.", "Se usa $+$ para O, el producto para Y y la barra para la negación.")) +
table([L("Lei", "Law", "Ley"), L("Soma", "Sum", "Suma"), L("Produto", "Product", "Producto")], [
  [L("Identidade", "Identity", "Identidad"), "$A+0=A$", R`$A\cdot 1=A$`], [L("Elemento absorvente", "Null", "Elemento absorbente"), "$A+1=1$", R`$A\cdot 0=0$`], [L("Idempotência", "Idempotence", "Idempotencia"), "$A+A=A$", R`$A\cdot A=A$`],
  [L("Complemento", "Complement", "Complemento"), R`$A+\overline{A}=1$`, R`$A\cdot\overline{A}=0$`], [L("Absorção", "Absorption", "Absorción"), "$A+AB=A$", "$A(A+B)=A$"], [L("Distributiva", "Distributive", "Distributiva"), "$A+BC=(A+B)(A+C)$", "$A(B+C)=AB+AC$"], ["De Morgan", R`$\overline{A+B}=\overline{A}\,\overline{B}$`, R`$\overline{AB}=\overline{A}+\overline{B}$`]]),
H(L("Portas lógicas", "Logic gates", "Puertas lógicas"), L("NOT inverte; AND dá 1 só se todas as entradas forem 1; OR dá 1 se alguma for 1.", "NOT inverts; AND gives 1 only if all inputs are 1; OR gives 1 if any is 1.", "NOT invierte; AND da 1 solo si todas las entradas son 1; OR da 1 si alguna es 1."), L("NAND e NOR são as negações de AND e OR, e cada uma é universal.", "NAND and NOR are the negations of AND and OR, and each is universal.", "NAND y NOR son las negaciones de AND y OR, y cada una es universal."), L("Meio-somador: soma $S=A\\oplus B$ e transporte $C=A\\land B$.", "Half adder: sum $S=A\\oplus B$ and carry $C=A\\land B$.", "Semisumador: suma $S=A\\oplus B$ y acarreo $C=A\\land B$.")) +
M(L("Como simplificar com um mapa de Karnaugh", "How to simplify with a Karnaugh map", "Cómo simplificar con un mapa de Karnaugh"), L("Põe os 1 da tabela no mapa (as linhas e colunas seguem o código de Gray).", "Put the table's 1s in the map (rows and columns follow Gray code).", "Coloca los 1 de la tabla en el mapa (filas y columnas siguen el código Gray)."), L("Forma os maiores blocos possíveis, de tamanho potência de 2; as bordas são vizinhas.", "Make the largest blocks possible, with power-of-2 size; edges wrap around.", "Forma los bloques más grandes posibles, de tamaño potencia de 2; los bordes son vecinos."), L("Cobre todos os 1 com o menor número de blocos.", "Cover all 1s with as few blocks as possible.", "Cubre todos los 1 con el menor número de bloques.")));
