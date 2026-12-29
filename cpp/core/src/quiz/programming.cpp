// Perguntas de Assembly, C e C++ (as de web/programacao.js).
#include "common.h"

namespace ml::detail {
namespace {

/// Um bloco de código, com os sinais do HTML protegidos.
std::string code(const std::string& source) {
    std::string out;
    for (char c : source) {
        if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '&') out += "&amp;";
        else out += c;
    }
    return "<pre><code>" + out + "</code></pre>";
}

}  // namespace

void addProgramming(Bank& bank) {
    const auto x0 = [](const Ctx& c) { return c.L("Que valor fica em x0?", "What value ends up in x0?", "¿Qué valor queda en x0?"); };
    static const auto question = x0;
    static const auto prints = [](const Ctx& c) { return c.L("O que imprime?", "What does it print?", "¿Qué imprime?"); };

    bank["assembly"] = {
        [](const Ctx& c) {
            const int a = c.rint(2, 9), b = c.rint(2, 9), e = c.rint(1, 9);
            return c.QN(question(c) + code("mov x1, #" + num(a) + "\nmov x2, #" + num(b) + "\nmul x0, x1, x2\nadd x0, x0, #" + num(e)), a * b + e,
                        {double(a + b + e), double(a * (b + e)), double(a * b)}, "$" + num(a) + "\\cdot " + num(b) + "+" + num(e) + "=" + num(a * b + e) + "$");
        },
        [](const Ctx& c) {
            const int a = c.rint(1, 12), k = c.rint(1, 3);
            return c.QN(question(c) + code("mov x0, #" + num(a) + "\nlsl x0, x0, #" + num(k)), a << k, {double(a * k), double(a + k), a * std::pow(10, k)},
                        c.L("Deslocar " + num(k) + " bits à esquerda multiplica por $2^{" + num(k) + "}$.",
                            "Shifting left by " + num(k) + " bits multiplies by $2^{" + num(k) + "}$.",
                            "Desplazar " + num(k) + " bits a la izquierda multiplica por $2^{" + num(k) + "}$."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("Qual instrução salta apenas se os valores comparados forem iguais?", "Which instruction branches only if the compared values are equal?",
                           "¿Qué instrucción salta solo si los valores comparados son iguales?"),
                       "<code>b.eq</code>", {"<code>b</code>", "<code>b.ne</code>", "<code>cmp</code>"},
                       c.L("<code>eq</code> vem de <em>equal</em>.", "<code>eq</code> stands for equal.", "<code>eq</code> viene de <em>equal</em>."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("O que é um registo?", "What is a register?", "¿Qué es un registro?"),
                       c.L("Uma pequena memória dentro do processador", "A small storage location inside the processor", "Una pequeña memoria dentro del procesador"),
                       {c.L("Um ficheiro no disco", "A file on disk", "Un archivo en disco"), c.L("Uma função da biblioteca", "A library function", "Una función de biblioteca"),
                        c.L("Uma linha do código-fonte", "A line of source code", "Una línea del código fuente")},
                       c.L("É o armazenamento mais rápido do computador.", "It is the fastest storage in the computer.", "Es el almacenamiento más rápido del ordenador."));
        }};

    bank["linguagemc"] = {
        [](const Ctx& c) {
            const int a = c.rint(10, 40), b = c.rint(3, 7);
            return c.QN(prints(c) + code("printf(\"%d\", " + num(a) + " / " + num(b) + ");"), a / b,
                        {std::round(double(a) / b) + 1, double(a % b), double(a * b)},
                        c.L("A divisão entre inteiros descarta a parte decimal.", "Integer division drops the fractional part.", "La división entre enteros descarta la parte decimal."));
        },
        [](const Ctx& c) {
            const int a = c.rint(10, 60), b = c.rint(3, 9);
            return c.QN(prints(c) + code("printf(\"%d\", " + num(a) + " % " + num(b) + ");"), a % b, {double(a / b), double(b), double(a - b)},
                        c.L("<code>%</code> é o resto da divisão.", "<code>%</code> is the remainder.", "<code>%</code> es el resto de la división."));
        },
        [](const Ctx& c) {
            const int n = c.rint(3, 8);
            return c.QN(c.L("Quanto vale s no fim?", "What is s at the end?", "¿Cuánto vale s al final?") +
                            code("int s = 0;\nfor (int i = 0; i < " + num(n) + "; i++)\n    s += i;"),
                        n * (n - 1) / 2, {double(n * (n + 1) / 2), double(n), double(n - 1)},
                        c.L("Soma de 0 a " + num(n - 1) + ".", "Sum from 0 to " + num(n - 1) + ".", "Suma de 0 a " + num(n - 1) + "."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("Em <code>int *p = &amp;x;</code>, o que é <code>p</code>?", "In <code>int *p = &amp;x;</code>, what is <code>p</code>?",
                           "En <code>int *p = &amp;x;</code>, ¿qué es <code>p</code>?"),
                       c.L("O endereço de x", "The address of x", "La dirección de x"),
                       {c.L("Uma cópia de x", "A copy of x", "Una copia de x"), c.L("O valor de x ao quadrado", "The square of x", "El cuadrado de x"),
                        c.L("Um vetor com x elementos", "An array of x elements", "Un vector de x elementos")},
                       c.L("Um apontador guarda um endereço.", "A pointer stores an address.", "Un puntero guarda una dirección."));
        }};

    bank["cpp"] = {
        [](const Ctx& c) {
            const int a = c.rint(1, 9), b = c.rint(2, 9);
            return c.QN(prints(c) + code("int a = " + num(a) + ";\nint &r = a;\nr += " + num(b) + ";\nstd::cout << a;"), a + b,
                        {double(a), double(b), double(a * b)},
                        c.L("<code>r</code> é uma referência: alterar r altera a.", "<code>r</code> is a reference: changing r changes a.",
                            "<code>r</code> es una referencia: cambiar r cambia a."));
        },
        [](const Ctx& c) {
            const int n = c.rint(3, 9);
            return c.QN(c.L("Quanto vale v.size()?", "What is v.size()?", "¿Cuánto vale v.size()?") +
                            code("std::vector<int> v(" + num(n) + ", 0);\nv.push_back(1);"),
                        n + 1, {double(n), 1.0, double(n - 1)},
                        c.L("Começa com " + num(n) + " elementos e ganha mais um.", "It starts with " + num(n) + " elements and gains one.",
                            "Empieza con " + num(n) + " elementos y gana uno."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("O que é um construtor?", "What is a constructor?", "¿Qué es un constructor?"),
                       c.L("A função chamada quando o objeto é criado", "The function called when an object is created", "La función que se llama al crear un objeto"),
                       {c.L("A função chamada quando o objeto é destruído", "The function called when an object is destroyed", "La función que se llama al destruir un objeto"),
                        c.L("Um tipo de ciclo", "A kind of loop", "Un tipo de bucle"), c.L("O compilador de C++", "The C++ compiler", "El compilador de C++")},
                       c.L("A que corre na destruição é o destrutor.", "The one run on destruction is the destructor.", "La que se ejecuta al destruir es el destructor."));
        },
        [](const Ctx& c) {
            return c.Q(c.L("Numa <code>class</code>, qual é o acesso por omissão aos membros?", "In a <code>class</code>, what is the default member access?",
                           "En una <code>class</code>, ¿cuál es el acceso por defecto a los miembros?"),
                       "<code>private</code>", {"<code>public</code>", "<code>protected</code>", "<code>static</code>"},
                       c.L("Numa <code>struct</code> é <code>public</code>.", "In a <code>struct</code> it is <code>public</code>.", "En una <code>struct</code> es <code>public</code>."));
        }};
}

}  // namespace ml::detail
