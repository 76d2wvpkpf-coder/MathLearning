// Exemplos de Assembly, C e C++ (os de web/programacao.js).
#include "common.h"

namespace ml::detail {

void addProgrammingExamples(Examples& examples) {
    const auto n = [](const char* value) { return [value](const Ctx&) { return std::vector<Field>{{"n", "n", value}}; }; };

    examples["assembly"] = {
        n("4"), [](const Ctx& c) { return Values{{"n", num(c.rint(2, 8))}}; },
        [](const Ctx& c, const Input& in) {
            const int k = in.integer("n", 1, 100);
            const std::string K = num(k);
            const std::string program = "        mov x0, #0        // soma = 0\n        mov x1, #1        // i = 1\nciclo:  cmp x1, #" + K +
                                        "\n        b.gt fim\n        add x0, x0, x1    // soma += i\n        add x1, x1, #1    // i++\n        b ciclo\nfim:    ret";
            // 2 instruções de arranque, 5 por volta, e a última comparação, salto e ret
            const std::string executed = num(2 + 5 * k + 3), sum = num(k * (k + 1) / 2);
            return Resolution{{c.L("Programa que soma os inteiros de 1 a n:", "A program adding the integers from 1 to n:", "Programa que suma los enteros de 1 a n:") +
                                   codeBlock(program),
                               c.L("<code>mov</code> põe um valor num registo: a soma fica em x0 e o contador em x1.",
                                   "<code>mov</code> puts a value in a register: the sum goes in x0 and the counter in x1.",
                                   "<code>mov</code> pone un valor en un registro: la suma va en x0 y el contador en x1."),
                               c.L("<code>cmp</code> compara x1 com " + K + "; <code>b.gt</code> salta para o fim quando x1 é maior.",
                                   "<code>cmp</code> compares x1 with " + K + "; <code>b.gt</code> jumps to the end when x1 is greater.",
                                   "<code>cmp</code> compara x1 con " + K + "; <code>b.gt</code> salta al final cuando x1 es mayor."),
                               c.L("Depois de " + executed + " instruções executadas, x0 = <strong>" + sum + "</strong>.",
                                   "After " + executed + " executed instructions, x0 = <strong>" + sum + "</strong>.",
                                   "Tras " + executed + " instrucciones ejecutadas, x0 = <strong>" + sum + "</strong>.")}};
        }};

    examples["linguagemc"] = {
        n("5"), [](const Ctx& c) { return Values{{"n", num(c.rint(2, 12))}}; },
        [](const Ctx& c, const Input& in) {
            const int k = in.integer("n", 0, 18);
            long long f = 1;
            for (int i = 2; i <= k; ++i) f *= i;
            const std::string program = "#include <stdio.h>\n\nint main(void) {\n    int n = " + num(k) +
                                        ";\n    long f = 1;\n    for (int i = 2; i <= n; i++) {\n        f = f * i;\n    }\n    printf(\"%d! = %ld\\n\", n, f);\n    return 0;\n}";
            const std::string times = num(std::max(0, k - 1));
            Resolution r{{c.L("Programa que calcula o fatorial:", "A program computing the factorial:", "Programa que calcula el factorial:") + codeBlock(program),
                          c.L("<code>int</code> e <code>long</code> são tipos inteiros; o tipo decide quantos bytes a variável ocupa.",
                              "<code>int</code> and <code>long</code> are integer types; the type decides how many bytes the variable takes.",
                              "<code>int</code> y <code>long</code> son tipos enteros; el tipo decide cuántos bytes ocupa la variable."),
                          c.L("O ciclo <code>for</code> repete-se " + times + " vezes.", "The <code>for</code> loop runs " + times + " times.",
                              "El bucle <code>for</code> se repite " + times + " veces."),
                          c.L("Saída:", "Output:", "Salida:") + codeBlock(num(k) + "! = " + num(f))}};
            if (k > 12)
                r.steps.push_back(c.L("Com <code>int</code> de 32 bits este resultado já não caberia: haveria transbordo.",
                                      "A 32-bit <code>int</code> could no longer hold this result: it would overflow.",
                                      "Un <code>int</code> de 32 bits ya no podría contener este resultado: habría desbordamiento."));
            return r;
        }};

    examples["cpp"] = {
        [](const Ctx& c) {
            return std::vector<Field>{{"d", c.L("Números para o vetor", "Numbers for the vector", "Números para el vector"), "5 2 9 1", true}};
        },
        [](const Ctx& c) {
            std::string d;
            for (int i = 0, k = c.rint(3, 6); i < k; ++i) d += (i ? " " : "") + num(c.rint(1, 30));
            return Values{{"d", d}};
        },
        [](const Ctx& c, const Input& in) {
            std::vector<double> v = in.list("d");
            const bool whole = std::all_of(v.begin(), v.end(), [](double x) { return x == std::floor(x); });
            if (v.size() < 2 || v.size() > 20 || !whole)
                complain(c.L("Escreve entre 2 e 20 números inteiros.", "Type 2 to 20 whole numbers.", "Escribe entre 2 y 20 números enteros."));
            const auto joined = [](const std::vector<double>& list) {
                std::string out;
                for (double x : list) out += (out.empty() ? "" : ", ") + num(static_cast<long long>(x));
                return out;
            };
            const std::string original = joined(v);
            long long sum = 0;
            for (double x : v) sum += static_cast<long long>(x);
            std::sort(v.begin(), v.end());
            const std::string size = num(static_cast<int>(v.size())), last = num(static_cast<int>(v.size()) - 1);
            return Resolution{{c.L("Ordenar e somar com a biblioteca padrão:", "Sorting and adding with the standard library:",
                                   "Ordenar y sumar con la biblioteca estándar:") +
                                   codeBlock("#include <algorithm>\n#include <numeric>\n#include <vector>\n\nstd::vector<int> v = {" + original +
                                             "};\nstd::sort(v.begin(), v.end());\nint soma = std::accumulate(v.begin(), v.end(), 0);"),
                               c.L("Depois de <code>std::sort</code>:", "After <code>std::sort</code>:", "Después de <code>std::sort</code>:") + " <code>{" + joined(v) + "}</code>.",
                               c.L("<code>std::accumulate</code> dá", "<code>std::accumulate</code> gives", "<code>std::accumulate</code> da") + " <code>soma = " + num(sum) + "</code>.",
                               c.L("<code>v.size()</code> é " + size + " e o índice do último elemento é " + last + ".",
                                   "<code>v.size()</code> is " + size + " and the last element has index " + last + ".",
                                   "<code>v.size()</code> es " + size + " y el índice del último elemento es " + last + ".")}};
        }};
}

}  // namespace ml::detail
