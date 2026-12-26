"use strict";
/* Cada tema: intro (Perceber), lab (Explorar), example (Exemplo), quiz (Teste). */
const TOPICS = [];
const tema = t => TOPICS.push(t);

/* laboratório comum: controlos + gráfico + propriedades */
function fnLab(host, ctrls, make, plotOpt) {
  const eq = el(`<div class="formula" aria-live="polite"></div>`); host.appendChild(eq);
  let plot, info, vals;
  const update = () => {
    const r = make(vals);
    eq.innerHTML = `$${r.eq}$`; tex(eq);
    plot.set({ fns: r.fns, points: r.points, under: r.under, over: r.over });
    facts(info, r.facts);
  };
  vals = sliders(host, ctrls, () => update());
  const g = el(`<div></div>`); host.appendChild(g);
  info = el(`<div class="facts"></div>`); host.appendChild(info);
  plot = new Plot(g, plotOpt);
  update();
}
const pt = (x, y, label) => ({ x, y, label: label ?? `(${fmt(x, 2)}; ${fmt(y, 2)})` });
const dashed = f => ({ f, color: "--muted", dash: [6, 5], width: 1.6 });
const vline = (x) => api => { api.ctx.setLineDash([6, 5]); api.line(api.X(x), 0, api.X(x), api.h, css("--muted"), 1.6); api.ctx.setLineDash([]); };

/* ===== O que é uma função ===== */
tema({
  id: "funcao", group: "Funções", title: "O que é uma função", sub: "Entrada, regra, saída", thumb: x => .6 * x + Math.sin(x),
  intro: String.raw`<p class="idea">Pensa numa máquina de venda automática: carregas num botão (entrada) e sai <strong>um</strong> produto (saída). O mesmo botão nunca pode dar duas coisas diferentes.</p>
<p>Uma <strong>função</strong> é uma regra que faz corresponder a cada valor de entrada $x$ <strong>exatamente um</strong> valor de saída $f(x)$.</p>
<div class="formula">$f(x)=2x+1\qquad f(3)=2\cdot 3+1=7$</div>
<ul><li><strong>Domínio</strong>: os valores de $x$ que podes usar.</li><li><strong>Contradomínio</strong>: os valores que realmente saem.</li><li><strong>Zeros</strong>: os $x$ onde $f(x)=0$ (onde o gráfico toca o eixo horizontal).</li><li><strong>Gráfico</strong>: todos os pontos $(x;\,f(x))$.</li><li><strong>Teste da reta vertical</strong>: se uma reta vertical corta o desenho em dois pontos, não é uma função.</li></ul>`,
  lab(host) {
    const rules = { "f(x) = 2x + 1": x => 2 * x + 1, "f(x) = x²": x => x * x, "f(x) = |x|": Math.abs, "f(x) = √x": Math.sqrt };
    const names = Object.keys(rules);
    fnLab(host, [["r", "Regra da máquina (1 a 4)", 1, 4, 1, 1], ["x", "Entrada x", -5, 5, .5, 2]], v => {
      const name = names[v.r - 1], f = rules[name], y = f(v.x);
      return { eq: `\\text{entrada } ${T(v.x)} \\;\\longrightarrow\\; \\boxed{${["f(x)=2x+1", "f(x)=x^2", "f(x)=|x|", "f(x)=\\sqrt{x}"][v.r - 1]}} \\;\\longrightarrow\\; ${isNaN(y) ? "\\text{não existe}" : T(y)}`,
        fns: [{ f }], points: [pt(v.x, y)], facts: [["Regra", name], ["Domínio", v.r === 4 ? "$x\\ge 0$" : "todos os reais"], ["Contradomínio", v.r === 1 ? "todos os reais" : "$y\\ge 0$"]] };
    });
  },
  example: {
    fields: [["f", "Regra f(x)", "x^2 - 3x + 1", "expr"], ["x", "Valor de x", "4"]],
    rand: () => ({ f: pick(["2x+5", "x^2-4", "3x^2-2x", "|x-3|+1", "10/(x+1)"]), x: String(rint(1, 6)) }),
    make({ f, x }) {
      const g = compile(f), y = g(x);
      return { steps: [`Regra: <code>f(x) = ${f.replace(/</g, "")}</code>.`, `Substituímos cada $x$ por $${P(x)}$.`, isFinite(y) ? `Calculamos: $f(${T(x)}) = ${T(y)}$.` : `Para $x=${T(x)}$ a regra não dá um número real, logo ${fmt(x)} não pertence ao domínio.`, isFinite(y) ? `No gráfico é o ponto $(${T(x)};\\,${T(y)})$.` : `No gráfico não há nenhum ponto nessa vertical.`], fns: [{ f: g }], points: isFinite(y) ? [pt(x, y)] : [] };
    }
  },
  quiz: [
    () => { const a = rnz(-5, 5), b = rnz(-6, 6), x = rint(-4, 4); return QN(`Se $f(x)=${poly([a, b])}$, quanto é $f(${x})$?`, a * x + b, [a + x + b, a * x - b, -a * x + b], `$f(${x})=${a}\\cdot ${P(x)} ${S(b)} = ${a * x + b}$`); },
    () => Q("Qual destes conjuntos de pontos <strong>não</strong> pode ser o gráfico de uma função?", "$(1;2),\\ (1;5),\\ (3;4)$", ["$(1;2),\\ (2;2),\\ (3;2)$", "$(0;0),\\ (1;1),\\ (2;4)$", "$(-1;3),\\ (1;3),\\ (5;0)$"], "A entrada 1 teria duas saídas diferentes (2 e 5)."),
    () => { const a = rnz(-7, 7); return Q(`Qual é o domínio de $f(x)=\\dfrac{1}{x ${S(-a)}}$?`, `$x \\neq ${a}$`, [`$x \\neq ${-a}$`, `$x \\gt ${a}$`, "todos os reais"], `Não se pode dividir por zero, e o denominador é zero quando $x=${a}$.`); },
    () => { const a = rnz(-4, 4), k = rint(1, 6); return QN(`Qual é o zero da função $f(x)=${poly([a, -a * k])}$?`, k, [-k, a * k, -a * k], `$${poly([a, -a * k])}=0 \\Rightarrow x=${k}$`); }
  ]
});

/* ===== 1.º grau ===== */
tema({
  id: "grau1", group: "Funções", title: "Função do 1.º grau", sub: "A reta", thumb: x => .8 * x + 1,
  intro: String.raw`<p class="idea">Um táxi cobra 3 € à entrada e 2 € por quilómetro. Cada quilómetro soma sempre o mesmo. Crescimento constante desenha uma <strong>reta</strong>.</p>
<div class="formula">$f(x)=ax+b$</div>
<ul><li>$a$ é o <strong>declive</strong>: quanto sobe (ou desce) $y$ quando $x$ aumenta 1.</li><li>$b$ é a <strong>ordenada na origem</strong>: o valor de partida, onde a reta corta o eixo $y$.</li><li>$a\gt 0$: crescente. $a\lt 0$: decrescente. $a=0$: constante.</li><li>Zero (quando $a\neq0$): $x=-\dfrac{b}{a}$.</li><li>Declive a partir de dois pontos: $a=\dfrac{y_2-y_1}{x_2-x_1}$.</li></ul>`,
  lab(host) {
    fnLab(host, [["a", "a (declive)", -5, 5, .5, 2], ["b", "b (valor inicial)", -6, 6, .5, 1]], ({ a, b }) => ({
      eq: `f(x)=${poly([a, b])}`, fns: [{ f: x => a * x + b }],
      points: [pt(0, b), ...(a ? [pt(-b / a, 0)] : [])],
      under: api => { if (!a) return; api.ctx.setLineDash([4, 4]); api.line(api.X(1), api.Y(a + b), api.X(1), api.Y(b), css("--blue"), 2); api.line(api.X(0), api.Y(b), api.X(1), api.Y(b), css("--blue"), 2); api.ctx.setLineDash([]); },
      facts: [["Monotonia", a > 0 ? "crescente" : a < 0 ? "decrescente" : "constante"], ["Zero", a ? `$x=${T(-b / a)}$` : b ? "não tem" : "todos os $x$"], ["Corta o eixo y em", `$${T(b)}$`], ["Por cada +1 em x", `y ${a >= 0 ? "soma" : "perde"} ${fmt(Math.abs(a))}`]]
    }));
  },
  example: {
    fields: [["a", "a", "2"], ["b", "b", "-6"]],
    rand: () => ({ a: String(rnz(-5, 5)), b: String(rint(-9, 9)) }),
    make({ a, b }) {
      if (!a) return { steps: [`Com $a=0$ temos $f(x)=${T(b)}$: uma reta horizontal (função constante).`], fns: [{ f: () => b }] };
      return { steps: [`Função: $f(x)=${poly([a, b])}$, com $a=${T(a)}$ e $b=${T(b)}$.`, `Como $a ${a > 0 ? "\\gt" : "\\lt"} 0$, a função é <strong>${a > 0 ? "crescente" : "decrescente"}</strong>.`, `Corta o eixo $y$: $f(0)=${T(b)}$.`, `Zero: $${poly([a, b])}=0 \\iff x=${T(-b / a)}$.`, `Outro ponto para desenhar: $f(1)=${T(a + b)}$. Une os pontos com uma reta.`], fns: [{ f: x => a * x + b }], points: [pt(0, b), pt(-b / a, 0)] };
    }
  },
  quiz: [
    () => { const a = rnz(-4, 4), b = rint(-5, 5); return Q("Que função está no gráfico?", `$f(x)=${poly([a, b])}$`, [`$f(x)=${poly([-a, b])}$`, `$f(x)=${poly([a, -b || 2])}$`, `$f(x)=${poly([b || 1, a])}$`, `$f(x)=${poly([a, b + 2])}$`], `Corta o eixo $y$ em $${b}$ e, ao avançar 1, ${a > 0 ? "sobe" : "desce"} ${Math.abs(a)}.`, { fns: [{ f: x => a * x + b }], span: 16 }); },
    () => { const x1 = rint(-3, 2), dx = rint(1, 3), a = rnz(-4, 4), y1 = rint(-4, 4); return QN(`Qual é o declive da reta que passa em $(${x1};${y1})$ e $(${x1 + dx};${y1 + a * dx})$?`, a, [-a, a * dx, a + 1], `$a=\\dfrac{${y1 + a * dx}-${P(y1)}}{${x1 + dx}-${P(x1)}}=${a}$`); },
    () => { const f = rint(2, 6), k = rint(1, 4), x = rint(3, 12); return QN(`Um táxi cobra ${f} € fixos e ${k} € por km. Quanto custam ${x} km (em euros)?`, f + k * x, [f * x + k, k * x, (f + k) * x], `$C(x)=${k}x+${f}$, logo $C(${x})=${f + k * x}$.`); },
    () => { const a = rnz(-5, 5), z = rnz(-5, 5); return QN(`Qual é o zero de $f(x)=${poly([a, -a * z])}$?`, z, [-z, -a * z, a * z], `$x=-\\dfrac{b}{a}=${z}$`); }
  ]
});

/* ===== 2.º grau ===== */
tema({
  id: "grau2", group: "Funções", title: "Função do 2.º grau", sub: "A parábola", thumb: x => .35 * x * x - 2,
  intro: String.raw`<p class="idea">Atira uma bola ao ar: sobe, abranda, para no ponto mais alto e desce. Esse caminho é uma <strong>parábola</strong>.</p>
<div class="formula">$f(x)=ax^2+bx+c\qquad (a\neq 0)$</div>
<ul><li>$a\gt 0$: abre para cima (sorri). $a\lt 0$: abre para baixo. Quanto maior $|a|$, mais apertada.</li><li>$c$ é onde corta o eixo $y$.</li><li>O <strong>vértice</strong> é o ponto mais baixo ou mais alto: $x_v=-\dfrac{b}{2a}$, $y_v=f(x_v)$.</li><li>O sinal do <strong>discriminante</strong> $\Delta=b^2-4ac$ diz quantos zeros há: $\Delta\gt0$ dois, $\Delta=0$ um, $\Delta\lt0$ nenhum (real).</li></ul>
<div class="formula">Fórmula resolvente: $x=\dfrac{-b\pm\sqrt{b^2-4ac}}{2a}$</div>`,
  lab(host) {
    fnLab(host, [["a", "a", -3, 3, .25, 1], ["b", "b", -8, 8, .5, -2], ["c", "c", -8, 8, .5, -3]], ({ a, b, c }) => {
      const f = x => a * x * x + b * x + c, D = b * b - 4 * a * c;
      if (!a) return { eq: `f(x)=${poly([b, c])}`, fns: [{ f }], facts: [["Atenção", "Com a = 0 já não é do 2.º grau: é uma reta."]] };
      const xv = -b / (2 * a), yv = f(xv), r = D < 0 ? [] : [...new Set([(-b - Math.sqrt(D)) / (2 * a), (-b + Math.sqrt(D)) / (2 * a)])].sort((p, q) => p - q);
      return { eq: `f(x)=${poly([a, b, c])}`, fns: [{ f }], points: [{ x: xv, y: yv, label: "vértice", color: "--blue" }, ...r.map(x => ({ x, y: 0, color: "--green" }))], under: vline(xv),
        facts: [["Δ", `$${T(D)}$`], ["Zeros", r.length ? r.map(x => `$${T(x)}$`).join(" e ") : "não há zeros reais"], ["Vértice", `$(${T(xv)};\\,${T(yv)})$`], ["Contradomínio", a > 0 ? `$[${T(yv)};\\,+\\infty[$` : `$]-\\infty;\\,${T(yv)}]$`]] };
    });
  },
  example: {
    fields: [["a", "a", "1"], ["b", "b", "-5"], ["c", "c", "6"]],
    rand: () => { const r = rint(-5, 5), s = rint(-5, 5), a = pick([1, 1, -1, 2]); return { a: String(a), b: String(-a * (r + s)), c: String(a * r * s) }; },
    make({ a, b, c }) {
      if (!a) throw new Error("Numa função do 2.º grau, a não pode ser 0.");
      const D = b * b - 4 * a * c, f = x => a * x * x + b * x + c, xv = -b / (2 * a);
      const steps = [`Função: $f(x)=${poly([a, b, c])}$. A parábola abre para <strong>${a > 0 ? "cima" : "baixo"}</strong>.`, `Discriminante: $\\Delta=${P(b)}^2-4\\cdot${P(a)}\\cdot${P(c)}=${T(D)}$.`];
      const points = [{ x: xv, y: f(xv), label: "vértice" }];
      if (D < 0) steps.push(`Como $\\Delta\\lt0$, não há zeros reais (há dois zeros complexos: $${T(xv)}\\pm ${T(Math.sqrt(-D) / (2 * Math.abs(a)))}\\,i$).`);
      else { const x1 = (-b - Math.sqrt(D)) / (2 * a), x2 = (-b + Math.sqrt(D)) / (2 * a); steps.push(`Fórmula resolvente: $x=\\dfrac{${T(-b)}\\pm\\sqrt{${T(D)}}}{${T(2 * a)}}$, logo $x_1=${T(x1)}$ e $x_2=${T(x2)}$.`); points.push(pt(x1, 0), pt(x2, 0)); }
      steps.push(`Vértice: $x_v=-\\dfrac{b}{2a}=${T(xv)}$ e $y_v=f(x_v)=${T(f(xv))}$.`, `Corta o eixo $y$ em $(0;\\,${T(c)})$.`);
      return { steps, fns: [{ f }], points };
    }
  },
  quiz: [
    () => { const r = rint(-5, 2), s = r + rint(1, 5); return Q(`Quais são os zeros de $f(x)=${poly([1, -(r + s), r * s])}$?`, `$${r}$ e $${s}$`, [`$${-r}$ e $${-s}$`, `$${r}$ e $${-s}$`, `$${r + 1}$ e $${s + 1}$`], `Fatorizando: $(x ${S(-r)})(x ${S(-s)})=0$.`); },
    () => { const h = rnz(-4, 4), k = rint(-5, 5), a = pick([1, -1, 2]); return Q(`Qual é o vértice de $f(x)=${poly([a, -2 * a * h, a * h * h + k])}$?`, `$(${h};\\,${k})$`, [`$(${-h};\\,${k})$`, `$(${h};\\,${a * h * h + k})$`, `$(${k};\\,${h})$`], `$x_v=-\\dfrac{b}{2a}=${h}$ e $f(${h})=${k}$.`); },
    () => { const a = rnz(-3, 3), b = rint(-6, 6), c = rint(-6, 6), D = b * b - 4 * a * c; return Q(`Quantos zeros reais tem $f(x)=${poly([a, b, c])}$?`, D > 0 ? "Dois" : D === 0 ? "Um" : "Nenhum", ["Dois", "Um", "Nenhum", "Três"], `$\\Delta=${D}$.`); },
    () => { const a = pick([1, -1]), h = rint(-3, 3), k = rint(-3, 3), f = x => a * (x - h) ** 2 + k, F = (A, H, K) => `$f(x)=${poly([A, -2 * A * H, A * H * H + K])}$`; return Q("Que função está no gráfico?", F(a, h, k), [F(-a, h, k), F(a, h + 2, k), F(a, h, k + 2)], `O vértice é $(${h};${k})$ e abre para ${a > 0 ? "cima" : "baixo"}.`, { fns: [{ f }], span: 16 }); }
  ]
});

/* ===== 3.º grau ===== */
tema({
  id: "grau3", group: "Funções", title: "Função do 3.º grau", sub: "A curva em S", thumb: x => .12 * x * x * x - x,
  intro: String.raw`<p class="idea">O volume de um cubo de aresta $x$ é $x^3$: ao duplicar a aresta, o volume fica <strong>8 vezes</strong> maior. As cúbicas crescem depressa e podem ter uma “subida, descida, subida”.</p>
<div class="formula">$f(x)=ax^3+bx^2+cx+d\qquad(a\neq0)$</div>
<ul><li>Os extremos vão para lados opostos: se $a\gt0$, vem de baixo e sai por cima.</li><li>Tem sempre <strong>pelo menos um zero</strong> real e no máximo três.</li><li>Pode ter um máximo e um mínimo locais, ou nenhum.</li><li>Tem sempre um <strong>ponto de inflexão</strong>, onde a curva muda o sentido da curvatura: $x=-\dfrac{b}{3a}$.</li></ul>`,
  lab(host) {
    fnLab(host, [["a", "a", -2, 2, .25, .5], ["b", "b", -5, 5, .5, 0], ["c", "c", -8, 8, .5, -3], ["d", "d", -6, 6, .5, 0]], ({ a, b, c, d }) => {
      const f = x => ((a * x + b) * x + c) * x + d;
      if (!a) return { eq: `f(x)=${poly([b, c, d])}`, fns: [{ f }], facts: [["Atenção", "Com a = 0 já não é do 3.º grau."]] };
      const disc = 4 * b * b - 12 * a * c, xi = -b / (3 * a);
      const ext = disc > 1e-9 ? [(-2 * b - Math.sqrt(disc)) / (6 * a), (-2 * b + Math.sqrt(disc)) / (6 * a)] : [];
      return { eq: `f(x)=${poly([a, b, c, d])}`, fns: [{ f }], points: [{ x: xi, y: f(xi), label: "inflexão" }, ...ext.map(x => ({ x, y: f(x), color: "--green" }))],
        facts: [["Extremos locais (verde)", ext.length ? ext.sort((p, q) => p - q).map(x => `$(${T(x, 2)};${T(f(x), 2)})$`).join(" ") : "não tem"], ["Inflexão", `$(${T(xi, 2)};\\,${T(f(xi), 2)})$`], ["Quando x cresce muito", a > 0 ? "$f(x)\\to+\\infty$" : "$f(x)\\to-\\infty$"]] };
    });
  },
  example: {
    fields: [["r", "1.º zero", "-2"], ["s", "2.º zero", "1"], ["t", "3.º zero", "3"]],
    rand: () => ({ r: String(rint(-4, -1)), s: String(rint(0, 2)), t: String(rint(3, 4)) }),
    make({ r, s, t }) {
      const b = -(r + s + t), c = r * s + r * t + s * t, d = -r * s * t, f = x => (x - r) * (x - s) * (x - t);
      return { steps: [`Construímos uma cúbica a partir dos zeros: $f(x)=(x ${S(-r)})(x ${S(-s)})(x ${S(-t)})$.`, `Um produto é zero quando um dos fatores é zero, logo os zeros são $${T(r)}$, $${T(s)}$ e $${T(t)}$.`, `Desenvolvendo: $f(x)=${poly([1, b, c, d])}$.`, `Corta o eixo $y$ em $f(0)=${T(d)}$.`, `Como o coeficiente de $x^3$ é positivo, vem de $-\\infty$ e vai para $+\\infty$.`], fns: [{ f }], points: [pt(r, 0), pt(s, 0), pt(t, 0)] };
    }
  },
  quiz: [
    () => { const r = rnz(-4, 4), s = rnz(-4, 4), t = rnz(-4, 4); return Q(`Qual destes é um zero de $f(x)=(x ${S(-r)})(x ${S(-s)})(x ${S(-t)})$?`, `$${r}$`, [-r, -s, -t, r + 7, r - 7, r + 9].filter(v => ![r, s, t].includes(v)).map(v => `$${v}$`), "Cada fator anula-se no valor com o sinal contrário ao que aparece."); },
    () => Q("Quantos zeros reais tem, no mínimo, uma função do 3.º grau?", "1", ["0", "2", "3"], "Os extremos vão para lados opostos, por isso a curva tem de atravessar o eixo."),
    () => { const a = rnz(-4, 4); return Q(`Para $f(x)=${poly([a, 2, -1, 1])}$, o que acontece quando $x\\to+\\infty$?`, a > 0 ? "$f(x)\\to+\\infty$" : "$f(x)\\to-\\infty$", ["$f(x)\\to+\\infty$", "$f(x)\\to-\\infty$", "$f(x)\\to 0$", "$f(x)\\to 1$"], "Para valores grandes manda o termo de maior grau."); },
    () => { const a = pick([1, -1]), F = A => `$f(x)=${poly([A, 0, -4 * A, 0])}$`; return Q("Que função está no gráfico?", F(a), [F(-a), `$f(x)=${poly([a, 0, 4 * a, 0])}$`, `$f(x)=${poly([a, -4 * a, 0])}$`], "Os zeros são −2, 0 e 2, e o sinal de $a$ vê-se no extremo direito.", { fns: [{ f: x => a * (x ** 3 - 4 * x) }], span: 12 }); }
  ]
});

/* ===== Módulo ===== */
tema({
  id: "modulo", group: "Funções", title: "Função módulo (modular)", sub: "Distância sem sinal", thumb: x => Math.abs(x) - 2,
  intro: String.raw`<p class="idea">O módulo é uma <strong>distância</strong>. Estar 3 passos à esquerda ou 3 à direita é estar à distância 3. Uma distância nunca é negativa.</p>
<div class="formula">$|x|=\begin{cases}x, & x\ge0\\ -x, & x\lt0\end{cases}$</div>
<p>A forma geral move e estica o “V”:</p><div class="formula">$f(x)=a\,|x-h|+k$</div>
<ul><li>O vértice (o bico do V) está em $(h;k)$.</li><li>$a$ controla a abertura; se $a\lt0$ o V fica de pernas para o ar.</li><li>$|x-h|=d$ significa “$x$ está à distância $d$ de $h$”: $x=h\pm d$.</li><li>Aplicar módulo a uma função dobra para cima tudo o que estava abaixo do eixo.</li></ul>`,
  lab(host) {
    fnLab(host, [["a", "a", -3, 3, .5, 1], ["h", "h (move na horizontal)", -5, 5, .5, 1], ["k", "k (move na vertical)", -5, 5, .5, -2]], ({ a, h, k }) => {
      const f = x => a * Math.abs(x - h) + k, z = a && -k / a > 0 ? [h + k / a, h - k / a].sort((p, q) => p - q) : a && k === 0 ? [h] : [];
      return { eq: `f(x)=${a === 1 ? "" : a === -1 ? "-" : T(a)}|x${h ? " " + S(-h) : ""}|${k ? " " + S(k) : ""}`, fns: [{ f }, dashed(Math.abs)], points: [{ x: h, y: k, label: "vértice" }, ...z.map(x => ({ x, y: 0, color: "--green" }))],
        facts: [["Vértice", `$(${T(h)};${T(k)})$`], ["Zeros", !a ? (k ? "não tem" : "todos") : z.length ? z.map(x => `$${T(x)}$`).join(" e ") : "não tem"], ["Contradomínio", a > 0 ? `$y\\ge ${T(k)}$` : a < 0 ? `$y\\le ${T(k)}$` : `$y=${T(k)}$`], ["Tracejado", "$|x|$, para comparar"]] };
    });
  },
  example: {
    fields: [["a", "a", "1"], ["b", "b", "-3"], ["c", "c (lado direito)", "5"]],
    rand: () => ({ a: String(pick([1, 2, 3])), b: String(rnz(-7, 7)), c: String(rint(1, 9)) }),
    make({ a, b, c }) {
      if (!a) throw new Error("O coeficiente a não pode ser 0.");
      const f = x => Math.abs(a * x + b), steps = [`Vamos resolver a equação $|${poly([a, b])}|=${T(c)}$.`];
      const points = [];
      if (c < 0) steps.push("Um módulo nunca é negativo, por isso a equação <strong>não tem solução</strong>.");
      else { const x1 = (c - b) / a, x2 = (-c - b) / a; steps.push(`Há dois casos: $${poly([a, b])}=${T(c)}$ ou $${poly([a, b])}=${T(-c)}$.`, `1.º caso: $x=${T(x1)}$.`, `2.º caso: $x=${T(x2)}$.`, c ? "No gráfico, são os pontos onde o V cruza a reta horizontal." : "Aqui os dois casos coincidem."); points.push(pt(x1, c), pt(x2, c)); }
      return { steps, fns: [{ f }, dashed(() => c)], points };
    }
  },
  quiz: [
    () => { const x = rint(2, 9), y = rint(1, 9); return QN(`Quanto é $|-${x}| - |${y}|$?`, x - y, [-x - y, x + y, y - x], `$|-${x}|=${x}$ e $|${y}|=${y}$.`); },
    () => { const h = rnz(-5, 5), d = rint(1, 5); return Q(`Resolve $|x ${S(-h)}|=${d}$.`, `$x=${h - d}$ ou $x=${h + d}$`, [`$x=${-h - d}$ ou $x=${-h + d}$`, `$x=${h + d}$`, `$x=${-d}$ ou $x=${d}$`], `São os pontos à distância ${d} de ${h}.`); },
    () => { const h = rnz(-4, 4), k = rnz(-4, 4); return Q(`Onde está o vértice de $f(x)=|x ${S(-h)}| ${S(k)}$?`, `$(${h};${k})$`, [`$(${-h};${k})$`, `$(${h};${-k})$`, `$(${k};${h})$`], "O que está dentro do módulo anula-se em $h$; o que está fora é $k$."); },
    () => { const h = rint(-3, 3), k = rint(-3, 3), a = pick([1, -1, 2]); const F = (A, H, K) => `$f(x)=${A === 1 ? "" : A === -1 ? "-" : A}|x${H ? " " + S(-H) : ""}|${K ? " " + S(K) : ""}$`; return Q("Que função está no gráfico?", F(a, h, k), [F(-a, h, k), F(a, h + 2, k), F(a, h, k + 2), F(a, h - 2, k)], `Vértice em $(${h};${k})$.`, { fns: [{ f: x => a * Math.abs(x - h) + k }], span: 16 }); }
  ]
});

/* ===== Exponencial ===== */
tema({
  id: "exponencial", group: "Funções", title: "Função exponencial", sub: "Multiplicar repetidamente", thumb: x => Math.pow(1.7, x) - 2,
  intro: String.raw`<p class="idea">Uma bactéria divide-se em duas a cada hora: 1, 2, 4, 8, 16… Na reta somas sempre o mesmo. Na exponencial <strong>multiplicas</strong> sempre pelo mesmo.</p>
<div class="formula">$f(x)=a\cdot b^{x}\qquad (b\gt0,\ b\neq1)$</div>
<ul><li>$a$ é o valor inicial, porque $b^0=1$.</li><li>$b\gt1$: crescimento. $0\lt b\lt1$: decaimento.</li><li>Nunca chega a zero: o eixo $x$ é uma <strong>assíntota</strong> horizontal.</li><li>Juro composto de 5 % ao ano: $C(t)=C_0\cdot1{,}05^{t}$.</li></ul>`,
  lab(host) {
    fnLab(host, [["a", "a (valor inicial)", -4, 4, .5, 1], ["b", "b (base)", .2, 4, .1, 2]], ({ a, b }) => ({
      eq: `f(x)=${a === 1 ? "" : T(a) + "\\cdot "}${T(b)}^{x}`, fns: [{ f: x => a * b ** x }, dashed(x => Math.E ** x)], points: [pt(0, a), pt(1, a * b)],
      facts: [["Comportamento", b === 1 || !a ? "constante" : (b > 1) === (a > 0) ? "crescente" : "decrescente"], ["Assíntota", "$y=0$"], ["De x para x + 1", `multiplica por ${fmt(b)}`], ["Tracejado", "$e^x$"]]
    }));
  },
  example: {
    fields: [["a", "Valor inicial", "100"], ["p", "Variação por período (%)", "5"], ["t", "Número de períodos", "10"]],
    rand: () => ({ a: String(pick([100, 500, 1000, 2000])), p: String(pick([2, 3, 5, 10, -10, -20])), t: String(rint(3, 12)) }),
    make({ a, p, t }) {
      const b = 1 + p / 100; if (b <= 0) throw new Error("A variação tem de ser maior que −100 %.");
      const f = x => a * b ** x;
      return { steps: [`Cada período multiplica por $b=1 ${p < 0 ? "-" : "+"} \\frac{${T(Math.abs(p))}}{100}=${T(b, 4)}$.`, `Modelo: $f(t)=${T(a)}\\cdot ${T(b, 4)}^{t}$.`, `Depois de ${fmt(t)} períodos: $f(${T(t)})=${T(a)}\\cdot ${T(b, 4)}^{${T(t)}}\\approx ${T(f(t), 2)}$.`, p ? `É ${p > 0 ? "crescimento" : "decaimento"} exponencial.` : "Sem variação, o valor fica constante."], fns: [{ f }], points: [pt(0, a), pt(t, f(t))], view: { cx: t / 2, cy: Math.max(f(t), a) / 2, span: Math.max(t * 1.5, 6), spanY: Math.abs(Math.max(f(t), a)) * 1.4 || 10 } };
    }
  },
  quiz: [
    () => { const b = rint(2, 5), x = rint(2, 4); return QN(`Se $f(x)=${b}^x$, quanto é $f(${x})$?`, b ** x, [b * x, x ** b, b ** (x - 1)], `$${b}^{${x}}=${b ** x}$`); },
    () => { const b = rint(2, 3), x = rint(3, 5); return QN(`Resolve $${b}^x=${b ** x}$.`, x, [b ** x / b, x - 1, x + 1], `$${b ** x}=${b}^{${x}}$`); },
    () => Q("Qual destas funções é <strong>decrescente</strong>?", "$f(x)=0{,}5^{x}$", ["$f(x)=2^{x}$", "$f(x)=1{,}1^{x}$", "$f(x)=e^{x}$"], "Com base entre 0 e 1, cada passo reduz o valor."),
    () => { const h = rint(3, 5); return QN(`Uma colónia com 10 bactérias duplica a cada hora. Quantas há ao fim de ${h} horas?`, 10 * 2 ** h, [10 * 2 * h, 10 + 2 ** h, 10 * h * h], `$10\\cdot 2^{${h}}=${10 * 2 ** h}$`); }
  ]
});

/* ===== Logarítmica ===== */
tema({
  id: "logaritmo", group: "Funções", title: "Função logarítmica", sub: "Qual é o expoente?", thumb: x => x > -4 ? Math.log(x + 4) : NaN,
  intro: String.raw`<p class="idea">O logaritmo responde à pergunta: <strong>“a que expoente tenho de elevar a base para obter este número?”</strong> Como $2^3=8$, então $\log_2 8=3$.</p>
<div class="formula">$\log_b x = y \iff b^{y}=x\qquad (x\gt0,\ b\gt0,\ b\neq1)$</div>
<ul><li>É a <strong>inversa</strong> da exponencial: os gráficos são espelho um do outro na reta $y=x$.</li><li>Só existe para $x\gt0$; o eixo $y$ é assíntota vertical.</li><li>Cresce muito devagar. A escala de Richter e os decibéis usam logaritmos.</li></ul>
<div class="formula">$\log(xy)=\log x+\log y \quad \log\frac{x}{y}=\log x-\log y \quad \log x^{k}=k\log x$</div>
<p>$\ln x$ é o logaritmo de base $e$.</p>`,
  lab(host) {
    fnLab(host, [["b", "b (base)", .2, 6, .1, 2], ["x", "x a avaliar", .25, 8, .25, 4]], ({ b, x }) => {
      if (Math.abs(b - 1) < 1e-9) return { eq: "\\text{a base não pode ser } 1", fns: [], facts: [["Porquê?", "1 elevado a qualquer número dá 1."]] };
      const f = v => v > 0 ? Math.log(v) / Math.log(b) : NaN;
      return { eq: `\\log_{${T(b)}} ${T(x)} \\approx ${T(f(x))}`, fns: [{ f }, { f: v => b ** v, color: "--blue" }, dashed(v => v)], points: [pt(x, f(x)), { x: f(x), y: x, color: "--green" }],
        facts: [["Coral", "logaritmo"], ["Azul", "exponencial (a inversa)"], ["Comportamento", b > 1 ? "crescente" : "decrescente"], ["Domínio", "$x\\gt0$"]] };
    });
  },
  example: {
    fields: [["b", "Base", "2"], ["x", "Número", "32"]],
    rand: () => { const b = pick([2, 3, 5, 10]); return { b: String(b), x: String(b ** rint(2, 4)) }; },
    make({ b, x }) {
      if (b <= 0 || b === 1) throw new Error("A base tem de ser positiva e diferente de 1.");
      if (x <= 0) throw new Error("Só há logaritmo de números positivos.");
      const y = Math.log(x) / Math.log(b), exact = Math.abs(y - Math.round(y)) < 1e-9;
      const f = v => v > 0 ? Math.log(v) / Math.log(b) : NaN;
      return { steps: [`Queremos $\\log_{${T(b)}} ${T(x)}$.`, `Pergunta: $${T(b)}^{?}=${T(x)}$.`, exact ? `Como $${T(b)}^{${Math.round(y)}}=${T(x)}$, o resultado é $${Math.round(y)}$.` : `Usamos a mudança de base: $\\dfrac{\\ln ${T(x)}}{\\ln ${T(b)}}\\approx ${T(y, 4)}$.`, `No gráfico é o ponto $(${T(x)};\\,${T(y)})$.`], fns: [{ f }], points: [pt(x, y)] };
    }
  },
  quiz: [
    () => { const b = pick([2, 3, 5]), y = rint(2, 4); return QN(`Quanto é $\\log_{${b}} ${b ** y}$?`, y, [b ** y / b, y + 1, b], `$${b}^{${y}}=${b ** y}$`); },
    () => { const y = rint(1, 5); return QN(`Quanto é $\\log_{10} ${10 ** y}$?`, y, [10 ** (y - 1), y + 1, 10 * y], `$10^{${y}}=${10 ** y}$`); },
    () => Q("A que é igual $\\log(a\\cdot b)$?", "$\\log a+\\log b$", ["$\\log a\\cdot\\log b$", "$\\log(a+b)$", "$\\log a-\\log b$"], "O logaritmo transforma produtos em somas."),
    () => { const a = rnz(-6, 6); return Q(`Qual é o domínio de $f(x)=\\ln(x ${S(-a)})$?`, `$x\\gt ${a}$`, [`$x\\gt ${-a}$`, `$x\\ne ${a}$`, `$x\\ge ${a}$`], "O argumento do logaritmo tem de ser positivo."); }
  ]
});

/* ===== Raiz ===== */
tema({
  id: "raiz", group: "Funções", title: "Função raiz quadrada", sub: "O lado de um quadrado", thumb: x => x > -5 ? Math.sqrt(x + 5) * 1.3 - 2 : NaN,
  intro: String.raw`<p class="idea">Um quadrado tem área 25 m². Quanto mede o lado? $\sqrt{25}=5$. A raiz quadrada desfaz o quadrado.</p>
<div class="formula">$f(x)=a\sqrt{x-h}+k$</div>
<ul><li>Só existe quando o que está dentro é $\ge0$: domínio $x\ge h$.</li><li>Começa no ponto $(h;k)$ e sobe cada vez mais devagar (se $a\gt0$).</li><li>É a inversa de $x^2$ para $x\ge0$.</li></ul>`,
  lab(host) {
    fnLab(host, [["a", "a", -3, 3, .5, 1], ["h", "h", -5, 5, .5, 0], ["k", "k", -5, 5, .5, 0]], ({ a, h, k }) => ({
      eq: `f(x)=${a === 1 ? "" : a === -1 ? "-" : T(a)}\\sqrt{x${h ? " " + S(-h) : ""}}${k ? " " + S(k) : ""}`, fns: [{ f: x => x >= h ? a * Math.sqrt(x - h) + k : NaN }], points: [pt(h, k)],
      facts: [["Domínio", `$x\\ge ${T(h)}$`], ["Contradomínio", a > 0 ? `$y\\ge ${T(k)}$` : a < 0 ? `$y\\le ${T(k)}$` : `$y=${T(k)}$`]]
    }));
  },
  example: {
    fields: [["a", "a (dentro: ax + b)", "2"], ["b", "b", "-6"]],
    rand: () => ({ a: String(rnz(-4, 4)), b: String(rnz(-12, 12)) }),
    make({ a, b }) {
      if (!a) throw new Error("O coeficiente a não pode ser 0.");
      const x0 = -b / a, f = x => a * x + b >= 0 ? Math.sqrt(a * x + b) : NaN;
      return { steps: [`Domínio de $f(x)=\\sqrt{${poly([a, b])}}$.`, `Exigimos $${poly([a, b])}\\ge0$.`, `Logo $x ${a > 0 ? "\\ge" : "\\le"} ${T(x0)}$${a < 0 ? " (ao dividir por um número negativo, o sinal inverte)" : ""}.`, `O gráfico começa em $(${T(x0)};\\,0)$.`], fns: [{ f }], points: [pt(x0, 0)] };
    }
  },
  quiz: [
    () => { const n = rint(3, 12); return QN(`Quanto é $\\sqrt{${n * n}}$?`, n, [n * n / 2, n + 1, -n], `$${n}^2=${n * n}$ e a raiz quadrada é não negativa.`); },
    () => { const a = rnz(-8, 8); return Q(`Qual é o domínio de $\\sqrt{x ${S(-a)}}$?`, `$x\\ge ${a}$`, [`$x\\ge ${-a}$`, `$x\\gt ${a}$`, `$x\\le ${a}$`], "O radicando não pode ser negativo."); },
    () => { const n = rint(2, 8), a = rint(1, 9); return QN(`Resolve $\\sqrt{x+${a}}=${n}$.`, n * n - a, [n - a, n * n + a, n * n], `Elevando ao quadrado: $x+${a}=${n * n}$.`); },
    () => Q("A que é igual $\\sqrt{x^2}$?", "$|x|$", ["$x$", "$-x$", "$x^2$"], "Por exemplo $\\sqrt{(-3)^2}=3$.")
  ]
});

/* ===== Racional ===== */
tema({
  id: "racional", group: "Funções", title: "Função racional", sub: "Proporcionalidade inversa", thumb: x => 3 / x,
  intro: String.raw`<p class="idea">Uma pizza de 8 fatias: quanto mais pessoas, menos fatias para cada uma. Quando uma quantidade duplica, a outra passa a metade.</p>
<div class="formula">$f(x)=\dfrac{a}{x-h}+k$</div>
<ul><li>Não existe em $x=h$: há uma <strong>assíntota vertical</strong>.</li><li>Para $x$ muito grande, aproxima-se de $y=k$: <strong>assíntota horizontal</strong>.</li><li>O gráfico chama-se <strong>hipérbole</strong> e tem dois ramos.</li></ul>`,
  lab(host) {
    fnLab(host, [["a", "a", -6, 6, .5, 2], ["h", "h", -4, 4, .5, 1], ["k", "k", -4, 4, .5, 1]], ({ a, h, k }) => ({
      eq: `f(x)=\\dfrac{${T(a)}}{x${h ? " " + S(-h) : ""}}${k ? " " + S(k) : ""}`, fns: [{ f: x => Math.abs(x - h) < 1e-9 ? NaN : a / (x - h) + k }, dashed(() => k)], under: vline(h),
      facts: [["Assíntota vertical", `$x=${T(h)}$`], ["Assíntota horizontal", `$y=${T(k)}$`], ["Domínio", `$x\\ne ${T(h)}$`], ["Zero", k && a ? `$${T(h - a / k)}$` : "não tem"]]
    }));
  },
  example: {
    fields: [["a", "Numerador a", "1"], ["b", "Numerador b", "4"], ["c", "Denominador c", "1"], ["d", "Denominador d", "-2"]],
    rand: () => ({ a: String(rnz(-4, 4)), b: String(rint(-8, 8)), c: "1", d: String(rnz(-5, 5)) }),
    make({ a, b, c, d }) {
      if (!c) throw new Error("c não pode ser 0.");
      const h = -d / c, k = a / c, f = x => Math.abs(c * x + d) < 1e-9 ? NaN : (a * x + b) / (c * x + d);
      if (Math.abs(a * d - b * c) < 1e-9) return { steps: [`Numerador e denominador são proporcionais: a função é constante e igual a $${T(k)}$, exceto em $x=${T(h)}$.`], fns: [{ f }], points: [{ x: h, y: k, hollow: true }] };
      return { steps: [`Estudamos $f(x)=\\dfrac{${poly([a, b])}}{${poly([c, d])}}$.`, `Domínio: $${poly([c, d])}\\neq0$, ou seja $x\\neq ${T(h)}$ (assíntota vertical).`, `Para $x$ muito grande, $f(x)\\to \\dfrac{a}{c}=${T(k)}$ (assíntota horizontal).`, a ? `Zero: o numerador anula-se em $x=${T(-b / a)}$.` : "Não tem zeros.", d ? `Corta o eixo $y$ em $${T(b / d)}$.` : "Não corta o eixo $y$."], fns: [{ f }, dashed(() => k)], over: vline(h) };
    }
  },
  quiz: [
    () => { const h = rnz(-5, 5), k = rnz(-5, 5); return Q(`Quais são as assíntotas de $f(x)=\\dfrac{3}{x ${S(-h)}} ${S(k)}$?`, `$x=${h}$ e $y=${k}$`, [`$x=${-h}$ e $y=${k}$`, `$x=${k}$ e $y=${h}$`, `$x=${h}$ e $y=3$`, `$x=${h}$ e $y=${-k}$`, `$x=${-h}$ e $y=${-k}$`], "A vertical anula o denominador; a horizontal é o termo somado."); },
    () => { const t = rint(2, 6), n = rint(2, 6); return QN(`${n} pessoas pintam um muro em ${t * 2} horas. Ao mesmo ritmo, quantas horas demoram ${2 * n} pessoas?`, t, [t * 4, t * 2, t + 1], "O dobro das pessoas demora metade do tempo."); },
    () => { const a = rnz(-5, 5), F = v => `$f(x)=\\dfrac{${v}}{x}$`; return Q("Que função está no gráfico?", F(a), [F(-a), F(a * 3), `$f(x)=${poly([a, 0])}$`], `Passa em $(1;${a})$.`, { fns: [{ f: x => x ? a / x : NaN }], points: [pt(1, a)], span: 16 }); }
  ]
});

/* ===== Funções trigonométricas ===== */
tema({
  id: "trigfun", group: "Funções", title: "Funções trigonométricas", sub: "Ondas que se repetem", thumb: x => 2 * Math.sin(1.4 * x),
  intro: String.raw`<p class="idea">Uma roda gigante: a tua altura sobe e desce, volta após volta. Tudo o que se repete (marés, som, corrente alterna) descreve-se com senos e cossenos.</p>
<div class="formula">$f(x)=A\,\sin(Bx+C)+D$</div>
<ul><li>$|A|$ é a <strong>amplitude</strong> (metade da distância entre o topo e o fundo).</li><li>O <strong>período</strong> é $\dfrac{2\pi}{|B|}$: quanto demora a repetir.</li><li>$C$ desloca a onda na horizontal (fase); $D$ move-a na vertical.</li><li>$\cos x=\sin\left(x+\frac{\pi}{2}\right)$.</li><li>$\tan x=\dfrac{\sin x}{\cos x}$ tem período $\pi$ e assíntotas onde $\cos x=0$.</li></ul>
<p>Os ângulos aqui estão em <strong>radianos</strong>: $\pi$ rad $=180^\circ$.</p>`,
  lab(host) {
    fnLab(host, [["t", "Função: 1 seno, 2 cosseno, 3 tangente", 1, 3, 1, 1], ["A", "A (amplitude)", -3, 3, .25, 2], ["B", "B (frequência)", .25, 4, .25, 1], ["C", "C (fase)", -3.25, 3.25, .25, 0], ["D", "D (altura)", -3, 3, .5, 0]], ({ t, A, B, C, D }) => {
      const g = [Math.sin, Math.cos, Math.tan][t - 1], n = ["\\sin", "\\cos", "\\tan"][t - 1];
      return { eq: `f(x)=${T(A)}\\,${n}(${poly([B, C])}) ${S(D)}`, fns: [{ f: x => A * g(B * x + C) + D }, dashed(g)],
        facts: [["Período", `$\\approx ${T((t === 3 ? Math.PI : 2 * Math.PI) / B)}$`], ["Amplitude", t === 3 ? "não se aplica" : fmt(Math.abs(A))], ["Contradomínio", t === 3 ? "todos os reais" : `$[${T(D - Math.abs(A))};\\,${T(D + Math.abs(A))}]$`], ["Tracejado", "a função sem alterações"]] };
    }, { piAxis: true });
  },
  example: {
    fields: [["A", "A", "3"], ["B", "B", "2"], ["D", "D", "1"]],
    rand: () => ({ A: String(rnz(-4, 4)), B: String(pick([1, 2, 3, 4])), D: String(rint(-3, 3)) }),
    make({ A, B, D }) {
      if (!B) throw new Error("B não pode ser 0.");
      return { steps: [`Estudamos $f(x)=${T(A)}\\sin(${poly([B, 0])}) ${S(D)}$.`, `Amplitude: $|A|=${T(Math.abs(A))}$.`, `Período: $\\dfrac{2\\pi}{|B|}\\approx ${T(2 * Math.PI / Math.abs(B))}$.`, `Máximo: $D+|A|=${T(D + Math.abs(A))}$. Mínimo: $D-|A|=${T(D - Math.abs(A))}$.`], fns: [{ f: x => A * Math.sin(B * x) + D }, dashed(() => D)], piAxis: true };
    }
  },
  quiz: [
    () => { const B = pick([2, 3, 4, 6]); return Q(`Qual é o período de $\\sin(${B}x)$?`, B === 2 ? "$\\pi$" : `$${frac(2, B)}\\pi$`, [`$${B}\\pi$`, `$${2 * B}\\pi$`, "$2\\pi$", `$\\frac{\\pi}{${2 * B}}$`], `$T=\\dfrac{2\\pi}{${B}}$`); },
    () => { const A = rint(2, 6), D = rnz(-4, 4); return QN(`Qual é o valor máximo de $f(x)=${A}\\sin x ${S(D)}$?`, A + D, [A - D, A, D - A], "O seno vale no máximo 1."); },
    () => Q("Que função está no gráfico?", "$\\cos x$", ["$\\sin x$", "$-\\cos x$", "$\\tan x$"], "Em $x=0$ vale 1.", { fns: [{ f: Math.cos }], span: 14, piAxis: true }),
    () => Q("Qual é o período da tangente?", "$\\pi$", ["$2\\pi$", "$\\frac{\\pi}{2}$", "$4\\pi$"], "A tangente repete-se a cada meia volta.")
  ]
});
