# MathLearning em C++

Reescrita da aplicação em C++20 com Qt 6, para Windows e Linux (e Mac, para comparar). Está a ser feita por fases;
o Mac e o iPhone continuam com a versão em `../web`.

## Onde está cada coisa

| Pasta | Conteúdo | Depende de Qt? |
|---|---|---|
| `core/` | matemática e lógica: expressões, combinatória, estatística, álgebra booleana, perguntas | não |
| `ui/` | janela, textos com fórmulas, gráfico, explorar, teste | sim |
| `app/` | `main.cpp` | sim |
| `content/` | textos nos 4 idiomas e parâmetros dos gráficos | — |
| `tests/` | testes do core | não |
| `tools/` | cópia dos textos da versão web | — |

Não há código separado por sistema, além do local dos ficheiros dentro da aplicação no Mac.
No Mac chama-se «MathLearning C++» e convive com a versão Swift.

## Compilar

Linux (Ubuntu 24.04):

```sh
sudo apt install qt6-base-dev libqt6svg6-dev libgl1-mesa-dev libtinyxml2-dev cmake ninja-build g++
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
./build/bin/mathlearning
```

Mac: duplo clique em `compilar-mac.command` (instala o Homebrew, o Qt, o CMake e a tinyxml2
se faltarem, compila, testa e põe a aplicação em Aplicativos).

Windows: Qt 6, Visual Studio 2022 e `vcpkg install tinyxml2`; os passos estão em
`../.github/workflows/cpp.yml`.

Só o `core` e os testes, sem Qt: `cmake -S . -B build -DML_BUILD_APP=OFF`.

A primeira compilação descarrega o [MicroTeX](https://github.com/NanoMichael/MicroTeX) (licença MIT),
que desenha as fórmulas.

## Por onde começar a estudar

1. `tests/test_core.cpp` mostra o que cada parte faz.
2. `core/src/expr.cpp`: um analisador de expressões descendente recursivo.
3. `core/src/boolean.cpp`: tabelas de verdade e o método de Quine–McCluskey.
4. `ui/mainwindow.cpp`: como o Qt monta a janela e liga os acontecimentos (*signals*).

## Textos

Corrigem-se na versão web e copiam-se para aqui com `python3 tools/export_content.py`.
As frases da interface C++ e das perguntas estão em `content/ui.json`.

## Estado

Feito: os 35 temas com Introdução, Teoria, Explorar, Exemplo e Teste; teste geral e melhores resultados
guardados; «Calcular expressão» (expressões, polinómios, matrizes e vetores), com escrita dentro das
frações e legendas nos símbolos; função inversa, derivada, áreas e tabela de valores; o caderno (lápis
com três velocidades, marca-texto, borracha, régua, mudança de página) e a escolha da letra com
pré-visualização.

Diferença conhecida em relação à versão Swift: nem todos os botões têm ícone.
