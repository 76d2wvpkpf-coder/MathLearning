#!/bin/bash
# Junta o Qt à pasta instalada, para a aplicação correr num Linux sem o Qt.
# Uso: cpp/empacotar-linux.sh pasta   (a pasta de «cmake --install build --prefix pasta»)
# Ficam de fora as bibliotecas que vêm com qualquer ambiente gráfico (C, OpenGL, X11, fontes).
set -euo pipefail
dist=$(cd "$1" && pwd)
plugins=$(qtpaths6 --plugin-dir 2>/dev/null || /usr/lib/qt6/bin/qtpaths --plugin-dir)

mkdir -p "$dist/lib"
for p in platforms/libqxcb.so platforms/libqoffscreen.so xcbglintegrations imageformats/libqsvg.so \
         iconengines/libqsvgicon.so platforminputcontexts/libcomposeplatforminputcontextplugin.so; do
    [ -e "$plugins/$p" ] || continue
    mkdir -p "$dist/plugins/$(dirname "$p")"
    cp -rL "$plugins/$p" "$dist/plugins/$p"
done

sistema='/(ld-linux|libc|libm|libdl|libpthread|librt|libstdc\+\+|libgcc_s|libGL|libEGL|libGLX|libOpenGL|libGLdispatch|libfontconfig|libfreetype|libX11|libX11-xcb|libxcb|libdrm|libwayland-client)\.so'
# o ldd já devolve a árvore toda de cada ficheiro
for f in "$dist/mathlearning" $(find "$dist/plugins" -name '*.so'); do
    ldd "$f" | awk '$3 ~ /^\//{print $3}'
done | sort -u | grep -Ev "$sistema" | while read -r so; do cp -L "$so" "$dist/lib/"; done

printf '[Paths]\nPrefix = .\nPlugins = plugins\n' > "$dist/qt.conf"
cat > "$dist/MathLearning.sh" <<'FIM'
#!/bin/sh
aqui=$(dirname "$(readlink -f "$0")")
LD_LIBRARY_PATH="$aqui/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" exec "$aqui/mathlearning" "$@"
FIM
chmod +x "$dist/MathLearning.sh" "$dist/mathlearning"
