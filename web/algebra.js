"use strict";
/* ===== Álgebra linear: vetores, matrizes e determinantes ===== */
const ALGEBRA = tr("Álgebra linear");
const mat = rows => `\\begin{pmatrix}${rows.map(r => r.map(v => T(v)).join("&")).join("\\\\")}\\end{pmatrix}`;
const det2 = ([[a, b], [c, d]]) => a * d - b * c;
const det3 = ([[a, b, c], [d, e, f], [g, h, i]]) => a * e * i + b * f * g + c * d * h - c * e * g - a * f * h - b * d * i;
const mul2 = (A, B) => A.map(r => B[0].map((_, j) => r[0] * B[0][j] + r[1] * B[1][j]));
/* seta da origem (ou de outro ponto) até (x, y) */
function arrow(a, x, y, color, x0 = 0, y0 = 0) {
  const c = a.ctx, X = a.X(x), Y = a.Y(y), px = a.X(x0), py = a.Y(y0), t = Math.atan2(Y - py, X - px);
  c.strokeStyle = c.fillStyle = css(color); c.lineWidth = 3;
  c.beginPath(); c.moveTo(px, py); c.lineTo(X, Y); c.stroke();
  if (Math.hypot(X - px, Y - py) < 4) return;
  c.beginPath(); c.moveTo(X, Y); c.lineTo(X - 12 * Math.cos(t - .4), Y - 12 * Math.sin(t - .4)); c.lineTo(X - 12 * Math.cos(t + .4), Y - 12 * Math.sin(t + .4)); c.fill();
}
/* paralelogramo definido por duas colunas */
function area(a, p, q) {
  const c = a.ctx;
  c.beginPath(); c.moveTo(a.X(0), a.Y(0)); c.lineTo(a.X(p[0]), a.Y(p[1])); c.lineTo(a.X(p[0] + q[0]), a.Y(p[1] + q[1])); c.lineTo(a.X(q[0]), a.Y(q[1])); c.closePath();
  c.globalAlpha = .18; c.fillStyle = css("--blue"); c.fill(); c.globalAlpha = 1;
  arrow(a, p[0], p[1], "--coral"); arrow(a, q[0], q[1], "--green");
}
const vectors = (u, v) => ({ under: a => { arrow(a, u[0], u[1], "--coral"); arrow(a, v[0], v[1], "--green"); arrow(a, u[0] + v[0], u[1] + v[1], "--blue"); } });
const angle = (u, v) => Math.acos(Math.max(-1, Math.min(1, (u[0] * v[0] + u[1] * v[1]) / (Math.hypot(...u) * Math.hypot(...v))))) * 180 / Math.PI;
const small = () => rint(-5, 5);
/* laboratório com quatro controlos, um desenho e os resultados */
function lab4(host, list, label, draw) {
  const out = el(`<div class="formula" aria-live="polite"></div>`), g = el(`<div></div>`); let plot, v;
  const up = () => { const r = draw(v); out.innerHTML = r.text; tex(out); plot.set(r.data); };
  host.appendChild(out); v = sliders(host, list, up); host.appendChild(g); plot = new Plot(g, { span: 14, height: 360, label }); up();
}

tema({
  id: "vetores", group: ALGEBRA, title: tr("Vetores"), sub: tr("Comprimento, direção e sentido"), sym: "→",
  intro: tr.raw`<p class="idea">«Anda 3 passos para a direita e 2 para cima.» Essa instrução é um <strong>vetor</strong>: tem comprimento, direção e sentido, mas não tem um sítio fixo.</p>
<div class="formula">$\vec u=(u_1,u_2)\qquad \|\vec u\|=\sqrt{u_1^2+u_2^2}$</div>
<ul><li><strong>Somar</strong> é fazer um caminho e depois o outro: soma-se componente a componente.</li><li>Multiplicar por um número estica ou encolhe; se for negativo, inverte o sentido.</li><li>O <strong>produto escalar</strong> $\vec u\cdot\vec v=u_1v_1+u_2v_2$ mede o quanto apontam para o mesmo lado. É zero quando são perpendiculares.</li></ul>`,
  lab(host) {
    lab4(host, [["a", "u₁", -6, 6, .5, 4], ["b", "u₂", -6, 6, .5, 1], ["c", "v₁", -6, 6, .5, 1], ["d", "v₂", -6, 6, .5, 3]], tr("Soma de dois vetores"), v => {
      const u = [v.a, v.b], w = [v.c, v.d];
      return { data: vectors(u, w), text: `$\\vec u\\cdot\\vec v=${T(v.a * v.c + v.b * v.d)}$<br>$\\|\\vec u\\|\\approx ${T(Math.hypot(...u), 2)}\\quad \\|\\vec v\\|\\approx ${T(Math.hypot(...w), 2)}$<br>$\\vec u+\\vec v=(${T(v.a + v.c)};\\,${T(v.b + v.d)})$` };
    });
  },
  example: {
    fields: [["a", "u₁", "3"], ["b", "u₂", "4"], ["c", "v₁", "-4"], ["d", "v₂", "3"]],
    rand: () => ({ a: String(small()), b: String(small()), c: String(small()), d: String(small()) }),
    make({ a, b, c, d }) {
      const u = [a, b], v = [c, d], dot = a * c + b * d, nu = Math.hypot(a, b), nv = Math.hypot(c, d);
      const steps = [tr`Vetores: $\\vec u=(${T(a)};\\,${T(b)})$ e $\\vec v=(${T(c)};\\,${T(d)})$.`,
        tr`Soma: $\\vec u+\\vec v=(${T(a + c)};\\,${T(b + d)})$. Diferença: $\\vec u-\\vec v=(${T(a - c)};\\,${T(b - d)})$.`,
        tr`Normas: $\\|\\vec u\\|=\\sqrt{${T(a * a + b * b)}}\\approx ${T(nu, 2)}$ e $\\|\\vec v\\|=\\sqrt{${T(c * c + d * d)}}\\approx ${T(nv, 2)}$.`,
        tr`Produto escalar: $\\vec u\\cdot\\vec v=${P(a)}\\cdot${P(c)}+${P(b)}\\cdot${P(d)}=${T(dot)}$.`];
      if (nu && nv) steps.push(tr`Ângulo: $\\theta=\\arccos\\dfrac{\\vec u\\cdot\\vec v}{\\|\\vec u\\|\\,\\|\\vec v\\|}\\approx ${T(angle(u, v), 1)}^\\circ$.`, !dot ? tr("Como o produto escalar é zero, os vetores são <strong>perpendiculares</strong>.") : Math.abs(a * d - b * c) < 1e-9 ? tr("Um é múltiplo do outro: os vetores são <strong>paralelos</strong>.") : tr("Não são perpendiculares nem paralelos."));
      return { steps, ...vectors(u, v), view: { span: Math.max(12, 3 * Math.max(nu, nv)) } };
    }
  },
  quiz: [
    () => { const [a, b, c] = pick([[3, 4, 5], [6, 8, 10], [5, 12, 13], [8, 15, 17]]); return QN(tr`Qual é a norma de $(${a};\\,${b})$?`, c, [a + b, c + 1, c - 2], `$\\sqrt{${a}^2+${b}^2}=${c}$`); },
    () => { const a = small(), b = small(), c = small(), d = small(); return QN(tr`Quanto é $(${a};\\,${b})\\cdot(${c};\\,${d})$?`, a * c + b * d, [a * d + b * c, a * c - b * d, a + b + c + d], `$${P(a)}\\cdot${P(c)}+${P(b)}\\cdot${P(d)}=${T(a * c + b * d)}$`); },
    () => { const a = rint(1, 6), b = rint(1, 6); return Q(tr`Qual destes vetores é perpendicular a $(${a};\\,${b})$?`, `$(${-b};\\,${a})$`, [`$(${b};\\,${a})$`, `$(${a};\\,${-b})$`, `$(${-a};\\,${-b})$`], tr("O produto escalar tem de dar zero.")); },
    () => { const a = small(), b = small(), c = small(), d = small(); return Q(tr`Quanto é $(${a};\\,${b})+(${c};\\,${d})$?`, `$(${a + c};\\,${b + d})$`, [`$(${a - c};\\,${b - d})$`, `$(${a + d};\\,${b + c})$`, `$(${a * c};\\,${b * d})$`, `$(${a + c + 1};\\,${b + d})$`, `$(${a + c};\\,${b + d - 1})$`], tr("Soma-se componente a componente.")); }
  ]
});

const rows2 = v => [[v.a, v.b], [v.c, v.d]];
const rand = keys => () => Object.fromEntries(keys.map(k => [k, String(small())]));
tema({
  id: "matrizes", group: ALGEBRA, title: tr("Matrizes"), sub: tr("Tabelas de números que transformam"), sym: "[ ]",
  intro: tr.raw`<p class="idea">Uma <strong>matriz</strong> é uma tabela de números. Uma matriz $2\times2$ é também uma máquina que pega em cada ponto do plano e o leva para outro: roda, estica, inclina.</p>
<div class="formula">$\begin{pmatrix}a&b\\c&d\end{pmatrix}\begin{pmatrix}x\\y\end{pmatrix}=\begin{pmatrix}ax+by\\cx+dy\end{pmatrix}$</div>
<ul><li><strong>Somar</strong>: elemento a elemento (mesmo tamanho).</li><li><strong>Multiplicar</strong>: linha da primeira por coluna da segunda. A ordem importa.</li><li>As <strong>colunas</strong> mostram para onde vão os vetores $(1,0)$ e $(0,1)$.</li></ul>`,
  lab(host) {
    lab4(host, [["a", "a", -4, 4, .5, 2], ["b", "b", -4, 4, .5, 1], ["c", "c", -4, 4, .5, 0], ["d", "d", -4, 4, .5, 2]], tr("Imagem do quadrado unitário"), v => ({
      data: { under: a => area(a, [v.a, v.c], [v.b, v.d]) },
      text: tr`$A=${mat(rows2(v))}$<br>O quadrado de área 1 passa a ter área ${fmt(Math.abs(det2(rows2(v))), 2)}.`
    }));
  },
  example: {
    fields: [["a", "A₁₁", "2"], ["b", "A₁₂", "1"], ["c", "A₂₁", "1"], ["d", "A₂₂", "3"], ["e", "B₁₁", "0"], ["f", "B₁₂", "1"], ["g", "B₂₁", "1"], ["h", "B₂₂", "0"]],
    rand: rand(["a", "b", "c", "d", "e", "f", "g", "h"]),
    make(v) {
      const A = rows2(v), B = [[v.e, v.f], [v.g, v.h]], d = det2(A);
      const steps = [tr`Matrizes: $A=${mat(A)}$ e $B=${mat(B)}$.`,
        tr`Soma: $A+B=${mat(A.map((r, i) => r.map((x, j) => x + B[i][j])))}$.`,
        tr`Produto, linha por coluna: $AB=${mat(mul2(A, B))}$.`,
        tr`Pela outra ordem: $BA=${mat(mul2(B, A))}$.`,
        tr`Transposta: $A^T=${mat([[v.a, v.c], [v.b, v.d]])}$.`,
        tr`Determinante: $\\det A=${P(v.a)}\\cdot${P(v.d)}-${P(v.b)}\\cdot${P(v.c)}=${T(d)}$.`,
        d ? tr`Inversa: $A^{-1}=\\dfrac{1}{${T(d)}}${mat([[v.d, -v.b], [-v.c, v.a]])}$.` : tr("Como $\\det A=0$, a matriz não tem inversa.")];
      return { steps };
    }
  },
  quiz: [
    () => { const A = [[rint(1, 4), rint(0, 3)], [rint(0, 3), rint(1, 4)]], B = [[rint(1, 4), rint(0, 3)], [rint(1, 3), rint(1, 4)]], C = mul2(A, B); return QN(tr`Qual é o elemento da linha 1, coluna 1 de $${mat(A)}${mat(B)}$?`, C[0][0], [A[0][0] * B[0][0], C[0][1], C[1][0]], tr("Multiplica a linha 1 pela coluna 1 e soma.")); },
    () => Q(tr("Uma matriz $2\\times3$ pode multiplicar uma matriz…"), "$3\\times4$", ["$2\\times3$", "$4\\times2$", "$2\\times2$"], tr("O número de colunas da primeira tem de igualar o número de linhas da segunda.")),
    () => Q(tr("Qual é a matriz identidade $2\\times2$?"), `$${mat([[1, 0], [0, 1]])}$`, [`$${mat([[1, 1], [1, 1]])}$`, `$${mat([[0, 1], [1, 0]])}$`, `$${mat([[0, 0], [0, 0]])}$`], tr("Deixa todos os vetores como estão.")),
    () => Q(tr("Em geral, $AB$ e $BA$…"), tr("podem ser diferentes"), [tr("são sempre iguais"), tr("são sempre zero"), tr("são sempre inversas")], tr("O produto de matrizes não é comutativo."))
  ]
});

tema({
  id: "determinantes", group: ALGEBRA, title: tr("Determinantes"), sub: tr("Área, volume e sistemas"), sym: "|A|",
  intro: tr.raw`<p class="idea">O <strong>determinante</strong> é um número que resume uma matriz quadrada: diz quantas vezes a transformação aumenta as áreas. Se for zero, o plano é esmagado numa reta e não há volta atrás.</p>
<div class="formula">$\det\begin{pmatrix}a&b\\c&d\end{pmatrix}=ad-bc$</div>
<ul><li>$\det\gt0$ mantém a orientação; $\det\lt0$ faz um reflexo.</li><li>$\det=0$: as colunas são paralelas e não há inversa.</li><li>Um sistema com $\det\neq0$ tem uma só solução.</li></ul>`,
  lab(host) {
    lab4(host, [["a", "a", -5, 5, .5, 3], ["b", "b", -5, 5, .5, 1], ["c", "c", -5, 5, .5, 1], ["d", "d", -5, 5, .5, 3]], tr("Área do paralelogramo"), v => {
      const d = det2(rows2(v));
      return { data: { under: a => area(a, [v.a, v.c], [v.b, v.d]) }, text: tr`$\\det${mat(rows2(v))}=${T(d)}$<br>Área do paralelogramo: ${fmt(Math.abs(d), 2)}.` };
    });
  },
  example: {
    fields: [["a", "a₁₁", "2"], ["b", "a₁₂", "1"], ["c", "a₁₃", "-1"], ["p", "b₁", "8"], ["d", "a₂₁", "-3"], ["e", "a₂₂", "-1"], ["f", "a₂₃", "2"], ["q", "b₂", "-11"], ["g", "a₃₁", "-2"], ["h", "a₃₂", "1"], ["i", "a₃₃", "2"], ["r", "b₃", "-3"]],
    rand: rand(["a", "b", "c", "p", "d", "e", "f", "q", "g", "h", "i", "r"]),
    make(v) {
      const A = [[v.a, v.b, v.c], [v.d, v.e, v.f], [v.g, v.h, v.i]], rhs = [v.p, v.q, v.r], d = det3(A);
      const plus = [v.a * v.e * v.i, v.b * v.f * v.g, v.c * v.d * v.h], minus = [v.c * v.e * v.g, v.a * v.f * v.h, v.b * v.d * v.i];
      const steps = [tr`Sistema $AX=B$ com $A=${mat(A)}$ e $B=${mat(rhs.map(x => [x]))}$.`,
        tr`Regra de Sarrus, diagonais principais: $${plus.map(P).join("+")}=${T(plus[0] + plus[1] + plus[2])}$.`,
        tr`Diagonais secundárias: $${minus.map(P).join("+")}=${T(minus[0] + minus[1] + minus[2])}$.`,
        tr`Determinante: $\\det A=${T(d)}$.`];
      if (!d) steps.push(tr("Como $\\det A=0$, a regra de Cramer não se aplica: o sistema não tem solução única."));
      else {
        const ds = [0, 1, 2].map(k => det3(A.map((row, i) => row.map((x, j) => j === k ? rhs[i] : x))));
        ["x", "y", "z"].forEach((name, k) => steps.push(tr`Cramer: $${name}=\\dfrac{\\det A_${k + 1}}{\\det A}=\\dfrac{${T(ds[k])}}{${T(d)}}=${frac(ds[k], d)}$.`));
      }
      return { steps };
    }
  },
  quiz: [
    () => { const a = small(), b = small(), c = small(), d = small(); return QN(tr`Quanto é $\\det${mat([[a, b], [c, d]])}$?`, a * d - b * c, [a * d + b * c, a * b - c * d, b * c - a * d], `$${P(a)}\\cdot${P(d)}-${P(b)}\\cdot${P(c)}=${T(a * d - b * c)}$`); },
    () => { const k = rint(2, 6); return QN(tr`Se $\\det A=${k}$ e $\\det B=${k + 1}$, quanto é $\\det(AB)$?`, k * (k + 1), [2 * k + 1, k * k, 1], tr("Teorema de Binet: o determinante do produto é o produto dos determinantes.")); },
    () => Q(tr("Quando é que uma matriz quadrada tem inversa?"), tr("Quando o determinante é diferente de zero"), [tr("Quando o determinante é zero"), tr("Sempre"), tr("Quando é simétrica")], tr("Com determinante zero perde-se informação.")),
    () => Q(tr("Se trocares duas linhas, o determinante…"), tr("muda de sinal"), [tr("não muda"), tr("fica zero"), tr("duplica")], tr("É uma das propriedades dos determinantes."))
  ]
});
