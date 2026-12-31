#!/bin/bash
# Gera o APK só com as ferramentas do SDK (sem Gradle nem bibliotecas descarregadas).
#   Ubuntu:  apt-get install aapt apksigner zipalign dalvik-exchange android-sdk-platform-23
#            android/compilar.sh
#   Chave:   ML_CHAVE=/caminho/mathlearning.keystore (criada se não existir). Guarda-a: uma
#            atualização só instala por cima se vier assinada com a mesma chave.
set -euo pipefail
cd "$(dirname "$0")"
JAR=${ANDROID_JAR:-/usr/lib/android-sdk/platforms/android-23/android.jar}
DX=${DX:-dalvik-exchange}
KEY=${ML_CHAVE:-$PWD/mathlearning.keystore}
VERSION=${VERSION_CODE:-1}
OUT=build
rm -rf "$OUT" && mkdir -p "$OUT/classes" "$OUT/assets"
cp -R ../web "$OUT/assets/web"
cp assets/android.js "$OUT/assets/web/android.js"
# a ponte tem de existir antes de qualquer outro código da página
sed -i 's#<script src="vendor/katex.min.js"></script>#<script src="android.js"></script>\n&#' "$OUT/assets/web/index.html"
grep -q 'src="android.js"' "$OUT/assets/web/index.html"
javac -nowarn -source 8 -target 8 -encoding utf-8 -bootclasspath "$JAR" -d "$OUT/classes" java/com/jeanabreu/mathlearning/*.java
"$DX" --dex --output="$OUT/classes.dex" "$OUT/classes"
aapt2 compile --dir res -o "$OUT/res.zip"
aapt2 link -o "$OUT/base.apk" -I "$JAR" --manifest AndroidManifest.xml -A "$OUT/assets" \
  --min-sdk-version 26 --target-sdk-version 34 --version-code "$VERSION" --version-name "1.$VERSION" "$OUT/res.zip"
(cd "$OUT" && zip -q base.apk classes.dex)
zipalign -f 4 "$OUT/base.apk" "$OUT/aligned.apk"
[ -f "$KEY" ] || keytool -genkeypair -keystore "$KEY" -storepass android -keypass android -alias mathlearning \
  -keyalg RSA -keysize 2048 -validity 10950 -dname "CN=MathLearning"
apksigner sign --ks "$KEY" --ks-pass pass:android --key-pass pass:android --out "$OUT/MathLearning.apk" "$OUT/aligned.apk"
apksigner verify "$OUT/MathLearning.apk"
echo "Pronto: android/$OUT/MathLearning.apk"
