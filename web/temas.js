"use strict";
/* ===== Trigonometria ===== */
const SPECIAL = [[0, "0", "0", "1", "0"], [30, "\\frac{\\pi}{6}", "\\frac12", "\\frac{\\sqrt3}{2}", "\\frac{\\sqrt3}{3}"], [45, "\\frac{\\pi}{4}", "\\frac{\\sqrt2}{2}", "\\frac{\\sqrt2}{2}", "1"], [60, "\\frac{\\pi}{3}", "\\frac{\\sqrt3}{2}", "\\frac12", "\\sqrt3"], [90, "\\frac{\\pi}{2}", "1", "0",  tr("\\text{não existe}")]];
tema({
  id: "trigonometria", group:  tr("Trigonometria e números"), title:  tr("Trigonometria"), sub:  tr("Triângulos e o círculo"), sym: "θ",
  intro: tr.raw`<p class="idea">A trigonometria liga <strong>ângulos</strong> a <strong>comprimentos</strong>. Com um ângulo e a distância a um prédio, descobres a altura sem subir.</p>
<h3>Triângulo retângulo</h3>
<div class="formula">$\sin\theta=\dfrac{\text{cateto oposto}}{\text{hipotenusa}}\quad \cos\theta=\dfrac{\text{cateto adjacente}}{\text{hipotenusa}}\quad \tan\theta=\dfrac{\text{oposto}}{\text{adjacente}}$</div>
<p>Teorema de Pitágoras: $a^2+b^2=c^2$, em que $c$ é a hipotenusa.</p>
<h3>Círculo trigonométrico</h3>
<p>Num círculo de raio 1, o ponto no ângulo $\theta$ tem coordenadas $(\cos\theta;\,\sin\theta)$. Daí vem $\sin^2\theta+\cos^2\theta=1$.</p>
<h3>Ângulos notáveis</h3><div class="tablewrap"><table><tr><th>graus</th><th>rad</th><th>sen</th><th>cos</th><th>tg</th></tr>` + SPECIAL.map(r => `<tr><td>${r[0]}°</td><td>$${r[1]}$</td><td>$${r[2]}$</td><td>$${r[3]}$</td><td>$${r[4]}$</td></tr>`).join("") + `</table></div>`,
  lab(host) {
    const eq = el(`<div class="formula"></div>`); host.appendChild(eq);
    let plot, plot2, v;
    const up = () => {
      const t = v.g * Math.PI / 180, c = Math.cos(t), s = Math.sin(t), undef = Math.abs(c) < 1e-9;
      eq.innerHTML =  tr`$\\theta=${v.g}^\\circ\\approx ${T(t)}\\text{ rad}\\quad \\cos\\theta=${T(c)}\\quad \\sin\\theta=${T(s)}\\quad \\tan\\theta=${undef ?  tr("\\text{não existe}") : T(s / c)}$`; tex(eq);
      plot.set({ under: a => { const x = a.ctx; x.strokeStyle = css("--blue"); x.lineWidth = 1.6; x.beginPath(); x.arc(a.X(0), a.Y(0), a.X(1) - a.X(0), 0, 7); x.stroke(); x.beginPath(); x.arc(a.X(0), a.Y(0), (a.X(1) - a.X(0)) * .22, -t, 0); x.stroke();
          a.line(a.X(0), a.Y(0), a.X(c), a.Y(s), css("--ink"), 2); a.line(a.X(0), a.Y(0), a.X(c), a.Y(0), css("--green"), 5); a.line(a.X(c), a.Y(0), a.X(c), a.Y(s), css("--coral"), 5); },
        points: [{ x: c, y: s, label: "P" }] });
      plot2.set({ fns: [{ f: Math.sin }, { f: Math.cos, color: "--green" }], points: [{ x: t, y: s, color: "--coral" }, { x: t, y: c, color: "--green" }], under: vline(t) });
    };
    v = sliders(host, [["g",  tr("Ângulo θ (graus)"), 0, 360, 1, 40]], up);
    const btn = el(`<div class="row"><button type="button">▶ Rodar</button></div>`); host.appendChild(btn);
    const b = btn.querySelector("button"); let timer;
    b.onclick = () => { if (timer) { clearInterval(timer); timer = 0; b.textContent =  tr("▶ Rodar"); return; } b.textContent =  tr("⏸ Parar"); timer = setInterval(() => { if (!b.isConnected) return clearInterval(timer); v.set("g", (v.g + 3) % 363 > 360 ? 0 : v.g + 3); up(); }, 60); };
    const g1 = el(`<div style="margin:12px 0"></div>`), g2 = el(`<div></div>`); host.append(g1, el( tr`<p>Segmento <strong style="color:var(--green)">verde = cosseno</strong>, <strong style="color:var(--coral)">coral = seno</strong>. Em baixo vês os mesmos valores desenhados ao longo do ângulo.</p>`), g2);
    plot = new Plot(g1, { span: 3, fitY: 2.6, height: 340, label:  tr("Círculo trigonométrico") }); plot2 = new Plot(g2, { span: 7.4, cx: Math.PI, piAxis: true, fitY: 2.6, height: 220, label:  tr("Seno e cosseno") });
    up();
  },
  example: {
    fields: [["d",  tr("Distância ao prédio (m)"), "30"], ["g",  tr("Ângulo de elevação (graus)"), "40"]],
    rand: () => ({ d: String(rint(10, 80)), g: String(pick([25, 30, 35, 40, 45, 50, 60])) }),
    make({ d, g }) {
      if (d <= 0 || g <= 0 || g >= 90) throw new Error( tr("Usa uma distância positiva e um ângulo entre 0° e 90°."));
      const h = d * Math.tan(g * Math.PI / 180);
      return { steps: [ tr`Estás a ${fmt(d)} m de um prédio e vês o topo num ângulo de ${fmt(g)}° (medido ao nível do chão).`,  tr`O oposto é a altura $h$ e o adjacente é a distância: $\\tan ${T(g)}^\\circ=\\dfrac{h}{${T(d)}}$.`, `$h=${T(d)}\\cdot\\tan ${T(g)}^\\circ\\approx ${T(h, 2)}$ m.`,  tr`Hipotenusa (linha de visão): $\\sqrt{${T(d)}^2+h^2}\\approx ${T(Math.hypot(d, h), 2)}$ m.`], fns: [{ f: x => x >= 0 && x <= d ? x * h / d : NaN, color: "--blue" }], points: [pt(0, 0, "tu"), pt(d, h,  tr("topo"))], under: a => { a.line(a.X(0), a.Y(0), a.X(d), a.Y(0), css("--green"), 4); a.line(a.X(d), a.Y(0), a.X(d), a.Y(h), css("--coral"), 4); }, view: { cx: d / 2, cy: h / 2, span: Math.max(d * 1.4, h * 2.2) } };
    }
  },
  quiz: [
    () => { const r = pick(SPECIAL.slice(1, 4)), w = ["\\frac12", "\\frac{\\sqrt3}{2}", "\\frac{\\sqrt2}{2}", "1", "\\sqrt3"]; const i = pick([2, 3]); return Q( tr`Quanto é $${i === 2 ? "\\sin" : "\\cos"} ${r[0]}^\\circ$?`, `$${r[i]}$`, shuffle(w).map(s => `$${s}$`),  tr("Vê a tabela dos ângulos notáveis.")); },
    () => { const [a, b, c] = pick([[3, 4, 5], [5, 12, 13], [8, 15, 17], [6, 8, 10]]); return QN( tr`Um triângulo retângulo tem catetos ${a} e ${b}. Quanto mede a hipotenusa?`, c, [a + b, c + 2, c - 1], `$\\sqrt{${a}^2+${b}^2}=${c}$`); },
    () => { const g = pick([30, 45, 60, 90, 120, 180, 270]); const d = gcd(g, 180), num = g / d, den = 180 / d, R = (p, q) => `$${q === 1 ? (p === 1 ? "" : p) + "\\pi" : `\\frac{${p === 1 ? "" : p}\\pi}{${q}}`}$`; return Q( tr`Quanto é ${g}° em radianos?`, R(num, den), [R(num, den + 1), R(num + 1, den), R(2 * num, den), R(num, 2 * den)],  tr("Multiplica por $\\pi/180$.")); },
    () => Q( tr("No círculo trigonométrico, em que quadrante o seno é positivo e o cosseno negativo?"), "2.º", ["1.º", "3.º", "4.º"],  tr("No 2.º quadrante o ponto está à esquerda e em cima."))
  ]
});

/* ===== Dízimas periódicas ===== */
function longDiv(p, q) {
  const int = Math.floor(p / q); let r = p % q; const seen = new Map(), dg = [];
  while (r && !seen.has(r) && dg.length < 400) { seen.set(r, dg.length); r *= 10; dg.push(Math.floor(r / q)); r %= q; }
  const s = r && seen.has(r) ? seen.get(r) : dg.length;
  return { int, pre: dg.slice(0, s).join(""), rep: dg.slice(s).join("") };
}
const dz = ({ int, pre, rep }) => `${int}${pre || rep ? DECT : ""}${pre}${rep ? `\\overline{${rep}}` : ""}`;
function toFraction(int, pre, rep) {
  const a = BigInt(int + pre + rep), b = BigInt(int + pre || "0");
  const num = rep ? a - b : BigInt(int + pre), den = rep ? BigInt("9".repeat(rep.length) + "0".repeat(pre.length)) : 10n ** BigInt(pre.length);
  let x = num, y = den; while (y) [x, y] = [y, x % y];
  return { num, den, sn: num / (x || 1n), sd: den / (x || 1n) };
}
tema({
  id: "dizimas", group:  tr("Trigonometria e números"), title:  tr("Dízima periódica"), sub:  tr("Algarismos que se repetem"), sym: "0,(3)",
  intro: tr.raw`<p class="idea">Divide 1 por 3: dá 0,333… e nunca acaba, porque o resto volta sempre a ser o mesmo. Uma <strong>dízima periódica</strong> tem um bloco que se repete para sempre: o <strong>período</strong>.</p>
<div class="formula">$\dfrac13=0{,}\overline{3}\qquad \dfrac{1}{7}=0{,}\overline{142857}\qquad \dfrac16=0{,}1\overline{6}$</div>
<ul><li><strong>Simples</strong>: o período começa logo após a vírgula. <strong>Composta</strong>: há algarismos antes (anteperíodo).</li><li>Toda a dízima periódica é um número <strong>racional</strong> (uma fração).</li><li>A fração (irredutível) dá dízima finita só quando o denominador tem apenas fatores 2 e 5.</li></ul>
<h3>Fração geratriz</h3><p>Para $x=0{,}\overline{27}$: $100x=27{,}\overline{27}$. Subtraindo, $99x=27$, logo $x=\dfrac{27}{99}=\dfrac{3}{11}$.</p>
<p>Curiosidade: $0{,}\overline{9}=1$. São duas escritas do mesmo número.</p>`,
  lab(host) {
    const out = el(`<div class="formula" aria-live="polite"></div>`), tbl = el(`<div class="tablewrap"></div>`);
    let v; const up = () => {
      const d = longDiv(v.p, v.q); out.innerHTML = `$\\dfrac{${v.p}}{${v.q}}=${dz(d)}$<br>${d.rep ?  tr`Período de ${d.rep.length} algarismo(s)${d.pre ?  tr`, anteperíodo «${d.pre}»` : ""}.` :  tr("Dízima finita: a divisão acaba.")}`; tex(out);
      let r = v.p % v.q, rows = ""; const seen = new Set();
      for (let i = 0; i < 12 && r; i++) { const again = seen.has(r); rows += `<tr><td>${r}${again ? " ↺" : ""}</td><td>${again ?  tr("repete") : Math.floor(r * 10 / v.q)}</td></tr>`; if (again) break; seen.add(r); r = r * 10 % v.q; }
      tbl.innerHTML = rows ?  tr`<p>Passos da divisão (quando um resto se repete, os algarismos também):</p><table><tr><th>resto</th><th>algarismo seguinte</th></tr>${rows}</table>` : "";
    };
    host.appendChild(out); v = sliders(host, [["p",  tr("Numerador"), 1, 50, 1, 1], ["q",  tr("Denominador"), 2, 60, 1, 7]], up); host.appendChild(tbl); up();
  },
  example: {
    fields: [["i",  tr("Parte inteira"), "1", "digits"], ["a",  tr("Anteperíodo (pode ficar vazio)"), "2", "digits"], ["r",  tr("Período"), "45", "digits"]],
    rand: () => ({ i: String(rint(0, 3)), a: pick(["", "", String(rint(0, 9))]), r: String(rint(1, 98)) }),
    make({ i, a, r }) {
      i = i || "0"; const F = toFraction(i, a, r), x = `${i}${a || r ? DECT : ""}${a}${r ? `\\overline{${r}}` : ""}`;
      const steps = [`Seja $x=${x}$.`];
      if (r) steps.push( tr`Multiplicamos para pôr a vírgula depois do 1.º período: $10^{${a.length + r.length}}x=${BigInt(i + a + r)}{,}\\overline{${r}}$.`, a ?  tr`E para a pôr antes do período: $10^{${a.length}}x=${BigInt(i + a)}{,}\\overline{${r}}$.` :  tr`Temos também $x=${x}$.`,  tr`Ao subtrair, a parte repetida desaparece: $${F.den}\\,x=${F.num}$.`);
      else steps.push( tr`Não há período, por isso basta dividir por uma potência de 10: $x=\\dfrac{${F.num}}{${F.den}}$.`);
      steps.push(`Simplificando: $x=\\dfrac{${F.sn}}{${F.sd}}$.`);
      return { steps };
    }
  },
  quiz: [
    () => { const d = pick([1, 2, 4, 5, 7, 8]); return Q( tr`Que fração é igual a $0{,}\\overline{${d}}$?`, `$\\frac{${d}}{9}$`, [`$\\frac{${d}}{10}$`, `$\\frac{${d}}{99}$`, `$\\frac{${d}}{90}$`], tr`$10x-x=${d}$, logo $9x=${d}$.`); },
    () => { const n = pick([12, 17, 23, 41, 53, 61]); return Q( tr`Que fração é igual a $0{,}\\overline{${n}}$?`, `$\\frac{${n}}{99}$`, [`$\\frac{${n}}{100}$`, `$\\frac{${n}}{9}$`, `$\\frac{${n}}{90}$`],  tr("Dois algarismos no período: dois noves.")); },
    () => Q( tr("Qual destas frações dá uma dízima <strong>finita</strong>?"), pick(["$\\frac{3}{8}$", "$\\frac{7}{20}$", "$\\frac{9}{25}$"]), ["$\\frac13$", "$\\frac{2}{7}$", "$\\frac{5}{6}$", "$\\frac{4}{11}$"],  tr("O denominador só pode ter fatores 2 e 5.")),
    () => Q( tr("Qual é o valor de $0{,}\\overline{9}$?"),  tr("Exatamente 1"), [ tr("Um pouco menos que 1"), num("0,9"),  tr("Não é um número")],  tr("Se $x=0{,}\\overline9$, então $10x-x=9$, logo $x=1$."))
  ]
});

/* ===== Pi ===== */
tema({
  id: "pi", group:  tr("Trigonometria e números"), title:  tr("O número π"), sub:  tr("Perímetro ÷ diâmetro"), sym: "π",
  intro: tr.raw`<p class="idea">Mede com um fio a volta de qualquer roda e divide pelo diâmetro. Dá sempre o mesmo: um pouco mais de 3. Esse número é $\pi$.</p>
<div class="formula">$\pi\approx 3{,}14159265358979\ldots$</div>
<ul><li>É <strong>irracional</strong>: a sua dízima nunca acaba nem se torna periódica. Não é igual a $\frac{22}{7}$, que é só uma aproximação.</li><li>Perímetro do círculo: $P=2\pi r$. Área: $A=\pi r^2$.</li><li>Volume da esfera: $\frac43\pi r^3$.</li><li>Meia volta em radianos é $\pi$.</li></ul>
<p>Arquimedes aproximou $\pi$ com polígonos dentro e fora do círculo. Experimenta em “Explorar”.</p>`,
  lab(host) {
    const out = el(`<div class="formula"></div>`), g = el(`<div></div>`); let plot, v;
    const up = () => {
      const n = v.n, lo = n * Math.sin(Math.PI / n), hi = n * Math.tan(Math.PI / n);
      out.innerHTML =  tr`$${T(lo, 6)} \\;\\lt\\; \\pi \\;\\lt\\; ${T(hi, 6)}$<br>Com ${n} lados, a diferença entre os dois limites é ${fmt(hi - lo, 6)}.`; tex(out);
      plot.set({ under: a => { const c = a.ctx, poly_ = (R, col) => { c.beginPath(); for (let i = 0; i <= n; i++) { const t = 2 * Math.PI * i / n; c[i ? "lineTo" : "moveTo"](a.X(R * Math.cos(t)), a.Y(R * Math.sin(t))); } c.strokeStyle = css(col); c.lineWidth = 2; c.stroke(); };
        c.beginPath(); c.arc(a.X(0), a.Y(0), a.X(1) - a.X(0), 0, 7); c.strokeStyle = css("--ink"); c.stroke(); poly_(1, "--coral"); poly_(1 / Math.cos(Math.PI / n), "--blue"); } });
    };
    host.appendChild(out); v = sliders(host, [["n",  tr("Número de lados"), 3, 96, 1, 6]], up); host.appendChild(g); plot = new Plot(g, { span: 5, fitY: 4.5, height: 340, label:  tr("Polígonos dentro e fora do círculo") }); up();
  },
  example: {
    fields: [["r",  tr("Raio do círculo"), "5"]],
    rand: () => ({ r: String(rint(1, 20)) }),
    make({ r }) {
      if (r <= 0) throw new Error( tr("O raio tem de ser positivo."));
      return { steps: [ tr`Círculo de raio $r=${T(r)}$.`,  tr`Perímetro: $P=2\\pi r=${T(2 * r)}\\pi\\approx ${T(2 * Math.PI * r, 2)}$.`,  tr`Área: $A=\\pi r^2=${T(r * r)}\\pi\\approx ${T(Math.PI * r * r, 2)}$.`,  tr`Volume da esfera com o mesmo raio: $\\frac43\\pi r^3\\approx ${T(4 / 3 * Math.PI * r ** 3, 2)}$.`] };
    }
  },
  quiz: [
    () => { const r = rint(2, 9); return Q( tr`Qual é o perímetro de um círculo de raio ${r}?`, `$${2 * r}\\pi$`, [`$${r}\\pi$`, `$${r * r}\\pi$`, `$${4 * r}\\pi$`], "$P=2\\pi r$"); },
    () => { const r = rint(3, 9); return Q( tr`Qual é a área de um círculo de raio ${r}?`, `$${r * r}\\pi$`, [`$${2 * r}\\pi$`, `$${r}\\pi$`, `$${4 * r * r}\\pi$`], "$A=\\pi r^2$"); },
    () => Q( tr("$\\pi$ é um número…"),  tr("irracional"), [ tr("inteiro"),  tr("racional, igual a 22/7"),  tr("com dízima periódica")],  tr("A dízima de π nunca acaba nem se repete.")),
  ]
});

/* ===== e ===== */
tema({
  id: "e", group:  tr("Trigonometria e números"), title:  tr("O número e"), sub:  tr("Crescimento contínuo"), sym: "e",
  intro: tr.raw`<p class="idea">Tens 1 € a render 100 % ao ano. Se os juros entram uma vez, ficas com 2 €. Duas vezes (50 % + 50 %), 2,25 €. Todos os dias, 2,7146 €. A cada instante, o limite é $e$.</p>
<div class="formula">$e=\lim_{n\to\infty}\left(1+\dfrac1n\right)^{n}\approx 2{,}718281828\ldots$</div>
<ul><li>É irracional, como $\pi$.</li><li>A função $e^x$ é especial: <strong>é a sua própria derivada</strong>. O declive em cada ponto é igual à altura.</li><li>$\ln x$ é o logaritmo de base $e$.</li><li>Também: $e=1+\frac1{1!}+\frac1{2!}+\frac1{3!}+\cdots$</li></ul>`,
  lab(host) {
    const out = el(`<div class="formula"></div>`), g = el(`<div></div>`); let plot, v;
    const up = () => {
      const n = v.n, val = (1 + 1 / n) ** n;
      out.innerHTML = `$\\left(1+\\frac{1}{${n}}\\right)^{${n}}=${T(val, 6)}\\qquad e=${T(Math.E, 6)}$`; tex(out);
      plot.set({ fns: [{ f: x => x >= 1 ? (1 + 1 / x) ** x : NaN }, dashed(() => Math.E)], points: n <= 60 ? [pt(n, val)] : [] });
    };
    host.appendChild(out); v = sliders(host, [["n",  tr("n (vezes por ano)"), 1, 1000, 1, 2]], up); host.appendChild(g); plot = new Plot(g, { span: 64, cx: 28, cy: 2, label:  tr("Aproximação ao número e") }); plot.opt.free = true; plot.home.spanY = plot.view.spanY = 4; up();
  },
  example: {
    fields: [["c",  tr("Capital (€)"), "1000"], ["r",  tr("Taxa anual (%)"), "5"], ["t",  tr("Anos"), "10"]],
    rand: () => ({ c: String(pick([500, 1000, 5000])), r: String(rint(2, 10)), t: String(rint(2, 20)) }),
    make({ c, r, t }) {
      const i = r / 100, a = c * (1 + i) ** t, m = c * (1 + i / 12) ** (12 * t), k = c * Math.exp(i * t);
      return { steps: [ tr`Capital ${fmt(c)} €, taxa ${fmt(r)} % ao ano, durante ${fmt(t)} anos.`,  tr`Juros anuais: $C(1+r)^t\\approx ${T(a, 2)}$ €.`,  tr`Juros mensais: $C\\left(1+\\frac{r}{12}\\right)^{12t}\\approx ${T(m, 2)}$ €.`,  tr`Juros contínuos: $C\\,e^{rt}\\approx ${T(k, 2)}$ €. É o limite quando se capitaliza cada vez mais vezes.`] };
    }
  },
  quiz: [
    () => Q( tr("Qual é a derivada de $e^x$?"), "$e^x$", ["$x\\,e^{x-1}$", "$\\ln x$", "$1$"],  tr("É a propriedade que torna $e$ tão especial.")),
    () => { const k = rint(2, 9); return QN( tr`Quanto é $\\ln(e^{${k}})$?`, k, [1, k * 2, k - 1],  tr("O logaritmo natural desfaz a exponencial de base $e$.")); },
    () => Q( tr("Qual é o valor aproximado de $e$?"), num("2,718"), [num("3,141"), num("1,618"), num("1,414")],  tr("π ≈ 3,141, número de ouro ≈ 1,618, √2 ≈ 1,414.")),
    () => Q( tr("Quanto é $e^0$?"), "1", ["0", "e",  tr("Não existe")],  tr("Qualquer número diferente de zero elevado a 0 dá 1."))
  ]
});

/* ===== Complexos ===== */
const cx = (a, b) => !b ? T(a) : `${a ? T(a) + (b < 0 ? " - " : " + ") : b < 0 ? "-" : ""}${Math.abs(b) === 1 ? "" : T(Math.abs(b))}i`;
const arrows = list => api => list.forEach(([a, b, col, label]) => {
  const c = api.ctx, x0 = api.X(0), y0 = api.Y(0), x1 = api.X(a), y1 = api.Y(b), t = Math.atan2(y1 - y0, x1 - x0);
  api.line(x0, y0, x1, y1, css(col), 3); c.beginPath(); c.moveTo(x1, y1); c.lineTo(x1 - 11 * Math.cos(t - .4), y1 - 11 * Math.sin(t - .4)); c.lineTo(x1 - 11 * Math.cos(t + .4), y1 - 11 * Math.sin(t + .4)); c.fillStyle = css(col); c.fill();
  c.textAlign = "left"; c.textBaseline = "bottom"; c.fillText(label, x1 + 6, y1 - 3);
});
tema({
  id: "complexos", group:  tr("Trigonometria e números"), title:  tr("Números complexos"), sub:  tr("Para além da reta real"), sym: "i",
  intro: tr.raw`<p class="idea">Que número ao quadrado dá −1? Nenhum na reta real. Imagina que os números vivem num <strong>plano</strong>: multiplicar por $i$ é <strong>rodar 90°</strong>. Rodar duas vezes é virar ao contrário, ou seja, multiplicar por −1.</p>
<div class="formula">$i^2=-1\qquad z=a+bi$</div>
<ul><li>$a$ é a parte real (eixo horizontal); $b$ a parte imaginária (eixo vertical).</li><li><strong>Soma</strong>: parte com parte. <strong>Produto</strong>: distributiva, lembrando que $i^2=-1$.</li><li><strong>Conjugado</strong>: $\bar z=a-bi$ (reflexo no eixo real).</li><li><strong>Módulo</strong>: $|z|=\sqrt{a^2+b^2}$. <strong>Argumento</strong>: o ângulo com o eixo real.</li><li>Ao multiplicar, os módulos multiplicam-se e os ângulos somam-se.</li><li>Forma polar: $z=|z|e^{i\theta}$. Daí a célebre identidade $e^{i\pi}+1=0$.</li></ul>`,
  lab(host) {
    const out = el(`<div class="formula"></div>`), g = el(`<div></div>`); let plot, v;
    const up = () => {
      const { a, b, c, d, op } = v, r = op === 1 ? [a + c, b + d] : [a * c - b * d, a * d + b * c];
      out.innerHTML = `$z=${cx(a, b)}\\quad w=${cx(c, d)}\\quad ${op === 1 ? "z+w" : "z\\cdot w"}=${cx(...r)}$<br>$|z|=${T(Math.hypot(a, b), 2)},\\ \\arg z=${T(Math.atan2(b, a) * 180 / Math.PI, 1)}^\\circ$`; tex(out);
      plot.set({ over: arrows([[a, b, "--blue", "z"], [c, d, "--green", "w"], [r[0], r[1], "--coral", op === 1 ? "z+w" : "z·w"]]) });
    };
    host.appendChild(out); v = sliders(host, [["a",  tr("z: parte real"), -5, 5, 1, 3], ["b",  tr("z: parte imaginária"), -5, 5, 1, 1], ["c",  tr("w: parte real"), -5, 5, 1, 0], ["d",  tr("w: parte imaginária"), -5, 5, 1, 1], ["op",  tr("Operação: 1 soma, 2 produto"), 1, 2, 1, 2]], up);
    host.appendChild(g); plot = new Plot(g, { span: 14, fitY: 12, height: 380, label:  tr("Plano complexo") }); up();
  },
  example: {
    fields: [["a", "z: real", "2"], ["b",  tr("z: imaginária"), "3"], ["c", "w: real", "1"], ["d",  tr("w: imaginária"), "-1"]],
    rand: () => ({ a: String(rint(-5, 5)), b: String(rnz(-5, 5)), c: String(rnz(-5, 5)), d: String(rnz(-5, 5)) }),
    make({ a, b, c, d }) {
      const den = c * c + d * d;
      return { steps: [`$z=${cx(a, b)}$ e $w=${cx(c, d)}$.`, `Soma: $z+w=${cx(a + c, b + d)}$.`, `Produto: $(${cx(a, b)})(${cx(c, d)})=${cx(a * c - b * d, a * d + b * c)}$, usando $i^2=-1$.`, den ?  tr`Quociente: multiplicamos em cima e em baixo pelo conjugado $\\bar w=${cx(c, -d)}$: $\\dfrac{z}{w}\\approx ${cx(+((a * c + b * d) / den).toFixed(3), +((b * c - a * d) / den).toFixed(3))}$.` :  tr("Não se pode dividir por zero."),  tr`Módulo de $z$: $\\sqrt{${P(a)}^2+${P(b)}^2}\\approx ${T(Math.hypot(a, b))}$.`], over: arrows([[a, b, "--blue", "z"], [c, d, "--green", "w"], [a + c, b + d, "--coral", "z+w"]]) };
    }
  },
  quiz: [
    () => { const k = rint(2, 30), r = ["1", "i", "-1", "-i"][k % 4]; return Q( tr`Quanto é $i^{${k}}$?`, `$${r}$`, ["$1$", "$i$", "$-1$", "$-i$"],  tr`As potências repetem-se de 4 em 4, e o resto de ${k} a dividir por 4 é ${k % 4}.`); },
    () => { const a = rnz(-5, 5), b = rnz(-5, 5), c = rnz(-5, 5), d = rnz(-5, 5); return Q( tr`Quanto é $(${cx(a, b)})+(${cx(c, d)})$?`, `$${cx(a + c, b + d)}$`, [`$${cx(a - c, b - d)}$`, `$${cx(a + d, b + c)}$`, `$${cx(a * c, b * d)}$`, `$${cx(a + c + 1, b + d)}$`],  tr("Somam-se as partes reais e as imaginárias.")); },
    () => { const [a, b, m] = pick([[3, 4, 5], [6, 8, 10], [5, 12, 13]]); return QN( tr`Qual é o módulo de $${cx(a, -b)}$?`, m, [a + b, b - a, a * a + b * b], `$\\sqrt{${a}^2+${b}^2}=${m}$`); },
    () => { const n = rint(2, 7); return Q( tr`Quais são as soluções de $x^2=-${n * n}$?`, `$\\pm ${n}i$`, [`$\\pm ${n}$`, `$${n * n}i$`,  tr("Não existem, nem nos complexos")], `$(${n}i)^2=-${n * n}$`); }
  ]
});

/* ===== Limites ===== */
tema({
  id: "limites", group:  tr("Cálculo"), title:  tr("Limites"), sub:  tr("Aproximar sem tocar"), sym: "lim",
  intro: tr.raw`<p class="idea">Andas metade do caminho até à porta, depois metade do que falta, e assim por diante. Nunca “chegas” em número finito de passos, mas sabes bem para onde vais. Isso é um <strong>limite</strong>.</p>
<div class="formula">$\lim_{x\to a}f(x)=L$</div>
<p>Lê-se: quando $x$ se aproxima de $a$, $f(x)$ aproxima-se de $L$. A função nem precisa de existir em $a$.</p>
<div class="formula">$\lim_{x\to1}\dfrac{x^2-1}{x-1}=\lim_{x\to1}(x+1)=2$</div>
<p>Os limites são a base das derivadas e dos integrais.</p>`,
  lab(host) {
    const L = [["\\dfrac{x^2-1}{x-1}", x => (x * x - 1) / (x - 1), 1, 2], ["\\dfrac{\\sin x}{x}", x => Math.sin(x) / x, 0, 1], ["\\dfrac{x^2-4}{x-2}", x => (x * x - 4) / (x - 2), 2, 4], ["\\dfrac{e^x-1}{x}", x => (Math.exp(x) - 1) / x, 0, 1]];
    fnLab(host, [["k",  tr("Exemplo (1 a 4)"), 1, 4, 1, 1], ["d",  tr("Distância ao ponto (10 elevado a −d)"), 0, 5, 1, 1]], ({ k, d }) => {
      const [t, f, a, l] = L[k - 1], h = 10 ** -d;
      return { eq: `\\lim_{x\\to ${a}} ${t}=${l}`, fns: [{ f }], points: [{ x: a, y: l, hollow: true }, pt(a - h, f(a - h), ""), pt(a + h, f(a + h), "")],
        facts: [[ tr("Pela esquerda"), `$f(${T(a - h, 5)})\\approx ${T(f(a - h), 6)}$`], [ tr("Pela direita"), `$f(${T(a + h, 5)})\\approx ${T(f(a + h), 6)}$`], [ tr("Bolinha aberta"),  tr("a função não existe ali")]] };
    }, { span: 10 });
  },
  example: {
    fields: [["f",  tr("Função f(x)"), "(x^2-9)/(x-3)", "expr"], ["a",  tr("x tende para"), "3"]],
    rand: () => { const a = rnz(-4, 4); return { f: `(x^2-${a * a})/(x-(${a}))`, a: String(a) }; },
    make({ f, a }) {
      const g = compile(f); const rows = [.1, .01, .001, .0001].map(h => `<tr><td>${fmt(a - h, 4)}</td><td>${fmt(g(a - h), 5)}</td><td>${fmt(a + h, 4)}</td><td>${fmt(g(a + h), 5)}</td></tr>`).join("");
      const l = g(a - 1e-6), r = g(a + 1e-6), same = isFinite(l) && isFinite(r) && Math.abs(l - r) < 1e-3 * (1 + Math.abs(l)) && Math.abs(l) < 1e4;
      return { steps: [ tr`Aproximamo-nos de $x=${T(a)}$ pelos dois lados.`, `<div class="tablewrap"><table><tr><th>x (esq.)</th><th>f(x)</th><th>x (dir.)</th><th>f(x)</th></tr>${rows}</table></div>`, same ?  tr`Os dois lados aproximam-se do mesmo valor: a estimativa numérica do limite é $${T((l + r) / 2, 3)}$.` :  tr("Os dois lados não se aproximam de um mesmo número finito, por isso o limite não parece existir (ou é infinito).")], fns: [{ f: g }], points: same ? [{ x: a, y: (l + r) / 2, hollow: true }] : [] };
    }
  },
  quiz: [
    () => { const a = rnz(-6, 6); return QN(`$\\lim_{x\\to ${a}}\\dfrac{x^2-${a * a}}{x ${S(-a)}}$`, 2 * a, [0, a, a * a],  tr`Simplifica para $x ${S(a)}$.`); },
    () => { const a = rnz(-4, 4), b = rint(-5, 5), x = rint(-3, 3); return QN(`$\\lim_{x\\to ${x}}(${poly([a, b])})$`, a * x + b, [a + b, x, b],  tr("Numa função contínua basta substituir.")); },
    () => Q("$\\lim_{x\\to+\\infty}\\dfrac1x$", "$0$", ["$1$", "$+\\infty$",  tr("Não existe")],  tr("Dividir 1 por números cada vez maiores dá valores cada vez mais perto de 0.")),
    () => { const a = rint(2, 9), b = rint(2, 5); return Q(`$\\lim_{x\\to+\\infty}\\dfrac{${a * b}x+1}{${b}x-3}$`, `$${a}$`, ["$0$", "$+\\infty$", `$${a * b}$`],  tr("Manda o quociente dos termos de maior grau.")); }
  ]
});

/* ===== Derivadas ===== */
tema({
  id: "derivadas", group:  tr("Cálculo"), title:  tr("Derivadas"), sub:  tr("Velocidade de variação"), sym: "f ′",
  intro: tr.raw`<p class="idea">O velocímetro do carro não te diz a média da viagem: diz quão depressa a posição está a mudar <strong>agora</strong>. Isso é a derivada: o <strong>declive da reta tangente</strong>.</p>
<div class="formula">$f'(x)=\lim_{h\to0}\dfrac{f(x+h)-f(x)}{h}$</div>
<ul><li>$f'(x)\gt0$: a função sobe. $f'(x)\lt0$: desce. $f'(x)=0$: possível máximo ou mínimo.</li></ul>
<h3>Regras principais</h3><div class="tablewrap"><table>
<tr><th>função</th><th>derivada</th></tr><tr><td>$k$</td><td>$0$</td></tr><tr><td>$x^n$</td><td>$n\,x^{n-1}$</td></tr><tr><td>$e^x$</td><td>$e^x$</td></tr><tr><td>$\ln x$</td><td>$1/x$</td></tr><tr><td>$\sin x$</td><td>$\cos x$</td></tr><tr><td>$\cos x$</td><td>$-\sin x$</td></tr><tr><td>$u\,v$</td><td>$u'v+uv'$</td></tr><tr><td>$u/v$</td><td>$(u'v-uv')/v^2$</td></tr><tr><td>$f(g(x))$</td><td>$f'(g(x))\,g'(x)$</td></tr></table></div>`,
  lab(host) {
    const L = [["x^2/2", x => x * x / 2], ["x^3/4 - x^2", x => x ** 3 / 4 - x * x], ["\\sin x", Math.sin], ["e^x", Math.exp]];
    fnLab(host, [["k",  tr("Função (1 a 4)"), 1, 4, 1, 1], ["a",  tr("Ponto x = a"), -4, 4, .25, 1], ["h",  tr("Distância h (secante → tangente)"), .01, 3, .01, 2]], ({ k, a, h }) => {
      const [t, f] = L[k - 1], m = (f(a + h) - f(a)) / h, d = deriv(f, a);
      return { eq: `f(x)=${t}\\qquad \\dfrac{f(a+h)-f(a)}{h}=${T(m)}\\quad\\to\\quad f'(a)=${T(d)}`,
        fns: [{ f }, { f: x => f(a) + m * (x - a), color: "--muted", dash: [5, 4], width: 1.6 }, { f: x => f(a) + d * (x - a), color: "--blue", width: 1.8 }, { f: x => deriv(f, x), color: "--green", width: 1.6 }], points: [pt(a, f(a), "A"), pt(a + h, f(a + h), "B")],
        facts: [[ tr("Azul"),  tr("tangente em A")], [ tr("Tracejado"),  tr("secante AB")], [ tr("Verde"),  tr("a função derivada $f'$")], [ tr("Aqui a função"), d > .001 ?  tr("está a subir") : d < -.001 ?  tr("está a descer") :  tr("está plana")]] };
    });
  },
  example: {
    fields: [["a",  tr("a (de ax³)"), "1"], ["b",  tr("b (de bx²)"), "-3"], ["c",  tr("c (de cx)"), "0"], ["d", "d", "2"], ["x",  tr("Ponto x"), "1"]],
    rand: () => ({ a: String(rint(-2, 2)), b: String(rnz(-4, 4)), c: String(rint(-5, 5)), d: String(rint(-5, 5)), x: String(rint(-3, 3)) }),
    make({ a, b, c, d, x }) {
      const f = t => ((a * t + b) * t + c) * t + d, df = t => (3 * a * t + 2 * b) * t + c, m = df(x);
      return { steps: [`$f(x)=${poly([a, b, c, d])}$.`,  tr`Derivamos termo a termo com $(x^n)'=n x^{n-1}$: $f'(x)=${poly([3 * a, 2 * b, c])}$.`,  tr`No ponto $x=${T(x)}$: $f'(${T(x)})=${T(m)}$.`,  tr`Reta tangente: $y=${T(m)}(x ${S(-x)}) ${S(f(x))}$.`], fns: [{ f }, { f: t => f(x) + m * (t - x), color: "--blue" }, { f: df, color: "--green", width: 1.6 }], points: [pt(x, f(x))] };
    }
  },
  quiz: [
    () => { const a = rnz(-6, 6), n = rint(2, 5), F = (c, e) => `$${poly([c, ...Array(e).fill(0)])}$`; return Q( tr`Qual é a derivada de $${poly([a, ...Array(n).fill(0)])}$?`, F(a * n, n - 1), [F(a, n - 1), F(a * n, n), F(a * (n - 1), n - 1), F(a * n + 1, n - 1)],  tr("O expoente passa a multiplicar e baixa uma unidade.")); },
    () => { const a = rnz(-4, 4), b = rnz(-6, 6), x = rint(-3, 3); return QN( tr`Se $f(x)=${poly([a, b, 0])}$, quanto é $f'(${x})$?`, 2 * a * x + b, [a * x * x + b * x, a * x + b, 2 * a * x], `$f'(x)=${poly([2 * a, b])}$`); },
    () => Q( tr("Qual é a derivada de $\\sin x$?"), "$\\cos x$", ["$-\\cos x$", "$-\\sin x$", "$\\tan x$"],  tr("Onde o seno está mais inclinado, o cosseno vale ±1.")),
    () => { const a = rnz(-6, 6); return QN( tr`Em que ponto é horizontal a tangente a $f(x)=${poly([1, -2 * a, 1])}$?`, a, [-a, 2 * a, 0], `$f'(x)=${poly([2, -2 * a])}=0$`); },
    () => { const k = rint(2, 7); return Q( tr`Qual é a derivada de $\\sin(${k}x)$?`, `$${k}\\cos(${k}x)$`, [`$\\cos(${k}x)$`, `$-${k}\\cos(${k}x)$`, `$${k}\\sin(x)$`],  tr("Regra da cadeia: multiplica pela derivada do que está dentro.")); }
  ]
});

/* ===== Integrais ===== */
const rects = (f, a, b, n) => api => {
  const c = api.ctx, w = (b - a) / n; c.fillStyle = css("--blue"); c.strokeStyle = css("--blue"); c.lineWidth = 1;
  for (let i = 0; i < n; i++) { const x = a + i * w, y = f(x + w / 2); if (!isFinite(y)) continue; const L = api.X(x), R = api.X(x + w), Y = api.Y(y), Z = api.Y(0); c.globalAlpha = y >= 0 ? .25 : .12; c.fillRect(L, Math.min(Y, Z), R - L, Math.abs(Z - Y)); c.globalAlpha = .8; c.strokeRect(L, Math.min(Y, Z), R - L, Math.abs(Z - Y)); }
  c.globalAlpha = 1;
};
tema({
  id: "integrais", group:  tr("Cálculo"), title:  tr("Integrais"), sub:  tr("Somar fatias, obter áreas"), sym: "∫",
  intro: tr.raw`<p class="idea">Para saber a área sob uma curva, corta-a em tiras finas, quase retângulos, e soma-as. Quanto mais finas, mais exato. O <strong>integral</strong> é essa soma no limite.</p>
<div class="formula">$\displaystyle\int_a^b f(x)\,dx=F(b)-F(a)\qquad\text{com }F'=f$</div>
<p>Este é o <strong>Teorema Fundamental do Cálculo</strong>: integrar é o contrário de derivar. $F$ chama-se <strong>primitiva</strong>.</p>
<ul><li>Área abaixo do eixo conta como negativa.</li><li>$\int x^n\,dx=\dfrac{x^{n+1}}{n+1}+C\quad(n\ne-1)$</li><li>$\int \frac1x dx=\ln|x|+C$, $\int e^x dx=e^x+C$</li><li>$\int\cos x\,dx=\sin x+C$, $\int\sin x\,dx=-\cos x+C$</li></ul>`,
  lab(host) {
    const L = [["x^2/4", x => x * x / 4], ["\\sin x", Math.sin], ["x^3/4 - x", x => x ** 3 / 4 - x], ["e^{x/2}", x => Math.exp(x / 2)]];
    fnLab(host, [["k",  tr("Função (1 a 4)"), 1, 4, 1, 1], ["a",  tr("Início a"), -5, 5, .5, 0], ["b",  tr("Fim b"), -5, 5, .5, 3], ["n",  tr("Número de retângulos"), 1, 100, 1, 6]], ({ k, a, b, n }) => {
      const [t, f] = L[k - 1], w = (b - a) / n; let s = 0; for (let i = 0; i < n; i++) s += f(a + (i + .5) * w) * w;
      const exact = simpson(f, a, b);
      return { eq: `\\int_{${T(a)}}^{${T(b)}} ${t}\\,dx\\approx ${T(exact, 4)}`, fns: [{ f }], under: rects(f, a, b, n),
        facts: [[ tr("Soma dos retângulos"), `$${T(s, 4)}$`], [ tr("Valor do integral"), `$${T(exact, 4)}$`], [ tr("Erro"), `$${T(Math.abs(s - exact), 4)}$`]] };
    }, { span: 12, cy: 1 });
  },
  example: {
    fields: [["n",  tr("Expoente n (de k·xⁿ)"), "2"], ["k",  tr("Coeficiente k"), "3"], ["a",  tr("De a"), "0"], ["b",  tr("Até b"), "2"]],
    rand: () => ({ n: String(rint(1, 3)), k: String(rint(1, 6)), a: String(rint(-2, 0)), b: String(rint(1, 3)) }),
    make({ n, k, a, b }) {
      if (!Number.isInteger(n) || n < 0 || n > 6) throw new Error( tr("Usa um expoente inteiro entre 0 e 6."));
      const f = x => k * x ** n, F = x => k * x ** (n + 1) / (n + 1);
      return { steps: [`Calculamos $\\int_{${T(a)}}^{${T(b)}} ${n ? poly([k, ...Array(n).fill(0)]) : T(k)}\\,dx$.`, `Primitiva: $F(x)=\\dfrac{${T(k)}\\,x^{${n + 1}}}{${n + 1}}$.`, `$F(${T(b)})=${T(F(b))}$ e $F(${T(a)})=${T(F(a))}$.`, `Resultado: $F(b)-F(a)=${T(F(b) - F(a))}$.`], fns: [{ f }], under: rects(f, a, b, 60) };
    }
  },
  quiz: [
    () => { const n = rint(2, 5); return Q( tr`Qual é uma primitiva de $x^{${n}}$?`, `$\\frac{x^{${n + 1}}}{${n + 1}}$`, [`$${n}x^{${n - 1}}$`, `$x^{${n + 1}}$`, `$\\frac{x^{${n + 1}}}{${n}}$`],  tr("Sobe o expoente e divide pelo novo expoente.")); },
    () => { const b = rint(2, 6); return QN(`$\\int_0^{${b}} 2x\\,dx$`, b * b, [2 * b, b * b / 2, 2 * b * b], `$[x^2]_0^{${b}}=${b * b}$`); },
    () => { const k = rint(2, 8), a = rint(0, 3), b = a + rint(2, 5); return QN(`$\\int_{${a}}^{${b}} ${k}\\,dx$`, k * (b - a), [k * b, k, b - a],  tr("É a área de um retângulo.")); },
    () => Q( tr("Quanto é $\\int_{-2}^{2} x^3\\,dx$?"), "$0$", ["$8$", "$4$", "$16$"],  tr("As áreas positiva e negativa são iguais e cancelam-se."), { fns: [{ f: x => x ** 3 }], span: 14 })
  ]
});
