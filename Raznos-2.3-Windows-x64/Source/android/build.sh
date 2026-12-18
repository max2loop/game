#!/bin/bash
set -eu
SDK=${ANDROID_HOME:-build/sdk19}
BT=${BUILD_TOOLS:-$SDK/build-tools/35.0.0}
JAR=$SDK/platforms/android-35/android.jar
[ -d "$BT" ] || BT=$SDK/android-15
[ -f "$JAR" ] || JAR=$SDK/android-35/android.jar
TC=${ANDROID_NDK_HOME:-$SDK/android-ndk-r27d}/toolchains/llvm/prebuilt/linux-x86_64/bin
d=build/apk19
mkdir -p "$d"/{classes,dex,lib/{arm64-v8a,x86_64}} out
native(){
 "$TC/$1-linux-android28-clang++" -std=c++17 -O2 -fno-math-errno -Isrc -Ibuild -fPIC -shared -fvisibility=hidden -static-libstdc++ -Wno-c++11-narrowing -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384 -Wl,-z,defs -Wl,--build-id=sha1 -Wl,-s -Wl,-soname,libraznos.so android/native.cpp -o "$d/lib/$2/libraznos.so" -lGLESv3 -llog -landroid -lm
}
native aarch64 arm64-v8a &
pid=$!
native x86_64 x86_64
wait "$pid"
java -m jdk.compiler/com.sun.tools.javac.Main -encoding UTF-8 -source 8 -target 8 -classpath "$JAR" -d "$d/classes" android/Main.java
java -cp "$BT/lib/d8.jar" com.android.tools.r8.D8 --min-api 28 --lib "$JAR" --output "$d/dex" "$d"/classes/game/raznos/city/*.class
"$BT/aapt2" compile --dir android/res -o "$d/res.zip"
"$BT/aapt2" link -I "$JAR" --manifest android/AndroidManifest.xml -o "$d/raw.apk" "$d/res.zip"
python3 - <<'PY'
from pathlib import Path
import zipfile
d=Path('build/apk19')
with zipfile.ZipFile(d/'raw.apk','a',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 z.write(d/'dex/classes.dex','classes.dex')
 for p in (d/'lib').glob('*/libraznos.so'):z.write(p,p.relative_to(d))
PY
"$BT/zipalign" -f -P 16 4 "$d/raw.apk" "$d/aligned.apk"
k=${RAZNOS_KEYS:-build/keys19}
if [ ! -f "$k/raznos.p12" ]; then
 (umask 077; mkdir -p "$k"
 head -c 36 /dev/urandom | base64 >"$k/pass"
 keytool -genkeypair -alias raznos -keystore "$k/raznos.p12" -storetype PKCS12 -storepass:file "$k/pass" -keyalg RSA -keysize 3072 -dname "CN=Raznos" -validity 10000)
fi
apk=out/Raznos-2.3-Android.apk
"$BT/apksigner" sign --ks "$k/raznos.p12" --ks-pass file:"$k/pass" --ks-key-alias raznos --v4-signing-enabled false --out "$apk" "$d/aligned.apk"
"$BT/apksigner" verify --verbose --print-certs "$apk"
"$BT/zipalign" -c -P 16 4 "$apk"
