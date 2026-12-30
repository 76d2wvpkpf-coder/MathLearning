"use strict";
/* ===== Análise combinatória ===== */
const G_COMB = L("Análise combinatória", "Combinatorics", "Análisis combinatorio");

pagina({
  id: "contagem", group: G_COMB, sym: "n!",
  title: L("Contagem e permutações", "Counting and permutations", "Conteo y permutaciones"),
  sub: L("Princípios de contagem e fatorial", "Counting principles and factorial", "Principios de conteo y factorial"),
  lab(host) {
    painel(host, [["n", L("Elementos n", "Items n", "Elementos n"), 1, 8, 1, 3]], ({ n }, g) => {
      const letters = "ABCDEFGH".slice(0, n).split(""), list = [];
      (function walk(left, got) { if (list.length >= 120) return; if (!left.length) return list.push(got); left.forEach((c, i) => walk(left.filter((_, j) => j !== i), got + c)); })(letters, "");
      g.innerHTML = `<p class="lista">${list.join(" · ")}${fact(n) > 120 ? " …" : ""}</p>`;
      return { eq: `P_{${n}}=${n}!=${n > 1 ? Array.from({ length: n }, (_, i) => n - i).join("\\cdot ") + "=" : ""}${fact(n)}`,
        facts: [[L("Permutações em linha", "Linear permutations", "Permutaciones lineales"), `$${fact(n)}$`], [L("Permutações circulares", "Circular permutations", "Permutaciones circulares"), `$(${n}-1)!=${fact(n - 1)}$`]] };
    });
  },
  example: {
    kb: "letras",
    fields: [["p", L("Palavra (até 12 letras)", "Word (up to 12 letters)", "Palabra (hasta 12 letras)"), "BANANA", "expr"]],
    rand: () => ({ p: pick(["MATEMATICA", "ARARA", "BANANA", "LISBOA", "CASA", "PORTO", "OSSO", "ABACAXI"]) }),
    make({ p }) {
      const w = p.toUpperCase().replace(/\s/g, "");
      if (!/^\p{L}{2,12}$/u.test(w)) throw new Error(L("Escreve uma palavra com 2 a 12 letras.", "Type a word with 2 to 12 letters.", "Escribe una palabra de 2 a 12 letras."));
      const count = {}; for (const c of w) count[c] = (count[c] || 0) + 1;
      const rep = Object.entries(count).filter(x => x[1] > 1), n = w.length, total = fact(n) / rep.reduce((s, x) => s * fact(x[1]), 1);
      const steps = [L(`A palavra <strong>${w}</strong> tem $n=${n}$ letras.`, `The word <strong>${w}</strong> has $n=${n}$ letters.`, `La palabra <strong>${w}</strong> tiene $n=${n}$ letras.`)];
      if (rep.length) steps.push(L("Letras repetidas: ", "Repeated letters: ", "Letras repetidas: ") + rep.map(([c, k]) => `${c} (${k}×)`).join(", ") + ".",
        L("Trocar letras iguais entre si não cria um anagrama novo, por isso divide-se:", "Swapping equal letters creates no new anagram, so we divide:", "Intercambiar letras iguales no crea un anagrama nuevo, así que se divide:") + ` $\\dfrac{${n}!}{${rep.map(x => x[1] + "!").join("\\,")}}=\\dfrac{${fact(n)}}{${rep.map(x => fact(x[1])).join("\\cdot ")}}=${total}$.`);
      else steps.push(L("Não há letras repetidas:", "No letter is repeated:", "No hay letras repetidas:") + ` $P_{${n}}=${n}!=${total}$.`);
      steps.push(L(`Há <strong>${total}</strong> anagramas.`, `There are <strong>${total}</strong> anagrams.`, `Hay <strong>${total}</strong> anagramas.`));
      return { steps };
    }
  },
  quiz: [
    () => { const a = rint(2, 6), b = rint(2, 6), c = rint(2, 4); return QN(L(`Há ${a} camisolas, ${b} calças e ${c} pares de sapatos. Quantos conjuntos diferentes se podem formar?`, `There are ${a} shirts, ${b} pairs of trousers and ${c} pairs of shoes. How many different outfits can be made?`, `Hay ${a} camisas, ${b} pantalones y ${c} pares de zapatos. ¿Cuántos conjuntos distintos se pueden formar?`), a * b * c, [a + b + c, a * b, a * b + c], R`$${a}\cdot ${b}\cdot ${c}=${a * b * c}$`); },
    () => { const n = rint(3, 7); return QN(L(`De quantas maneiras se podem sentar ${n} pessoas em fila?`, `In how many ways can ${n} people sit in a row?`, `¿De cuántas maneras pueden sentarse ${n} personas en fila?`), fact(n), [n * n, fact(n - 1), 2 ** n], `$${n}!=${fact(n)}$`); },
    () => { const n = rint(4, 7); return QN(L(`De quantas maneiras se podem sentar ${n} pessoas à volta de uma mesa redonda?`, `In how many ways can ${n} people sit around a round table?`, `¿De cuántas maneras pueden sentarse ${n} personas alrededor de una mesa redonda?`), fact(n - 1), [fact(n), n * n, fact(n) / 2], `$(${n}-1)!=${fact(n - 1)}$`); },
    () => { const n = rint(5, 9); return QN(R`$\dfrac{${n}!}{${n - 2}!}=\ ?$`, n * (n - 1), [2, n, fact(2)], R`$${n}\cdot ${n - 1}=${n * (n - 1)}$`); }
  ]
},
D(L("Princípio fundamental da contagem", "Fundamental counting principle", "Principio fundamental del conteo"), L(R`Se uma escolha pode ser feita de $m$ maneiras e, para cada uma delas, uma segunda escolha pode ser feita de $n$ maneiras, então as duas podem ser feitas de $m\cdot n$ maneiras.`, R`If a choice can be made in $m$ ways and, for each of them, a second choice can be made in $n$ ways, both can be made in $m\cdot n$ ways.`, R`Si una elección puede hacerse de $m$ maneras y, para cada una, una segunda elección puede hacerse de $n$ maneras, ambas pueden hacerse de $m\cdot n$ maneras.`)) +
D(L("Fatorial", "Factorial", "Factorial"), L(R`Para $n\in\mathbb{N}$, $n!=n\cdot(n-1)\cdots 2\cdot 1$. Por convenção, $0!=1$.`, R`For $n\in\mathbb{N}$, $n!=n\cdot(n-1)\cdots 2\cdot 1$. By convention, $0!=1$.`, R`Para $n\in\mathbb{N}$, $n!=n\cdot(n-1)\cdots 2\cdot 1$. Por convenio, $0!=1$.`)) +
Pa(L(R`Uma <strong>permutação</strong> é uma ordenação de $n$ elementos distintos. O número de permutações é:`, R`A <strong>permutation</strong> is an ordering of $n$ distinct items. The number of permutations is:`, R`Una <strong>permutación</strong> es una ordenación de $n$ elementos distintos. El número de permutaciones es:`)) + F("P_n=n!"),
H(L("Princípio da adição", "Addition principle", "Principio de la suma"), L(R`Se dois casos não podem ocorrer ao mesmo tempo, o total é a soma: $m+n$.`, R`If two cases cannot happen together, the total is their sum: $m+n$.`, R`Si dos casos no pueden ocurrir a la vez, el total es la suma: $m+n$.`)) +
D(L("Permutações com repetição", "Permutations with repetition", "Permutaciones con repetición"), L("Com elementos repetidos, nas quantidades indicadas:", "With repeated items, in the given amounts:", "Con elementos repetidos, en las cantidades indicadas:") + R` $\dfrac{n!}{n_1!\,n_2!\cdots n_k!}$`) +
D(L("Permutações circulares", "Circular permutations", "Permutaciones circulares"), L(R`À volta de uma mesa, rodar todos não muda a disposição: $(n-1)!$.`, R`Around a table, rotating everyone changes nothing: $(n-1)!$.`, R`Alrededor de una mesa, rotar a todos no cambia la disposición: $(n-1)!$.`)) +
M(L("Como resolver um problema de contagem", "How to solve a counting problem", "Cómo resolver un problema de conteo"), L("Decide o que é escolhido e em que etapas.", "Decide what is chosen and in which stages.", "Decide qué se elige y en qué etapas."), L("Multiplica entre etapas sucessivas; soma entre casos que se excluem.", "Multiply across successive stages; add across exclusive cases.", "Multiplica entre etapas sucesivas; suma entre casos excluyentes."), L("Trata primeiro as restrições mais fortes.", "Handle the strongest restrictions first.", "Trata primero las restricciones más fuertes.")));

pagina({
  id: "arranjos", group: G_COMB, sym: "C",
  title: L("Arranjos e combinações", "Arrangements and combinations", "Variaciones y combinaciones"),
  sub: L("Escolher com e sem ordem", "Choosing with and without order", "Elegir con y sin orden"),
  lab(host) {
    painel(host, [["n", L("Elementos n", "Items n", "Elementos n"), 1, 12, 1, 5], ["k", L("Escolhidos k", "Chosen k", "Elegidos k"), 0, 12, 1, 3]], ({ n, k }, g) => {
      if (k > n) { g.innerHTML = ""; return { eq: "", facts: [["k > n", L("Sem repetição não há escolhas possíveis.", "Without repetition there is no possible choice.", "Sin repetición no hay elecciones posibles.")]] }; }
      const list = [];
      (function walk(from, got) { if (list.length >= 80) return; if (got.length === k) return list.push(got); for (let i = from; i < n; i++) walk(i + 1, got + "ABCDEFGHIJKL"[i]); })(0, "");
      g.innerHTML = `<p>${L("Combinações (a ordem não conta):", "Combinations (order ignored):", "Combinaciones (sin orden):")}</p><p class="lista">${list.map(x => `{${x.split("").join(",")}}`).join(" ")}${comb(n, k) > 80 ? " …" : ""}</p>`;
      return { eq: R`C^{${n}}_{${k}}=\dfrac{${n}!}{${k}!\,${n - k}!}=${comb(n, k)}`, facts: [[L("Arranjos (com ordem)", "Arrangements (ordered)", "Variaciones (con orden)"), `$${big(arr(n, k))}$`], [L("Arranjos com repetição", "With repetition, ordered", "Variaciones con repetición"), `$${n}^{${k}}=${big(n ** k)}$`], [L("Combinações com repetição", "Combinations with repetition", "Combinaciones con repetición"), `$${comb(n + k - 1, k)}$`]] };
    });
  },
  example: {
    fields: [["n", "n", "10"], ["k", "k", "3"]],
    rand: () => { const n = rint(5, 15); return { n: String(n), k: String(rint(2, Math.min(5, n))) }; },
    make({ n, k }) {
      inteiro(n, 1, 50, "n"); inteiro(k, 0, n, "k");
      const a = arr(n, k), c = comb(n, k), f = k ? Array.from({ length: k }, (_, i) => n - i).join(R`\cdot `) : "1";
      return { steps: [
        L("Se a ordem conta (por exemplo, presidente, secretário, tesoureiro), são arranjos:", "If order matters (say president, secretary, treasurer), they are arrangements:", "Si el orden importa (por ejemplo, presidente, secretario, tesorero), son variaciones:") + ` $A^{${n}}_{${k}}=${f}=${big(a)}$.`,
        L("Se a ordem não conta (uma comissão), cada grupo foi contado $k!$ vezes:", "If order does not matter (a committee), each group was counted $k!$ times:", "Si el orden no importa (una comisión), cada grupo se ha contado $k!$ veces:") + ` $C^{${n}}_{${k}}=\\dfrac{${big(a)}}{${k}!}=\\dfrac{${big(a)}}{${big(fact(k))}}=${big(c)}$.`,
        L("Com repetição e com ordem:", "With repetition, ordered:", "Con repetición y con orden:") + ` $${n}^{${k}}=${big(n ** k)}$.`
      ] };
    }
  },
  quiz: [
    () => { const n = rint(5, 10), k = rint(2, 3); return QN(L(`Quantas comissões de ${k} pessoas se podem formar com ${n} pessoas?`, `How many committees of ${k} can be formed from ${n} people?`, `¿Cuántas comisiones de ${k} personas se pueden formar con ${n} personas?`), comb(n, k), [arr(n, k), n * k, n ** k], `$C^{${n}}_{${k}}=${comb(n, k)}$`); },
    () => { const n = rint(5, 10); return QN(L(`Numa corrida com ${n} atletas, quantos pódios (1.º, 2.º, 3.º) são possíveis?`, `In a race with ${n} athletes, how many podiums (1st, 2nd, 3rd) are possible?`, `En una carrera con ${n} atletas, ¿cuántos podios (1.º, 2.º, 3.º) son posibles?`), arr(n, 3), [comb(n, 3), n ** 3, 3 * n], R`$${n}\cdot ${n - 1}\cdot ${n - 2}=${arr(n, 3)}$`); },
    () => { const k = rint(3, 5); return QN(L(`Quantos códigos de ${k} algarismos existem (podendo repetir)?`, `How many ${k}-digit codes exist (repetition allowed)?`, `¿Cuántos códigos de ${k} dígitos existen (con repetición)?`), 10 ** k, [arr(10, k), comb(10, k), 10 * k], `$10^{${k}}=${10 ** k}$`); },
    () => { const n = rint(5, 12); return QN(L(`Numa sala com ${n} pessoas, todos se cumprimentam uma vez. Quantos apertos de mão há?`, `In a room of ${n} people, each pair shakes hands once. How many handshakes are there?`, `En una sala con ${n} personas, todos se saludan una vez. ¿Cuántos apretones de manos hay?`), comb(n, 2), [n * (n - 1), n * n, 2 * n], `$C^{${n}}_{2}=${comb(n, 2)}$`); }
  ]
},
D(L("Arranjos sem repetição", "Arrangements without repetition", "Variaciones sin repetición"), L("Sequências ordenadas de $k$ elementos distintos escolhidos entre $n$:", "Ordered sequences of $k$ distinct items chosen from $n$:", "Secuencias ordenadas de $k$ elementos distintos elegidos entre $n$:") + R` $A^n_k=\dfrac{n!}{(n-k)!}$`) +
D(L("Combinações", "Combinations", "Combinaciones"), L("Subconjuntos de $k$ elementos; a ordem não conta:", "Subsets of $k$ items; order does not matter:", "Subconjuntos de $k$ elementos; el orden no importa:") + R` $C^n_k=\dbinom{n}{k}=\dfrac{n!}{k!\,(n-k)!}$`) +
Pa(L("A pergunta decisiva: trocar a ordem dá um resultado diferente?", "The key question: does changing the order give a different result?", "La pregunta decisiva: ¿cambiar el orden da un resultado distinto?")),
table(["", L("com ordem", "ordered", "con orden"), L("sem ordem", "unordered", "sin orden")], [[L("sem repetição", "no repetition", "sin repetición"), R`$\dfrac{n!}{(n-k)!}$`, R`$\dbinom{n}{k}$`], [L("com repetição", "with repetition", "con repetición"), "$n^k$", R`$\dbinom{n+k-1}{k}$`]]) +
H(L("Propriedades das combinações", "Properties of combinations", "Propiedades de las combinaciones"), R`$\dbinom{n}{0}=\dbinom{n}{n}=1$, $\dbinom{n}{1}=n$`, L("Simetria:", "Symmetry:", "Simetría:") + R` $\dbinom{n}{k}=\dbinom{n}{n-k}$`, L("Relação de Pascal:", "Pascal's rule:", "Regla de Pascal:") + R` $\dbinom{n}{k}=\dbinom{n-1}{k-1}+\dbinom{n-1}{k}$`, L("Número total de subconjuntos:", "Total number of subsets:", "Número total de subconjuntos:") + R` $\sum_{k=0}^{n}\dbinom{n}{k}=2^n$`));

pagina({
  id: "newton", group: G_COMB, sym: "(a+b)ⁿ",
  title: L("Binómio de Newton", "Binomial theorem", "Binomio de Newton"),
  sub: L("Triângulo de Pascal e potências", "Pascal's triangle and powers", "Triángulo de Pascal y potencias"),
  lab(host) {
    painel(host, [["n", "n", 0, 10, 1, 4]], ({ n }, g) => {
      g.innerHTML = `<div class="pascal">${Array.from({ length: n + 1 }, (_, i) => `<div${i === n ? ' class="on"' : ""}>${Array.from({ length: i + 1 }, (_, k) => `<span>${comb(i, k)}</span>`).join("")}</div>`).join("")}</div>`;
      return { eq: `(a+b)^{${n}}=${newton("a", "b", n)}`, facts: [[L("Soma da linha", "Row sum", "Suma de la fila"), `$2^{${n}}=${2 ** n}$`], [L("Número de termos", "Number of terms", "Número de términos"), `$${n + 1}$`]] };
    });
  },
  example: {
    fields: [["a", "a", "1"], ["b", "b", "2"], ["n", "n", "5"]],
    rand: () => ({ a: String(rint(1, 3)), b: String(rnz(-3, 3)), n: String(rint(3, 7)) }),
    make({ a, b, n }) {
      inteiro(a, -20, 20, "a"); inteiro(b, -20, 20, "b"); inteiro(n, 1, 10, "n");
      const coefs = Array.from({ length: n + 1 }, (_, k) => comb(n, k) * a ** (n - k) * b ** k);
      const poli = coefs.map((c, k) => { const e = n - k, v = e === 0 ? "" : e === 1 ? "x" : `x^{${e}}`; return c === 0 ? "" : `${c < 0 ? "-" : k ? "+" : ""}${Math.abs(c) === 1 && v ? "" : Math.abs(c)}${v}`; }).join("") || "0";
      return { steps: [
        L("Desenvolvemos", "We expand", "Desarrollamos") + ` $(${a === 1 ? "" : a === -1 ? "-" : a}x ${S(b)})^{${n}}$.`,
        L("Linha do triângulo de Pascal:", "Row of Pascal's triangle:", "Fila del triángulo de Pascal:") + ` $${Array.from({ length: n + 1 }, (_, k) => comb(n, k)).join(",\\;")}$.`,
        L("Termo geral:", "General term:", "Término general:") + ` $T_{k+1}=\\dbinom{${n}}{k}(${a}x)^{${n}-k}(${b})^{k}$.`,
        L("Resultado:", "Result:", "Resultado:") + ` $${poli}$.`
      ] };
    }
  },
  quiz: [
    () => { const n = rint(5, 9), k = rint(2, 3); return QN(L(`Qual é o número da linha ${n}, posição ${k}, do triângulo de Pascal (a contar de 0)?`, `What is the number in row ${n}, position ${k}, of Pascal's triangle (counting from 0)?`, `¿Qué número está en la fila ${n}, posición ${k}, del triángulo de Pascal (contando desde 0)?`), comb(n, k), [comb(n, k + 1) + 1, n * k, comb(n - 1, k)], R`$\dbinom{${n}}{${k}}=${comb(n, k)}$`); },
    () => { const n = rint(3, 9); return QN(L(`Qual é a soma dos coeficientes de $(x+1)^{${n}}$?`, `What is the sum of the coefficients of $(x+1)^{${n}}$?`, `¿Cuál es la suma de los coeficientes de $(x+1)^{${n}}$?`), 2 ** n, [n + 1, 2 * n, n * n], `$2^{${n}}=${2 ** n}$`); },
    () => { const n = rint(4, 7), a = rint(2, 3); return QN(L(`Qual é o coeficiente de $x^2$ em $(x+${a})^{${n}}$?`, `What is the coefficient of $x^2$ in $(x+${a})^{${n}}$?`, `¿Cuál es el coeficiente de $x^2$ en $(x+${a})^{${n}}$?`), comb(n, 2) * a ** (n - 2), [comb(n, 2), a ** (n - 2), comb(n, 2) * a ** 2], R`$\dbinom{${n}}{2}\cdot ${a}^{${n - 2}}=${comb(n, 2) * a ** (n - 2)}$`); },
    () => { const n = rint(3, 12); return QN(L(`Quantos termos tem o desenvolvimento de $(a+b)^{${n}}$?`, `How many terms does the expansion of $(a+b)^{${n}}$ have?`, `¿Cuántos términos tiene el desarrollo de $(a+b)^{${n}}$?`), n + 1, [n, 2 * n, 2 ** n], `$n+1=${n + 1}$`); }
  ]
},
D(L("Teorema binomial", "Binomial theorem", "Teorema del binomio"), L(R`Para todo o $n\in\mathbb{N}_0$:`, R`For every integer $n\ge0$:`, R`Para todo entero $n\ge0$:`) + R` $\displaystyle (a+b)^n=\sum_{k=0}^{n}\binom{n}{k}a^{n-k}b^{k}$`) +
Pa(L("Os coeficientes são os números da linha $n$ do triângulo de Pascal, onde cada número é a soma dos dois que estão por cima.", "The coefficients are row $n$ of Pascal's triangle, where each number is the sum of the two above it.", "Los coeficientes son la fila $n$ del triángulo de Pascal, donde cada número es la suma de los dos de arriba.")),
D(L("Termo geral", "General term", "Término general"), R`$T_{k+1}=\dbinom{n}{k}a^{n-k}b^{k}$, $k=0,1,\dots,n$`) +
M(L("Como achar o coeficiente de uma potência", "How to find the coefficient of a power", "Cómo hallar el coeficiente de una potencia"), L("Escreve o termo geral.", "Write the general term.", "Escribe el término general."), L("Iguala o expoente de $x$ ao pretendido e resolve em $k$.", "Set the exponent of $x$ to the one wanted and solve for $k$.", "Iguala el exponente de $x$ al buscado y despeja $k$."), L("Substitui $k$ no coeficiente.", "Substitute $k$ into the coefficient.", "Sustituye $k$ en el coeficiente.")));

function newton(a, b, n) {
  if (!n) return "1";
  return Array.from({ length: n + 1 }, (_, k) => { const c = comb(n, k), p = (v, e) => e === 0 ? "" : e === 1 ? v : `${v}^{${e}}`; return `${c === 1 ? "" : c}${p(a, n - k)}${p(b, k)}`; }).join("+");
}
