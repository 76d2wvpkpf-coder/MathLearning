"use strict";
/* ===== Programação: assembly, C e C++ ===== */
const G_PROG = L("Programação", "Programming", "Programación");

/* um subconjunto de ARM64, interpretado aqui mesmo */
function montar(src) {
  const code = [], labels = {};
  src.split("\n").forEach((raw, n) => {
    let s = raw.replace(/(\/\/|;).*$/, "").trim().toLowerCase();
    const m = s.match(/^([a-z_]\w*):/); if (m) { labels[m[1]] = code.length; s = s.slice(m[0].length).trim(); }
    if (s) { const [op, ...rest] = s.split(/[\s,]+/); code.push({ op, args: rest, line: n }); }
  });
  return { code, labels };
}
function maquina(src) {
  const { code, labels } = montar(src), x = Array(8).fill(0);
  const st = { x, pc: 0, cmp: 0, steps: 0, code, done: !code.length };
  const erro = (i, msg) => { throw new Error(L(`Linha ${i.line + 1}: ${msg[0]}`, `Line ${i.line + 1}: ${msg[1]}`, `Línea ${i.line + 1}: ${msg[2]}`)); };
  st.step = () => {
    if (st.done) return;
    const i = code[st.pc], a = i.args;
    const reg = s => { const m = /^x([0-7])$/.exec(s || ""); if (!m) erro(i, ["usa registos x0 a x7.", "use registers x0 to x7.", "usa registros x0 a x7."]); return +m[1]; };
    const val = s => /^#?-?\d+$/.test(s || "") ? +s.replace("#", "") : x[reg(s)];
    const jump = l => { if (!(l in labels)) erro(i, ["etiqueta desconhecida.", "unknown label.", "etiqueta desconocida."]); st.pc = labels[l]; };
    let next = st.pc + 1; st.pc = next;
    const bin = { add: (p, q) => p + q, sub: (p, q) => p - q, mul: (p, q) => p * q, sdiv: (p, q) => q ? Math.trunc(p / q) : 0, and: (p, q) => Number(BigInt(p) & BigInt(q)), orr: (p, q) => Number(BigInt(p) | BigInt(q)), eor: (p, q) => Number(BigInt(p) ^ BigInt(q)), lsl: (p, q) => p * 2 ** q, lsr: (p, q) => Math.floor(p / 2 ** q) };
    const conds = { "b.eq": st.cmp === 0, "b.ne": st.cmp !== 0, "b.lt": st.cmp < 0, "b.le": st.cmp <= 0, "b.gt": st.cmp > 0, "b.ge": st.cmp >= 0 };
    if (i.op === "mov") x[reg(a[0])] = val(a[1]);
    else if (bin[i.op]) x[reg(a[0])] = bin[i.op](val(a[1]), val(a[2]));
    else if (i.op === "cmp") st.cmp = Math.sign(val(a[0]) - val(a[1]));
    else if (i.op === "b") jump(a[0]);
    else if (i.op in conds) { if (conds[i.op]) jump(a[0]); }
    else if (i.op === "ret") st.pc = code.length;
    else erro(i, [`instrução «${i.op}» desconhecida.`, `unknown instruction “${i.op}”.`, `instrucción «${i.op}» desconocida.`]);
    if (x.some(v => !Number.isSafeInteger(v))) erro(i, ["o número ficou demasiado grande.", "the number became too large.", "el número es demasiado grande."]);
    st.steps++; st.done = st.pc >= code.length || st.steps >= 2000;
  };
  return st;
}
const SOMA_ASM = n => `        mov x0, #0        // soma = 0
        mov x1, #1        // i = 1
ciclo:  cmp x1, #${n}
        b.gt fim
        add x0, x0, x1    // soma += i
        add x1, x1, #1    // i++
        b ciclo
fim:    ret`;

pagina({
  id: "assembly", group: G_PROG, sym: "mov",
  title: "Assembly (ARM64)",
  sub: L("Registos, instruções e saltos", "Registers, instructions and branches", "Registros, instrucciones y saltos"),
  lab(host) {
    const box = el(`<div><p>${L("Escreve um programa e executa-o instrução a instrução. Há os registos x0 a x7.", "Write a program and run it one instruction at a time. Registers x0 to x7 are available.", "Escribe un programa y ejecútalo instrucción a instrucción. Hay registros x0 a x7.")}</p><textarea class="codigo" rows="9" spellcheck="false" autocapitalize="off" autocomplete="off" autocorrect="off"></textarea><div class="row"><button type="button" class="primary passo">${L("Passo", "Step", "Paso")}</button><button type="button" class="tudo">${L("Executar", "Run", "Ejecutar")}</button><button type="button" class="reset">${L("Recomeçar", "Restart", "Reiniciar")}</button></div><p class="error" role="alert"></p><pre class="codigo vista"></pre><div class="facts"></div></div>`);
    host.appendChild(box);
    const ta = box.querySelector("textarea"), view = box.querySelector(".vista"), info = box.querySelector(".facts"), err = box.querySelector(".error");
    ta.value = SOMA_ASM(5);
    let m;
    const show = () => {
      const cur = m.done ? -1 : m.code[m.pc].line;
      view.innerHTML = ta.value.split("\n").map((l, i) => i === cur ? `<mark>${esc(l)}</mark>` : esc(l)).join("\n");
      facts(info, [...m.x.map((v, i) => [`x${i}`, String(v)]), [L("Comparação", "Compare flag", "Comparación"), ["<", "=", ">"][m.cmp + 1]], [L("Instruções", "Instructions", "Instrucciones"), String(m.steps)]]);
    };
    const reset = () => { err.textContent = ""; m = maquina(ta.value); show(); };
    const go = all => { try { do m.step(); while (all && !m.done); err.textContent = m.steps >= 2000 ? L("Parei ao fim de 2000 instruções: há um ciclo infinito?", "Stopped after 2000 instructions: an infinite loop?", "Parado tras 2000 instrucciones: ¿un bucle infinito?") : ""; show(); } catch (e) { err.textContent = e.message; } };
    box.querySelector(".passo").onclick = () => go(false); box.querySelector(".tudo").onclick = () => go(true); box.querySelector(".reset").onclick = reset;
    ta.oninput = reset; reset();
  },
  example: {
    fields: [["n", "n", "4"]],
    rand: () => ({ n: String(rint(2, 8)) }),
    make({ n }) {
      inteiro(n, 1, 100, "n");
      const m = maquina(SOMA_ASM(n)); while (!m.done) m.step();
      return { steps: [
        L("Programa que soma os inteiros de 1 a n:", "A program adding the integers from 1 to n:", "Programa que suma los enteros de 1 a n:") + C(SOMA_ASM(n)),
        L("<code>mov</code> põe um valor num registo: a soma fica em x0 e o contador em x1.", "<code>mov</code> puts a value in a register: the sum goes in x0 and the counter in x1.", "<code>mov</code> pone un valor en un registro: la suma va en x0 y el contador en x1."),
        L(`<code>cmp</code> compara x1 com ${n}; <code>b.gt</code> salta para o fim quando x1 é maior.`, `<code>cmp</code> compares x1 with ${n}; <code>b.gt</code> jumps to the end when x1 is greater.`, `<code>cmp</code> compara x1 con ${n}; <code>b.gt</code> salta al final cuando x1 es mayor.`),
        L(`Depois de ${m.steps} instruções executadas, x0 = <strong>${m.x[0]}</strong>.`, `After ${m.steps} executed instructions, x0 = <strong>${m.x[0]}</strong>.`, `Tras ${m.steps} instrucciones ejecutadas, x0 = <strong>${m.x[0]}</strong>.`)
      ] };
    }
  },
  quiz: [
    () => { const a = rint(2, 9), b = rint(2, 9), c = rint(1, 9); return QN(L(`Que valor fica em x0?`, `What value ends up in x0?`, `¿Qué valor queda en x0?`) + C(`mov x1, #${a}\nmov x2, #${b}\nmul x0, x1, x2\nadd x0, x0, #${c}`), a * b + c, [a + b + c, a * (b + c), a * b], `$${a}\\cdot ${b}+${c}=${a * b + c}$`); },
    () => { const a = rint(1, 12), k = rint(1, 3); return QN(L("Que valor fica em x0?", "What value ends up in x0?", "¿Qué valor queda en x0?") + C(`mov x0, #${a}\nlsl x0, x0, #${k}`), a * 2 ** k, [a * k, a + k, a * 10 ** k], L(`Deslocar ${k} bits à esquerda multiplica por $2^{${k}}$.`, `Shifting left by ${k} bits multiplies by $2^{${k}}$.`, `Desplazar ${k} bits a la izquierda multiplica por $2^{${k}}$.`)); },
    () => Q(L("Qual instrução salta apenas se os valores comparados forem iguais?", "Which instruction branches only if the compared values are equal?", "¿Qué instrucción salta solo si los valores comparados son iguales?"), "<code>b.eq</code>", ["<code>b</code>", "<code>b.ne</code>", "<code>cmp</code>"], L("<code>eq</code> vem de <em>equal</em>.", "<code>eq</code> stands for equal.", "<code>eq</code> viene de <em>equal</em>.")),
    () => Q(L("O que é um registo?", "What is a register?", "¿Qué es un registro?"), L("Uma pequena memória dentro do processador", "A small storage location inside the processor", "Una pequeña memoria dentro del procesador"), [L("Um ficheiro no disco", "A file on disk", "Un archivo en disco"), L("Uma função da biblioteca", "A library function", "Una función de biblioteca"), L("Uma linha do código-fonte", "A line of source code", "Una línea del código fuente")], L("É o armazenamento mais rápido do computador.", "It is the fastest storage in the computer.", "Es el almacenamiento más rápido del ordenador."))
  ]
},
D(L("Linguagem assembly", "Assembly language", "Lenguaje ensamblador"), L("É a representação legível das instruções que o processador executa. Cada arquitetura (ARM64, x86-64, RISC-V) tem a sua. Esta página usa um subconjunto de ARM64, a arquitetura dos Mac recentes e do iPhone.", "It is the readable form of the instructions the processor executes. Each architecture (ARM64, x86-64, RISC-V) has its own. This page uses a subset of ARM64, the architecture of recent Macs and the iPhone.", "Es la forma legible de las instrucciones que ejecuta el procesador. Cada arquitectura (ARM64, x86-64, RISC-V) tiene la suya. Esta página usa un subconjunto de ARM64, la arquitectura de los Mac recientes y del iPhone.")) +
H(L("Conceitos", "Concepts", "Conceptos"), L("<strong>Registos</strong>: x0–x30, de 64 bits.", "<strong>Registers</strong>: x0–x30, 64 bits each.", "<strong>Registros</strong>: x0–x30, de 64 bits."), L("<strong>Memória</strong>: lê-se com <code>ldr</code> e escreve-se com <code>str</code>.", "<strong>Memory</strong>: read with <code>ldr</code>, written with <code>str</code>.", "<strong>Memoria</strong>: se lee con <code>ldr</code> y se escribe con <code>str</code>."), L("<strong>Flags</strong>: <code>cmp</code> guarda o resultado da comparação, usado pelos saltos condicionais.", "<strong>Flags</strong>: <code>cmp</code> records the comparison result, used by conditional branches.", "<strong>Flags</strong>: <code>cmp</code> guarda el resultado de la comparación, usado por los saltos condicionales."), L("<strong>Pilha</strong>: zona de memória para chamadas de funções (<code>sp</code>).", "<strong>Stack</strong>: memory area for function calls (<code>sp</code>).", "<strong>Pila</strong>: zona de memoria para las llamadas a funciones (<code>sp</code>).")),
table([L("Instrução", "Instruction", "Instrucción"), L("Efeito", "Effect", "Efecto")], [["<code>mov x0, #5</code>", "x0 = 5"], ["<code>add x0, x1, x2</code>", "x0 = x1 + x2"], ["<code>sub / mul / sdiv</code>", "− × ÷"], ["<code>lsl x0, x1, #2</code>", "x0 = x1 · 4"], ["<code>and / orr / eor</code>", "AND, OR, XOR"], ["<code>cmp x0, x1</code>", L("compara", "compares", "compara")], ["<code>b, b.eq, b.ne, b.lt, b.gt</code>", L("saltos", "branches", "saltos")], ["<code>bl / ret</code>", L("chama / regressa", "call / return", "llama / regresa")]]) +
M(L("Do C ao assembly", "From C to assembly", "De C a ensamblador"), L("O pré-processador trata os <code>#include</code> e <code>#define</code>.", "The preprocessor handles <code>#include</code> and <code>#define</code>.", "El preprocesador trata los <code>#include</code> y <code>#define</code>."), L("O compilador traduz C em assembly.", "The compiler translates C into assembly.", "El compilador traduce C a ensamblador."), L("O assembler gera código máquina e o linker junta as peças num executável.", "The assembler produces machine code and the linker joins the pieces into an executable.", "El ensamblador genera código máquina y el enlazador une las piezas en un ejecutable.")));

/* programas de exemplo seguidos linha a linha: cada passo é [linha, variáveis, saída] */
function seguidor(host, programs) {
  const box = el(`<div><div class="row">${programs.map((p, i) => `<button type="button" data-p="${i}">${p.name}</button>`).join("")}</div><pre class="codigo"></pre><div class="row"><button type="button" class="back">←</button><button type="button" class="primary next">${L("Passo", "Step", "Paso")}</button><span class="pos"></span></div><div class="facts"></div><p class="note" aria-live="polite"></p></div>`);
  host.appendChild(box);
  let prog, trace, k;
  const show = () => {
    const [line, vars, note] = trace[k];
    box.querySelector("pre").innerHTML = prog.code.split("\n").map((l, i) => i === line ? `<mark>${esc(l) || " "}</mark>` : esc(l)).join("\n");
    box.querySelector(".pos").textContent = `${k + 1} / ${trace.length}`;
    facts(box.querySelector(".facts"), Object.entries(vars).map(([a, b]) => [a, esc(b)]));
    box.querySelector(".note").textContent = note || "";
  };
  const open = i => { prog = programs[i]; trace = prog.trace(); k = 0; box.querySelectorAll("[data-p]").forEach((b, j) => b.classList.toggle("primary", i === j)); show(); };
  box.querySelectorAll("[data-p]").forEach((b, i) => b.onclick = () => open(i));
  box.querySelector(".next").onclick = () => { k = (k + 1) % trace.length; show(); };
  box.querySelector(".back").onclick = () => { k = (k + trace.length - 1) % trace.length; show(); };
  open(0);
}
const C_FACT = n => `#include <stdio.h>

int main(void) {
    int n = ${n};
    long f = 1;
    for (int i = 2; i <= n; i++) {
        f = f * i;
    }
    printf("%d! = %ld\\n", n, f);
    return 0;
}`;
function traceFact(n) {
  const t = [[3, { n }], [4, { n, f: 1 }]]; let f = 1;
  for (let i = 2; i <= n; i++) { t.push([5, { n, f, i }]); f *= i; t.push([6, { n, f, i }]); }
  t.push([8, { n, f }, `${n}! = ${f}`]); return t;
}
const C_PTR = `#include <stdio.h>

void troca(int *a, int *b) {
    int t = *a;
    *a = *b;
    *b = t;
}

int main(void) {
    int x = 3, y = 7;
    troca(&x, &y);
    printf("%d %d\\n", x, y);
}`;
const C_ARR = `#include <stdio.h>

int main(void) {
    int v[4] = {8, 3, 12, 5};
    int max = v[0];
    for (int i = 1; i < 4; i++)
        if (v[i] > max)
            max = v[i];
    printf("%d\\n", max);
}`;

pagina({
  id: "linguagemc", group: G_PROG, sym: "C",
  title: L("Linguagem C", "The C language", "Lenguaje C"),
  sub: L("Tipos, controlo, apontadores e memória", "Types, control flow, pointers and memory", "Tipos, control, punteros y memoria"),
  lab(host) {
    seguidor(host, [
      { name: L("Ciclo", "Loop", "Bucle"), code: C_FACT(5), trace: () => traceFact(5) },
      { name: L("Apontadores", "Pointers", "Punteros"), code: C_PTR, trace: () => [[9, { x: 3, y: 7 }], [10, { x: 3, y: 7 }, L("&x é o endereço de x.", "&x is the address of x.", "&x es la dirección de x.")], [2, { x: 3, y: 7, a: "&x", b: "&y" }], [3, { x: 3, y: 7, a: "&x", b: "&y", t: 3 }, L("*a lê o valor no endereço a.", "*a reads the value at address a.", "*a lee el valor en la dirección a.")], [4, { x: 7, y: 7, a: "&x", b: "&y", t: 3 }], [5, { x: 7, y: 3, a: "&x", b: "&y", t: 3 }], [11, { x: 7, y: 3 }, "7 3"]] },
      { name: L("Vetor", "Array", "Vector"), code: C_ARR, trace: () => { const v = [8, 3, 12, 5], t = [[3, { v: "{8, 3, 12, 5}" }]]; let max = v[0]; t.push([4, { max }]); for (let i = 1; i < 4; i++) { t.push([6, { i, "v[i]": v[i], max }]); if (v[i] > max) { max = v[i]; t.push([7, { i, "v[i]": v[i], max }]); } } t.push([8, { max }, String(max)]); return t; } }
    ]);
  },
  example: {
    fields: [["n", "n", "5"]],
    rand: () => ({ n: String(rint(2, 12)) }),
    make({ n }) {
      inteiro(n, 0, 18, "n");
      let f = 1; for (let i = 2; i <= n; i++) f *= i;
      return { steps: [
        L("Programa que calcula o fatorial:", "A program computing the factorial:", "Programa que calcula el factorial:") + C(C_FACT(n)),
        L("<code>int</code> e <code>long</code> são tipos inteiros; o tipo decide quantos bytes a variável ocupa.", "<code>int</code> and <code>long</code> are integer types; the type decides how many bytes the variable takes.", "<code>int</code> y <code>long</code> son tipos enteros; el tipo decide cuántos bytes ocupa la variable."),
        L(`O ciclo <code>for</code> repete-se ${Math.max(0, n - 1)} vezes.`, `The <code>for</code> loop runs ${Math.max(0, n - 1)} times.`, `El bucle <code>for</code> se repite ${Math.max(0, n - 1)} veces.`),
        L("Saída:", "Output:", "Salida:") + C(`${n}! = ${f}`),
        ...(n > 12 ? [L("Com <code>int</code> de 32 bits este resultado já não caberia: haveria transbordo.", "A 32-bit <code>int</code> could no longer hold this result: it would overflow.", "Un <code>int</code> de 32 bits ya no podría contener este resultado: habría desbordamiento.")] : [])
      ] };
    }
  },
  quiz: [
    () => { const a = rint(10, 40), b = rint(3, 7); return QN(L("O que imprime?", "What does it print?", "¿Qué imprime?") + C(`printf("%d", ${a} / ${b});`), Math.trunc(a / b), [Math.round(a / b) + 1, a % b, a * b], L("A divisão entre inteiros descarta a parte decimal.", "Integer division drops the fractional part.", "La división entre enteros descarta la parte decimal.")); },
    () => { const a = rint(10, 60), b = rint(3, 9); return QN(L("O que imprime?", "What does it print?", "¿Qué imprime?") + C(`printf("%d", ${a} % ${b});`), a % b, [Math.trunc(a / b), b, a - b], L("<code>%</code> é o resto da divisão.", "<code>%</code> is the remainder.", "<code>%</code> es el resto de la división.")); },
    () => { const n = rint(3, 8); return QN(L("Quanto vale s no fim?", "What is s at the end?", "¿Cuánto vale s al final?") + C(`int s = 0;\nfor (int i = 0; i < ${n}; i++)\n    s += i;`), n * (n - 1) / 2, [n * (n + 1) / 2, n, n - 1], L(`Soma de 0 a ${n - 1}.`, `Sum from 0 to ${n - 1}.`, `Suma de 0 a ${n - 1}.`)); },
    () => Q(L("Em <code>int *p = &x;</code>, o que é <code>p</code>?", "In <code>int *p = &x;</code>, what is <code>p</code>?", "En <code>int *p = &x;</code>, ¿qué es <code>p</code>?"), L("O endereço de x", "The address of x", "La dirección de x"), [L("Uma cópia de x", "A copy of x", "Una copia de x"), L("O valor de x ao quadrado", "The square of x", "El cuadrado de x"), L("Um vetor com x elementos", "An array of x elements", "Un vector de x elementos")], L("Um apontador guarda um endereço.", "A pointer stores an address.", "Un puntero guarda una dirección."))
  ]
},
D(L("A linguagem C", "The C language", "El lenguaje C"), L("Linguagem compilada, criada por Dennis Ritchie no início dos anos 1970. Dá controlo direto sobre a memória e é usada em sistemas operativos e microcontroladores.", "A compiled language created by Dennis Ritchie in the early 1970s. It gives direct control over memory and is used in operating systems and microcontrollers.", "Lenguaje compilado creado por Dennis Ritchie a principios de los años 1970. Da control directo sobre la memoria y se usa en sistemas operativos y microcontroladores.")) +
table([L("Tipo", "Type", "Tipo"), L("Conteúdo", "Holds", "Contenido"), L("Tamanho habitual", "Usual size", "Tamaño habitual")], [["<code>char</code>", L("carácter", "character", "carácter"), "1 byte"], ["<code>int</code>", L("inteiro", "integer", "entero"), "4 bytes"], ["<code>long</code>", L("inteiro", "integer", "entero"), L("4 ou 8 bytes", "4 or 8 bytes", "4 u 8 bytes")], ["<code>float</code> / <code>double</code>", L("real", "real", "real"), "4 / 8 bytes"]]) +
H(L("Elementos", "Elements", "Elementos"), L("Decisão: <code>if</code>, <code>else</code>, <code>switch</code>.", "Decisions: <code>if</code>, <code>else</code>, <code>switch</code>.", "Decisión: <code>if</code>, <code>else</code>, <code>switch</code>."), L("Ciclos: <code>for</code>, <code>while</code>, <code>do … while</code>.", "Loops: <code>for</code>, <code>while</code>, <code>do … while</code>.", "Bucles: <code>for</code>, <code>while</code>, <code>do … while</code>."), L("Funções: os argumentos são passados por valor.", "Functions: arguments are passed by value.", "Funciones: los argumentos se pasan por valor.")),
D(L("Apontadores", "Pointers", "Punteros"), L("Um apontador guarda o endereço de uma variável. <code>&amp;x</code> obtém o endereço e <code>*p</code> acede ao valor apontado.", "A pointer stores the address of a variable. <code>&amp;x</code> takes the address and <code>*p</code> accesses the value pointed to.", "Un puntero guarda la dirección de una variable. <code>&amp;x</code> obtiene la dirección y <code>*p</code> accede al valor apuntado.")) +
C(`struct ponto { double x, y; };

int *v = malloc(10 * sizeof *v);
if (v == NULL) return 1;
free(v);`) +
H(L("Memória", "Memory", "Memoria"), L("Variáveis locais vivem na pilha; <code>malloc</code> reserva memória no <em>heap</em>, que tem de ser libertada com <code>free</code>.", "Local variables live on the stack; <code>malloc</code> reserves heap memory that must be released with <code>free</code>.", "Las variables locales viven en la pila; <code>malloc</code> reserva memoria en el <em>heap</em>, que debe liberarse con <code>free</code>."), L("Um vetor começa no índice 0; o C não verifica os limites.", "Arrays start at index 0; C does not check bounds.", "Un vector empieza en el índice 0; C no comprueba los límites."), L("Compilar: <code>cc -Wall programa.c -o programa</code>.", "Compile: <code>cc -Wall program.c -o program</code>.", "Compilar: <code>cc -Wall programa.c -o programa</code>.")));

const CPP_VEC = `#include <iostream>
#include <vector>

int main() {
    std::vector<int> v;
    for (int i = 1; i <= 4; i++)
        v.push_back(i * i);
    for (int x : v)
        std::cout << x << ' ';
}`;
const CPP_OBJ = `#include <iostream>

class Contador {
    int valor = 0;
public:
    void soma() { valor++; }
    int le() const { return valor; }
};

int main() {
    Contador a;
    Contador &r = a;    // referência
    Contador c = a;     // cópia
    r.soma();
    c.soma();
    c.soma();
    std::cout << a.le() << ' ' << c.le();
}`;
pagina({
  id: "cpp", group: G_PROG, sym: "C++",
  title: "C++",
  sub: L("Classes, objetos e biblioteca padrão", "Classes, objects and the standard library", "Clases, objetos y biblioteca estándar"),
  lab(host) {
    seguidor(host, [
      { name: "std::vector", code: CPP_VEC, trace: () => { const t = [[4, { v: "{}", "size()": 0 }]], v = []; for (let i = 1; i <= 4; i++) { v.push(i * i); t.push([6, { i, v: `{${v.join(", ")}}`, "size()": v.length }]); } let out = ""; for (const x of v) { out += x + " "; t.push([8, { x, v: `{${v.join(", ")}}` }, out]); } return t; } },
      { name: L("Classes", "Classes", "Clases"), code: CPP_OBJ, trace: () => [[10, { "a.valor": 0 }], [11, { "a.valor": 0, r: "→ a" }, L("r é outro nome para a.", "r is another name for a.", "r es otro nombre para a.")], [12, { "a.valor": 0, r: "→ a", "c.valor": 0 }, L("c é um objeto novo, independente.", "c is a new, independent object.", "c es un objeto nuevo e independiente.")], [13, { "a.valor": 1, r: "→ a", "c.valor": 0 }], [14, { "a.valor": 1, r: "→ a", "c.valor": 1 }], [15, { "a.valor": 1, r: "→ a", "c.valor": 2 }], [16, { "a.valor": 1, "c.valor": 2 }, "1 2"]] }
    ]);
  },
  example: {
    kb: "dados",
    fields: [["d", L("Números para o vetor", "Numbers for the vector", "Números para el vector"), "5 2 9 1", "expr"]],
    rand: () => ({ d: Array.from({ length: rint(3, 6) }, () => rint(1, 30)).join(" ") }),
    make({ d }) {
      const v = d.split(/[;,\s]+/).filter(Boolean).map(Number);
      if (v.length < 2 || v.length > 20 || v.some(x => !Number.isInteger(x) || Math.abs(x) > 1e6)) throw new Error(L("Escreve entre 2 e 20 números inteiros.", "Type 2 to 20 whole numbers.", "Escribe entre 2 y 20 números enteros."));
      const s = v.slice().sort((a, b) => a - b), sum = v.reduce((a, b) => a + b, 0);
      return { steps: [
        L("Ordenar e somar com a biblioteca padrão:", "Sorting and adding with the standard library:", "Ordenar y sumar con la biblioteca estándar:") + C(`#include <algorithm>\n#include <numeric>\n#include <vector>\n\nstd::vector<int> v = {${v.join(", ")}};\nstd::sort(v.begin(), v.end());\nint soma = std::accumulate(v.begin(), v.end(), 0);`),
        L("Depois de <code>std::sort</code>:", "After <code>std::sort</code>:", "Después de <code>std::sort</code>:") + ` <code>{${s.join(", ")}}</code>.`,
        L("<code>std::accumulate</code> dá", "<code>std::accumulate</code> gives", "<code>std::accumulate</code> da") + ` <code>soma = ${sum}</code>.`,
        L(`<code>v.size()</code> é ${v.length} e o índice do último elemento é ${v.length - 1}.`, `<code>v.size()</code> is ${v.length} and the last element has index ${v.length - 1}.`, `<code>v.size()</code> es ${v.length} y el índice del último elemento es ${v.length - 1}.`)
      ] };
    }
  },
  quiz: [
    () => { const a = rint(1, 9), b = rint(2, 9); return QN(L("O que imprime?", "What does it print?", "¿Qué imprime?") + C(`int a = ${a};\nint &r = a;\nr += ${b};\nstd::cout << a;`), a + b, [a, b, a * b], L("<code>r</code> é uma referência: alterar r altera a.", "<code>r</code> is a reference: changing r changes a.", "<code>r</code> es una referencia: cambiar r cambia a.")); },
    () => { const n = rint(3, 9); return QN(L("Quanto vale v.size()?", "What is v.size()?", "¿Cuánto vale v.size()?") + C(`std::vector<int> v(${n}, 0);\nv.push_back(1);`), n + 1, [n, 1, n - 1], L(`Começa com ${n} elementos e ganha mais um.`, `It starts with ${n} elements and gains one.`, `Empieza con ${n} elementos y gana uno.`)); },
    () => Q(L("O que é um construtor?", "What is a constructor?", "¿Qué es un constructor?"), L("A função chamada quando o objeto é criado", "The function called when an object is created", "La función que se llama al crear un objeto"), [L("A função chamada quando o objeto é destruído", "The function called when an object is destroyed", "La función que se llama al destruir un objeto"), L("Um tipo de ciclo", "A kind of loop", "Un tipo de bucle"), L("O compilador de C++", "The C++ compiler", "El compilador de C++")], L("A que corre na destruição é o destrutor.", "The one run on destruction is the destructor.", "La que se ejecuta al destruir es el destructor.")),
    () => Q(L("Numa <code>class</code>, qual é o acesso por omissão aos membros?", "In a <code>class</code>, what is the default member access?", "En una <code>class</code>, ¿cuál es el acceso por defecto a los miembros?"), "<code>private</code>", ["<code>public</code>", "<code>protected</code>", "<code>static</code>"], L("Numa <code>struct</code> é <code>public</code>.", "In a <code>struct</code> it is <code>public</code>.", "En una <code>struct</code> es <code>public</code>."))
  ]
},
D("C++", L("Criado por Bjarne Stroustrup a partir do C, acrescenta classes, modelos (<em>templates</em>) e uma biblioteca padrão rica, sem perder o controlo de baixo nível.", "Created by Bjarne Stroustrup on top of C, it adds classes, templates and a rich standard library while keeping low-level control.", "Creado por Bjarne Stroustrup a partir de C, añade clases, plantillas y una biblioteca estándar amplia, sin perder el control de bajo nivel.")) +
H(L("Programação orientada a objetos", "Object-oriented programming", "Programación orientada a objetos"), L("<strong>Classe</strong>: molde com dados e funções; <strong>objeto</strong>: uma instância.", "<strong>Class</strong>: a blueprint with data and functions; <strong>object</strong>: an instance.", "<strong>Clase</strong>: molde con datos y funciones; <strong>objeto</strong>: una instancia."), L("<strong>Encapsulamento</strong>: <code>private</code> e <code>public</code>.", "<strong>Encapsulation</strong>: <code>private</code> and <code>public</code>.", "<strong>Encapsulación</strong>: <code>private</code> y <code>public</code>."), L("<strong>Herança</strong> e <strong>polimorfismo</strong> (funções <code>virtual</code>).", "<strong>Inheritance</strong> and <strong>polymorphism</strong> (<code>virtual</code> functions).", "<strong>Herencia</strong> y <strong>polimorfismo</strong> (funciones <code>virtual</code>).")),
C(`template <typename T>
T maximo(T a, T b) { return a > b ? a : b; }`) +
H(L("Biblioteca padrão", "Standard library", "Biblioteca estándar"), L("Contentores: <code>vector</code>, <code>string</code>, <code>map</code>, <code>set</code>.", "Containers: <code>vector</code>, <code>string</code>, <code>map</code>, <code>set</code>.", "Contenedores: <code>vector</code>, <code>string</code>, <code>map</code>, <code>set</code>."), L("Algoritmos: <code>sort</code>, <code>find</code>, <code>accumulate</code>.", "Algorithms: <code>sort</code>, <code>find</code>, <code>accumulate</code>.", "Algoritmos: <code>sort</code>, <code>find</code>, <code>accumulate</code>.")) +
H(L("Memória segura", "Safe memory", "Memoria segura"), L("Prefere <code>std::unique_ptr</code> a <code>new</code>/<code>delete</code>: o destrutor liberta a memória automaticamente (RAII).", "Prefer <code>std::unique_ptr</code> over <code>new</code>/<code>delete</code>: the destructor frees memory automatically (RAII).", "Prefiere <code>std::unique_ptr</code> a <code>new</code>/<code>delete</code>: el destructor libera la memoria automáticamente (RAII)."), L("Uma referência (<code>&amp;</code>) é outro nome para um objeto existente.", "A reference (<code>&amp;</code>) is another name for an existing object.", "Una referencia (<code>&amp;</code>) es otro nombre de un objeto existente.")));
