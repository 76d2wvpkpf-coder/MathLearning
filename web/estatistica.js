"use strict";
/* ===== Estatística e probabilidade ===== */
const G_EST = L("Estatística e probabilidade", "Statistics and probability", "Estadística y probabilidad");

function lerDados(s) {
  const d = s.trim().split(/[;\s]+/).filter(Boolean).map(parseNum);
  if (d.length < 2 || d.length > 60 || d.some(x => !isFinite(x) || Math.abs(x) > 1e6)) throw new Error(L("Escreve entre 2 e 60 números separados por espaços ou ponto e vírgula.", "Type 2 to 60 numbers separated by spaces or semicolons.", "Escribe entre 2 y 60 números separados por espacios o punto y coma."));
  return d;
}
function resumo(d) {
  const s = d.slice().sort((a, b) => a - b), n = s.length, mean = s.reduce((a, b) => a + b, 0) / n;
  const med = v => v.length % 2 ? v[(v.length - 1) / 2] : (v[v.length / 2 - 1] + v[v.length / 2]) / 2;
  const count = new Map(); s.forEach(x => count.set(x, (count.get(x) || 0) + 1));
  const top = Math.max(...count.values()), mode = top > 1 ? [...count].filter(x => x[1] === top).map(x => x[0]) : [];
  const variance = s.reduce((a, x) => a + (x - mean) ** 2, 0) / n;
  return { s, n, mean, median: med(s), mode, variance, sd: Math.sqrt(variance), q1: med(s.slice(0, Math.floor(n / 2))), q3: med(s.slice(Math.ceil(n / 2))) };
}

pagina({
  id: "estatistica", group: G_EST, sym: "x̄",
  title: L("Estatística descritiva", "Descriptive statistics", "Estadística descriptiva"),
  sub: L("Média, mediana, moda e dispersão", "Mean, median, mode and spread", "Media, mediana, moda y dispersión"),
  lab(host) {
    const box = el(`<label>${L("Dados (separados por espaços)", "Data (separated by spaces)", "Datos (separados por espacios)")}<input class="wide" data-kb="dados" value="2 3 3 4 5 5 5 6 8 9"></label>`); host.appendChild(box);
    const g = el(`<div></div>`), info = el(`<div class="facts"></div>`); host.appendChild(g); host.appendChild(info);
    const draw = barras(g, L("Frequência de cada valor", "Frequency of each value", "Frecuencia de cada valor"));
    const update = () => {
      let r; try { r = resumo(lerDados(box.querySelector("input").value)); } catch (e) { info.textContent = e.message; return; }
      const lo = Math.floor(r.s[0]), hi = Math.ceil(r.s[r.n - 1]);
      if (hi - lo <= 60) { const fr = Array(hi - lo + 1).fill(0); r.s.forEach(x => fr[Math.round(x) - lo]++); draw(fr, lo); }
      facts(info, [[L("Média", "Mean", "Media"), `$${T(r.mean)}$`], [L("Mediana", "Median", "Mediana"), `$${T(r.median)}$`], [L("Moda", "Mode", "Moda"), r.mode.length ? r.mode.map(x => `$${T(x)}$`).join(" ") : L("não há", "none", "no hay")], [L("Amplitude", "Range", "Rango"), `$${T(r.s[r.n - 1] - r.s[0])}$`], [L("Desvio-padrão", "Standard deviation", "Desviación típica"), `$${T(r.sd)}$`]]);
    };
    box.querySelector("input").oninput = update; update();
  },
  example: {
    kb: "dados",
    fields: [["d", L("Dados", "Data", "Datos"), "12 15 11 18 15 14", "expr"]],
    rand: () => ({ d: Array.from({ length: rint(5, 9) }, () => rint(1, 20)).join(" ") }),
    make({ d }) {
      const r = resumo(lerDados(d));
      return { steps: [
        L("Ordenamos os dados:", "Sort the data:", "Ordenamos los datos:") + ` $${r.s.map(x => T(x)).join(",\\; ")}$ ($n=${r.n}$).`,
        L("Média:", "Mean:", "Media:") + R` $\bar{x}=\dfrac{\sum x_i}{n}=\dfrac{${T(r.mean * r.n)}}{${r.n}}=${T(r.mean)}$.`,
        L("Mediana (valor central):", "Median (middle value):", "Mediana (valor central):") + ` $${T(r.median)}$.`,
        L("Moda (mais frequente):", "Mode (most frequent):", "Moda (más frecuente):") + " " + (r.mode.length ? r.mode.map(x => `$${T(x)}$`).join(", ") : L("não há", "none", "no hay")) + ".",
        L("Quartis:", "Quartiles:", "Cuartiles:") + ` $Q_1=${T(r.q1)}$, $Q_3=${T(r.q3)}$.`,
        L("Variância:", "Variance:", "Varianza:") + R` $\sigma^2=\dfrac{\sum (x_i-\bar{x})^2}{n}=${T(r.variance)}$.`,
        L("Desvio-padrão:", "Standard deviation:", "Desviación típica:") + R` $\sigma=\sqrt{\sigma^2}=${T(r.sd)}$.`
      ] };
    }
  },
  quiz: [
    () => { const m = rint(5, 15), a = rint(1, 4), b = rint(1, 4), d = [m - a, m + a, m - b, m + b, m]; return QN(L(`Qual é a média de ${shuffle(d).join(", ")}?`, `What is the mean of ${shuffle(d).join(", ")}?`, `¿Cuál es la media de ${shuffle(d).join(", ")}?`), m, [m + 1, m * 5, m - 1], R`$\dfrac{${5 * m}}{5}=${m}$`); },
    () => { const d = Array.from({ length: 5 }, () => rint(1, 30)), s = d.slice().sort((x, y) => x - y); return QN(L(`Qual é a mediana de ${d.join(", ")}?`, `What is the median of ${d.join(", ")}?`, `¿Cuál es la mediana de ${d.join(", ")}?`), s[2], [d[2] === s[2] ? s[1] : d[2], s[3], s[4]], `$${s.join(",\\;")}$`); },
    () => { const m = rint(1, 9), d = shuffle([m, m, m, m + 1, m + 2, m + 3]); return QN(L(`Qual é a moda de ${d.join(", ")}?`, `What is the mode of ${d.join(", ")}?`, `¿Cuál es la moda de ${d.join(", ")}?`), m, [m + 1, m + 2, 3], L(`O ${m} aparece três vezes.`, `${m} appears three times.`, `El ${m} aparece tres veces.`)); },
    () => { const c = rint(2, 30); return QN(L(`Qual é o desvio-padrão de ${c}, ${c}, ${c}, ${c}?`, `What is the standard deviation of ${c}, ${c}, ${c}, ${c}?`, `¿Cuál es la desviación típica de ${c}, ${c}, ${c}, ${c}?`), 0, [c, 1, 4], L("Não há dispersão: todos os valores são iguais à média.", "There is no spread: every value equals the mean.", "No hay dispersión: todos los valores son iguales a la media.")); }
  ]
},
D(L("População, amostra e variável", "Population, sample and variable", "Población, muestra y variable"), L("A <strong>população</strong> é o conjunto em estudo; a <strong>amostra</strong> é a parte observada. Uma variável pode ser qualitativa ou quantitativa (discreta ou contínua).", "The <strong>population</strong> is the set under study; the <strong>sample</strong> is the observed part. A variable may be qualitative or quantitative (discrete or continuous).", "La <strong>población</strong> es el conjunto en estudio; la <strong>muestra</strong> es la parte observada. Una variable puede ser cualitativa o cuantitativa (discreta o continua).")) +
H(L("Medidas de localização", "Measures of location", "Medidas de posición"), L("Média:", "Mean:", "Media:") + R` $\bar{x}=\dfrac{1}{n}\sum_{i=1}^{n}x_i$`, L("Mediana: o valor central dos dados ordenados (média dos dois centrais se $n$ for par).", "Median: the middle value of the sorted data (mean of the two middle ones if $n$ is even).", "Mediana: el valor central de los datos ordenados (media de los dos centrales si $n$ es par)."), L("Moda: o valor mais frequente.", "Mode: the most frequent value.", "Moda: el valor más frecuente.")) +
H(L("Medidas de dispersão", "Measures of spread", "Medidas de dispersión"), L("Amplitude: máximo menos mínimo.", "Range: maximum minus minimum.", "Rango: máximo menos mínimo."), L("Variância e desvio-padrão medem o afastamento em relação à média.", "Variance and standard deviation measure how far values are from the mean.", "La varianza y la desviación típica miden la dispersión respecto a la media.")),
D(L("Variância populacional e amostral", "Population and sample variance", "Varianza poblacional y muestral"), R`$\sigma^2=\dfrac{1}{n}\sum(x_i-\bar{x})^2$, $\qquad s^2=\dfrac{1}{n-1}\sum(x_i-\bar{x})^2$`) +
H(L("Quartis e outliers", "Quartiles and outliers", "Cuartiles y valores atípicos"), L(R`$Q_1$, mediana e $Q_3$ dividem os dados em quatro partes. A amplitude interquartil é $Q_3-Q_1$.`, R`$Q_1$, the median and $Q_3$ split the data into four parts. The interquartile range is $Q_3-Q_1$.`, R`$Q_1$, la mediana y $Q_3$ dividen los datos en cuatro partes. El rango intercuartílico es $Q_3-Q_1$.`), L("A média é sensível a valores extremos; a mediana não.", "The mean is sensitive to extreme values; the median is not.", "La media es sensible a los valores extremos; la mediana no.")));

const SOMAS = Array.from({ length: 11 }, (_, i) => (6 - Math.abs(i - 5)) / 36);
pagina({
  id: "probabilidade", group: G_EST, sym: "P",
  title: L("Probabilidades", "Probability", "Probabilidad"),
  sub: L("Laplace, condicionada e Bayes", "Laplace, conditional and Bayes", "Laplace, condicionada y Bayes"),
  lab(host) {
    const fr = Array(11).fill(0); let total = 0;
    host.appendChild(el(`<p>${L("Lança dois dados muitas vezes. As barras são as frequências observadas da soma; os pontos são as probabilidades teóricas.", "Roll two dice many times. Bars are observed frequencies of the sum; dots are the theoretical probabilities.", "Lanza dos dados muchas veces. Las barras son las frecuencias observadas de la suma; los puntos, las probabilidades teóricas.")}</p>`));
    const row = el(`<div class="row"><button type="button" data-n="10">+10</button><button type="button" data-n="100">+100</button><button type="button" data-n="1000">+1000</button><button type="button" data-n="0">${L("Limpar", "Clear", "Borrar")}</button></div>`); host.appendChild(row);
    const g = el(`<div></div>`), info = el(`<div class="facts"></div>`); host.appendChild(g); host.appendChild(info);
    const draw = barras(g, L("Soma de dois dados", "Sum of two dice", "Suma de dos dados"));
    const update = () => { draw(fr.map(x => total ? x / total : 0), 2, SOMAS); facts(info, [[L("Lançamentos", "Rolls", "Lanzamientos"), `$${total}$`], [L("Soma 7 observada", "Observed sum 7", "Suma 7 observada"), `$${T(total ? fr[5] / total : 0)}$`], [L("Soma 7 teórica", "Theoretical sum 7", "Suma 7 teórica"), R`$\frac{1}{6}\approx ${T(1 / 6)}$`]]); };
    row.querySelectorAll("button").forEach(b => b.onclick = () => { const n = +b.dataset.n; if (!n) { fr.fill(0); total = 0; } for (let i = 0; i < n; i++) fr[rint(1, 6) + rint(1, 6) - 2]++; total += n; update(); });
    update();
  },
  example: {
    fields: [["p", L("Prevalência (%)", "Prevalence (%)", "Prevalencia (%)"), "1"], ["s", L("Sensibilidade (%)", "Sensitivity (%)", "Sensibilidad (%)"), "99"], ["e", L("Especificidade (%)", "Specificity (%)", "Especificidad (%)"), "95"]],
    rand: () => ({ p: String(pick([1, 2, 5, 10, 20])), s: String(rint(85, 99)), e: String(rint(85, 99)) }),
    make({ p, s, e }) {
      for (const v of [p, s, e]) if (v < 0 || v > 100) throw new Error(L("Usa valores entre 0 e 100.", "Use values from 0 to 100.", "Usa valores entre 0 y 100."));
      const a = p / 100 * s / 100, b = (1 - p / 100) * (1 - e / 100), t = a + b;
      if (!t) throw new Error(L("Com estes valores nenhum teste dá positivo.", "With these values no test is positive.", "Con estos valores ninguna prueba da positivo."));
      return { steps: [
        L("Exemplo do teorema de Bayes com um teste de rastreio inventado. $D$: tem a característica; $+$: o teste é positivo.", "Bayes' theorem with an invented screening test. $D$: has the trait; $+$: the test is positive.", "Teorema de Bayes con una prueba de cribado inventada. $D$: tiene la característica; $+$: la prueba es positiva."),
        L("Probabilidade total de um positivo:", "Total probability of a positive:", "Probabilidad total de un positivo:") + ` $P(+)=${T(p / 100, 4)}\\cdot ${T(s / 100)}+${T(1 - p / 100, 4)}\\cdot ${T(1 - e / 100)}=${T(t, 4)}$.`,
        L("Bayes:", "Bayes:", "Bayes:") + ` $P(D\\mid +)=\\dfrac{${T(a, 4)}}{${T(t, 4)}}=${T(a / t, 4)}$.`,
        L(`Ou seja, cerca de <strong>${fmt(100 * a / t, 1)} %</strong> dos positivos têm a característica.`, `So about <strong>${fmt(100 * a / t, 1)}%</strong> of positives have the trait.`, `Es decir, cerca del <strong>${fmt(100 * a / t, 1)} %</strong> de los positivos tienen la característica.`)
      ] };
    }
  },
  quiz: [
    () => { const r = rint(2, 8), b = rint(2, 8); return Q(L(`Um saco tem ${r} bolas vermelhas e ${b} azuis. Qual é a probabilidade de sair vermelha?`, `A bag has ${r} red and ${b} blue balls. What is the probability of drawing red?`, `Una bolsa tiene ${r} bolas rojas y ${b} azules. ¿Cuál es la probabilidad de sacar roja?`), R`$\frac{${r}}{${r + b}}$`, [R`$\frac{${r}}{${b}}$`, R`$\frac{${b}}{${r + b}}$`, R`$\frac{1}{${r + b}}$`, R`$\frac{1}{${r}}$`], L("Casos favoráveis sobre casos possíveis.", "Favourable over possible outcomes.", "Casos favorables entre casos posibles.")); },
    () => { const s = rint(3, 11), n = 6 - Math.abs(s - 7); return Q(L(`Ao lançar dois dados, qual é a probabilidade de a soma ser ${s}?`, `Rolling two dice, what is the probability that the sum is ${s}?`, `Al lanzar dos dados, ¿cuál es la probabilidad de que la suma sea ${s}?`), R`$\frac{${n}}{36}$`, [R`$\frac{1}{11}$`, R`$\frac{${n + 1}}{36}$`, R`$\frac{${n}}{12}$`, R`$\frac{${s}}{36}$`], L(`Há ${n} pares favoráveis em 36.`, `There are ${n} favourable pairs out of 36.`, `Hay ${n} pares favorables de 36.`)); },
    () => { const p = rint(1, 9) * 10; return QN(L(`Se $P(A)=${p / 100}$, quanto é $P(\\bar{A})$?`, `If $P(A)=${p / 100}$, what is $P(\\bar{A})$?`, `Si $P(A)=${p / 100}$, ¿cuánto es $P(\\bar{A})$?`), (100 - p) / 100, [p / 100, 1, 1 + p / 100], R`$P(\bar{A})=1-P(A)$`); },
    () => { const n = rint(2, 5); return Q(L(`Qual é a probabilidade de sair sempre cara em ${n} lançamentos de uma moeda equilibrada?`, `What is the probability of getting heads every time in ${n} tosses of a fair coin?`, `¿Cuál es la probabilidad de sacar cara siempre en ${n} lanzamientos de una moneda equilibrada?`), R`$\frac{1}{${2 ** n}}$`, [R`$\frac{1}{${2 * n}}$`, R`$\frac{${n}}{2}$`, R`$\frac{1}{${n}}$`, R`$\frac{1}{2}$`], L("Os lançamentos são independentes: multiplica-se.", "Tosses are independent: multiply.", "Los lanzamientos son independientes: se multiplica.")); }
  ]
},
D(L("Regra de Laplace", "Laplace's rule", "Regla de Laplace"), L("Numa experiência aleatória com resultados equiprováveis, a probabilidade de um acontecimento $A$ é:", "In a random experiment with equally likely outcomes, the probability of an event $A$ is:", "En un experimento aleatorio con resultados equiprobables, la probabilidad de un suceso $A$ es:") + R` $P(A)=\dfrac{\#A}{\#\Omega}$`) +
Pa(L(R`O <strong>espaço amostral</strong> $\Omega$ é o conjunto de todos os resultados possíveis.`, R`The <strong>sample space</strong> $\Omega$ is the set of all possible outcomes.`, R`El <strong>espacio muestral</strong> $\Omega$ es el conjunto de todos los resultados posibles.`)) +
H(L("Axiomas e consequências", "Axioms and consequences", "Axiomas y consecuencias"), R`$0\le P(A)\le 1$, $P(\Omega)=1$, $P(\varnothing)=0$`, R`$P(\bar{A})=1-P(A)$`, R`$P(A\cup B)=P(A)+P(B)-P(A\cap B)$`),
D(L("Probabilidade condicionada", "Conditional probability", "Probabilidad condicionada"), R`$P(A\mid B)=\dfrac{P(A\cap B)}{P(B)}$, $P(B)\gt0$`) +
D(L("Independência", "Independence", "Independencia"), L("$A$ e $B$ são independentes se e só se", "$A$ and $B$ are independent if and only if", "$A$ y $B$ son independientes si y solo si") + R` $P(A\cap B)=P(A)\,P(B)$.`) +
D(L("Probabilidade total e Bayes", "Total probability and Bayes", "Probabilidad total y Bayes"), R`$P(B)=P(B\mid A)P(A)+P(B\mid\bar{A})P(\bar{A})$`, R`$P(A\mid B)=\dfrac{P(B\mid A)\,P(A)}{P(B)}$`));

const binom = (n, p) => Array.from({ length: n + 1 }, (_, k) => comb(n, k) * p ** k * (1 - p) ** (n - k));
pagina({
  id: "distribuicoes", group: G_EST, sym: "B(n,p)",
  title: L("Distribuição binomial e normal", "Binomial and normal distributions", "Distribución binomial y normal"),
  sub: L("Variáveis aleatórias", "Random variables", "Variables aleatorias"),
  lab(host) {
    painel(host, [["n", "n", 1, 40, 1, 10], ["p", "p", 0, 1, .05, .5]], ({ n, p }, draw) => {
      draw(binom(n, p), 0);
      return { eq: R`X\sim B(${n};\,${T(p, 2)})`, facts: [[L("Valor médio", "Expected value", "Valor esperado"), `$np=${T(n * p)}$`], [L("Desvio-padrão", "Standard deviation", "Desviación típica"), R`$\sqrt{np(1-p)}=${T(Math.sqrt(n * p * (1 - p)))}$`]] };
    }, g => barras(g, L("Probabilidade de cada número de sucessos", "Probability of each number of successes", "Probabilidad de cada número de éxitos")));
  },
  example: {
    fields: [["n", "n", "10"], ["p", "p", "0,5"], ["k", "k", "3"]].map(x => [x[0], x[1], num(x[2])]),
    rand: () => { const n = rint(5, 15); return { n: String(n), p: num(pick(["0,2", "0,3", "0,5", "0,7"])), k: String(rint(0, n)) }; },
    make({ n, p, k }) {
      inteiro(n, 1, 40, "n"); inteiro(k, 0, n, "k");
      if (p < 0 || p > 1) throw new Error(L("p tem de estar entre 0 e 1.", "p must be between 0 and 1.", "p debe estar entre 0 y 1."));
      const d = binom(n, p), ate = d.slice(0, k + 1).reduce((a, b) => a + b, 0);
      return { steps: [
        L("Fórmula:", "Formula:", "Fórmula:") + R` $P(X=k)=\dbinom{n}{k}p^k(1-p)^{n-k}$.`,
        `$P(X=${k})=${comb(n, k)}\\cdot ${T(p)}^{${k}}\\cdot ${T(1 - p)}^{${n - k}}=${T(d[k], 5)}$.`,
        L("Probabilidade acumulada:", "Cumulative probability:", "Probabilidad acumulada:") + ` $P(X\\le ${k})=${T(ate, 5)}$.`,
        L("Valor médio e variância:", "Mean and variance:", "Media y varianza:") + ` $\\mu=${T(n * p)}$, $\\sigma^2=${T(n * p * (1 - p))}$.`
      ] };
    }
  },
  quiz: [
    () => { const n = rint(2, 10) * 10, p = pick([.2, .5, .1]); return QN(L(`Qual é o valor médio de $X\\sim B(${n};\\,${T(p)})$?`, `What is the mean of $X\\sim B(${n};\\,${T(p)})$?`, `¿Cuál es la media de $X\\sim B(${n};\\,${T(p)})$?`), Math.round(n * p), [n, Math.round(n * p * (1 - p)), Math.round(n / p)], `$\\mu=np=${Math.round(n * p)}$`); },
    () => Q(L("Numa distribuição normal, que percentagem dos valores está aproximadamente a menos de um desvio-padrão da média?", "In a normal distribution, roughly what percentage of values lies within one standard deviation of the mean?", "En una distribución normal, ¿qué porcentaje aproximado de valores está a menos de una desviación típica de la media?"), "68 %", ["50 %", "95 %", "99,7 %".replace(",", DEC)], L("Regra 68–95–99,7.", "The 68–95–99.7 rule.", "Regla 68–95–99,7.")),
    () => { const n = rint(3, 6); return Q(L(`Em ${n} lançamentos de uma moeda, qual é a probabilidade de exatamente uma cara?`, `In ${n} coin tosses, what is the probability of exactly one head?`, `En ${n} lanzamientos de una moneda, ¿cuál es la probabilidad de exactamente una cara?`), R`$\frac{${n}}{${2 ** n}}$`, [R`$\frac{1}{${2 ** n}}$`, R`$\frac{1}{${n}}$`, R`$\frac{${n}}{${2 * n}}$`, R`$\frac{1}{2}$`], R`$\dbinom{${n}}{1}\left(\tfrac12\right)^{${n}}$`); },
    () => { const m = rint(10, 100), s = rint(2, 9), z = pick([-2, -1, 1, 2, 3]); return QN(L(`Com média ${m} e desvio-padrão ${s}, qual é o valor reduzido $z$ de ${m + z * s}?`, `With mean ${m} and standard deviation ${s}, what is the z-score of ${m + z * s}?`, `Con media ${m} y desviación típica ${s}, ¿cuál es el valor tipificado $z$ de ${m + z * s}?`), z, [z * s, -z, z + 1], R`$z=\dfrac{x-\mu}{\sigma}=${z}$`); }
  ]
},
D(L("Variável aleatória", "Random variable", "Variable aleatoria"), L("Uma variável aleatória associa um número a cada resultado de uma experiência. O <strong>valor médio</strong> é:", "A random variable assigns a number to each outcome of an experiment. The <strong>expected value</strong> is:", "Una variable aleatoria asigna un número a cada resultado de un experimento. El <strong>valor esperado</strong> es:") + R` $\mu=\sum x_i\,p_i$`) +
D(L("Distribuição binomial", "Binomial distribution", "Distribución binomial"), L("Número de sucessos em $n$ repetições independentes, cada uma com probabilidade $p$ de sucesso:", "Number of successes in $n$ independent trials, each with success probability $p$:", "Número de éxitos en $n$ repeticiones independientes, cada una con probabilidad de éxito $p$:") + R` $P(X=k)=\dbinom{n}{k}p^k(1-p)^{n-k}$`, R`$\mu=np$, $\sigma^2=np(1-p)$`),
D(L("Distribuição normal", "Normal distribution", "Distribución normal"), R`$X\sim N(\mu,\sigma)$, $f(x)=\dfrac{1}{\sigma\sqrt{2\pi}}e^{-\frac12\left(\frac{x-\mu}{\sigma}\right)^2}$`) +
H(L("Propriedades", "Properties", "Propiedades"), L("Curva em sino, simétrica em torno de $\\mu$.", "Bell-shaped curve, symmetric about $\\mu$.", "Curva en forma de campana, simétrica respecto a $\\mu$."), L("Cerca de 68 %, 95 % e 99,7 % dos valores estão a menos de 1, 2 e 3 desvios-padrão da média.", "About 68%, 95% and 99.7% of values lie within 1, 2 and 3 standard deviations of the mean.", "Cerca del 68 %, 95 % y 99,7 % de los valores están a menos de 1, 2 y 3 desviaciones típicas de la media."), L(R`Valor reduzido: $z=\dfrac{x-\mu}{\sigma}$.`, R`Z-score: $z=\dfrac{x-\mu}{\sigma}$.`, R`Valor tipificado: $z=\dfrac{x-\mu}{\sigma}$.`)));
