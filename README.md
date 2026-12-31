# MathLearning

Aplicação para aprender funções e outros temas de Matemática, em português (de Portugal ou do Brasil), inglês ou espanhol, com explicações intuitivas, gráficos interativos, exemplos resolvidos e testes.

## Abrir no Xcode (iPhone, iPad e Mac)

1. Abrir `MathLearning.xcodeproj` (Xcode 16 ou mais recente).
2. Escolher o destino (um simulador, o iPhone ou «My Mac»). No Mac, a app é compilada para Apple Silicon (arm64).
3. Carregar em ▶.

## Versão web

A pasta `web` é a aplicação completa. Abre `web/index.html` num navegador.

## Temas

- **Calcular expressão**: derivadas, primitivas e integrais, limites e somatórios (`web/operacoes.js`), trigonometria completa e hiperbólica, fatorial e combinações; escrita como no caderno (frações empilhadas, raízes e expoentes), resolução escrita a lápis linha por linha (e gráficos traçados a lápis), teclado matemático, funções, equações, inequações e contas com resolução passo a passo (`web/cas.js`), gráfico, domínio, zeros, assíntotas, derivada, extremos, concavidade, área, interseções e tabela de valores
- Funções: conceito, 1.º, 2.º (incluindo Δ negativo e raízes complexas) e 3.º grau, polinómios, módulo, exponencial, logarítmica, raiz, racional, trigonométricas
- Sucessões: progressões aritméticas e geométricas
- Análise combinatória: contagem, arranjos, combinações e binómio de Newton
- Estatística e probabilidade: estatística descritiva, probabilidades, distribuições binomial e normal
- Álgebra booleana: tabelas de verdade, simplificação, mapas de Karnaugh e portas lógicas
- Programação: assembly (ARM64, com simulador), C e C++
- Trigonometria, dízimas periódicas, π, e, números complexos
- Limites, derivadas, integrais
- Álgebra linear: vetores, matrizes e determinantes
- Em cada tema, uma página de teoria com teoremas, fórmulas explicadas e métodos de resolução
- Laboratório de gráficos e teste geral

As fórmulas usam [KaTeX](https://katex.org) (licença MIT, em `web/vendor/LICENSE`). O campo de escrita usa [MathLive](https://cortexjs.io/mathlive/) (licença MIT, em `web/vendor/mathlive/LICENSE.txt`). No topo escolhe-se a letra do caderno entre 24, com amostra de cada uma (por defeito, Playwrite PT), e a velocidade do lápis. O lápis segue o traço de cada letra (`web/lapis.js`). Escreve-se com o estojo completo (`web/materiais.js`): lápis nas contas, caneta azul no texto, vermelha nos títulos, marca-texto no que é importante, régua nos eixos e borracha a apagar. Ao mudar de página, a folha vira. As letras têm licença SIL Open Font License (`web/vendor/fonts-caderno/LICENSE.txt`).

## Idiomas

O texto de origem é o português de Portugal (`web/i18n.js`); as traduções estão em `web/i18n/` e só se carrega a do idioma escolhido.

## Testar no iPhone ou no iPad

No Xcode, escolher o aparelho (ligado por cabo, com o Modo de programador ativo em Definições › Privacidade e segurança) ou um simulador, e carregar em ▶.

## Versão C++ (Windows e Linux)

Em construção, na pasta [`cpp/`](cpp/README.md).

## Descarregar

Não é preciso ter o Qt nem ferramentas de programação.

| Sistema | Ficheiro | Para abrir |
|---|---|---|
| Android 8 ou mais recente | [MathLearning.apk](https://github.com/76d2wvpkpf-coder/MathLearning/releases/latest/download/MathLearning.apk) | Abrir o ficheiro e autorizar a instalação |
| Mac (Apple Silicon e Intel, macOS 13+) | [MathLearning-Cpp-mac.zip](https://github.com/76d2wvpkpf-coder/MathLearning/raw/transferir/MathLearning-Cpp-mac.zip) | Não vem assinada pela Apple: na primeira vez, Ajustes › Privacidade e Segurança › Abrir mesmo assim |
| Windows 10/11 (64 bits) | [MathLearning-Cpp-windows-instalar.exe](https://github.com/76d2wvpkpf-coder/MathLearning/raw/transferir/MathLearning-Cpp-windows-instalar.exe) | Abrir e seguir o instalador (cria o ícone no ambiente de trabalho). Sem instalar: [zip](https://github.com/76d2wvpkpf-coder/MathLearning/raw/transferir/MathLearning-Cpp-windows.zip) |
| Linux (Ubuntu 24.04 ou equivalente, 64 bits) | [MathLearning-Cpp-linux.tar.gz](https://github.com/76d2wvpkpf-coder/MathLearning/raw/transferir/MathLearning-Cpp-linux.tar.gz) | Extrair e correr `MathLearning.sh` |

## Android (telemóvel e tablet)

A pasta `android/` mostra a mesma `web/` num ecrã inteiro, com a leitura em voz alta e o ditado do Android
(Android 8 ou mais recente; funciona sem internet). Para gerar o APK: `android/compilar.sh` (ver o início do
script). Fotografar fórmulas só existe no iPhone e no iPad.
