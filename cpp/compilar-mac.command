#!/bin/bash
# Compila a «MathLearning C++» neste Mac e põe-na em Aplicativos. Abre-se com duplo clique.
# A primeira vez instala as ferramentas; as seguintes só atualizam o código e recompilam.
# Não toca na «MathLearning» em Swift.

REPO="https://github.com/76d2wvpkpf-coder/MathLearning.git"
CODIGO="$HOME/MathLearning-cpp-src"
APP="MathLearning C++.app"
REGISTO="$HOME/Downloads/compilar-mathlearning.log"

exec > >(tee "$REGISTO") 2>&1
set -eo pipefail
fim() {
    estado=$?
    echo
    if [ $estado -eq 0 ]; then
        echo "Pronto. Podes fechar esta janela."
    else
        echo "Parou com um erro. O registo ficou em: $REGISTO"
    fi
}
trap fim EXIT

passo() { echo; echo "== $1"; }

passo "1/5  Ferramentas da Apple"
if ! xcode-select -p >/dev/null 2>&1; then
    xcode-select --install
    echo "Acaba a instalação que se abriu e depois abre este ficheiro outra vez."
    exit 1
fi

passo "2/5  Homebrew"
BREW=/opt/homebrew/bin/brew
[ -x "$BREW" ] || BREW=/usr/local/bin/brew
if [ ! -x "$BREW" ]; then
    echo "Vou instalar o Homebrew com o instalador oficial (https://brew.sh)."
    echo "Vai pedir a palavra-passe do teu Mac; ao escrevê-la não aparece nada, é normal."
    /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
    BREW=/opt/homebrew/bin/brew
    [ -x "$BREW" ] || BREW=/usr/local/bin/brew
fi
eval "$("$BREW" shellenv)"

passo "3/5  Qt 6, CMake e tinyxml2"
brew install cmake ninja pkgconf tinyxml2 qtbase qtsvg

passo "4/5  Código"
if [ -d "$CODIGO/.git" ]; then
    git -C "$CODIGO" pull --ff-only
else
    git clone "$REPO" "$CODIGO"
fi

passo "5/5  Compilar (a primeira vez demora mais)"
P="$(brew --prefix)"
export PKG_CONFIG_PATH="$P/lib/pkgconfig" CPATH="$P/include" LIBRARY_PATH="$P/lib"
cmake -S "$CODIGO/cpp" -B "$CODIGO/build-mac" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$P"
cmake --build "$CODIGO/build-mac"
ctest --test-dir "$CODIGO/build-mac" --output-on-failure

passo "Instalar"
# esta cópia usa o Qt do Homebrew: serve para este Mac, não para dar a outra pessoa
NOVA="$CODIGO/build-mac/bin/$APP"
codesign --force --sign - "$NOVA"
osascript -e 'tell application id "com.jeanabreu.MathLearning.cpp" to quit' >/dev/null 2>&1 || true
sleep 1
rm -rf "/Applications/$APP"
ditto "$NOVA" "/Applications/$APP"
open "/Applications/$APP"
