# MathLearning

Aplicação em português para aprender funções e outros temas de Matemática, com explicações intuitivas, gráficos interativos, exemplos resolvidos e testes.

## Abrir no Xcode (iPhone, iPad e Mac)

1. Abrir `MathLearning.xcodeproj` (Xcode 16 ou mais recente).
2. Escolher o destino (um simulador, o iPhone ou «My Mac»). No Mac, a app é compilada para Apple Silicon (arm64).
3. Carregar em ▶.

## Versão web

A pasta `web` é a aplicação completa. Abre `web/index.html` num navegador.

## Temas

- **Calculadora gráfica**: derivadas, primitivas e integrais, limites e somatórios (`web/operacoes.js`), trigonometria completa e hiperbólica, fatorial e combinações; escrita como no caderno (frações empilhadas, raízes e expoentes), resolução escrita a lápis linha por linha (e gráficos traçados a lápis), teclado matemático, funções, equações, inequações e contas com resolução passo a passo (`web/cas.js`), gráfico, domínio, zeros, assíntotas, derivada, extremos, concavidade, área, interseções e tabela de valores
- Funções: conceito, 1.º, 2.º (incluindo Δ negativo e raízes complexas) e 3.º grau, polinómios, módulo, exponencial, logarítmica, raiz, racional, trigonométricas
- Trigonometria, dízimas periódicas, π, e, números complexos
- Limites, derivadas, integrais
- Laboratório de gráficos e teste geral

As fórmulas usam [KaTeX](https://katex.org) (licença MIT, em `web/vendor/LICENSE`). O campo de escrita usa [MathLive](https://cortexjs.io/mathlive/) (licença MIT, em `web/vendor/mathlive/LICENSE.txt`). No topo escolhe-se a letra do caderno entre 24, com amostra de cada uma (por defeito, Playwrite PT), e a velocidade do lápis. O lápis segue o traço de cada letra (`web/lapis.js`). Escreve-se com o estojo completo (`web/materiais.js`): lápis nas contas, caneta azul no texto, vermelha nos títulos, marca-texto no que é importante, régua nos eixos e borracha a apagar. Ao mudar de página, a folha vira. As letras têm licença SIL Open Font License (`web/vendor/fonts-caderno/LICENSE.txt`).
