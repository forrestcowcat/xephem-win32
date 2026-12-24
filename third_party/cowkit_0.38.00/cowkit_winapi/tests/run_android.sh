#!/usr/bin/env bash
# CowKit copyright (c) 2026 Forrest Cowcat. MIT, see LICENSE.
# requested by Forrest Cowcat. WSL, Qt 6.12, arm64. Local testing only.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
qt=${QT_ANDROID:-$HOME/Qt/6.12.0/android_arm64_v8a}
host=${QT_HOST_PATH:-$HOME/Qt/6.12.0/gcc_64}
export ANDROID_SDK_ROOT=${ANDROID_SDK_ROOT:-$HOME/Android/Sdk}
export ANDROID_HOME="$ANDROID_SDK_ROOT"
export ANDROID_NDK_ROOT=${ANDROID_NDK_ROOT:-$ANDROID_HOME/ndk/27.2.12479018}
build=${YOURS_BUILD:-"$root/../build-android-yours"}
mkdir -p "$build"
bt=$(find "$ANDROID_HOME/build-tools" -mindepth 1 -maxdepth 1 -type d | sort -V | tail -1)
for exe in "$qt/bin/qt-cmake" "$bt/zipalign" "$bt/apksigner" "$ANDROID_NDK_ROOT/ndk-build"; do
  [[ -x "$exe" ]] || { echo "Missing $exe" >&2; exit 1; }
done
"$qt/bin/qt-cmake" -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
 -DQT_HOST_PATH="$host" -DANDROID_ABI=arm64-v8a -DANDROID_SDK_ROOT="$ANDROID_HOME" \
 -DANDROID_NDK_ROOT="$ANDROID_NDK_ROOT" -DYOURS_TESTS=ON 2>&1 | tee "$build/configure.log"
cmake --build "$build" --target apk --parallel "${JOBS:-4}" 2>&1 | tee "$build/build.log"
mapfile -t apks < <(find "$build" -type f -path '*/outputs/apk/release/*-unsigned.apk')
if (( ${#apks[@]} != 1 )); then
 echo "Expected one unsigned Release APK. Check $build/build.log" >&2
 find "$build" -name '*.apk'; exit 1
fi
"$bt/zipalign" -f -P 16 4 "${apks[0]}" "$build/aligned.apk"
key=${YOURS_KEYSTORE:-"$HOME/.android/yours-test.jks"}
if [[ ! -f "$key" ]]; then
 mkdir -p "$(dirname "$key")"
 (umask 077; keytool -genkeypair -alias yours -keystore "$key" -storetype PKCS12 \
  -keyalg RSA -keysize 2048 -validity 3650 -dname "CN=YOURS Local Test")
fi
"$bt/apksigner" sign --ks "$key" --ks-key-alias yours --out "$build/hellowin.apk" "$build/aligned.apk"
"$bt/apksigner" verify --verbose "$build/hellowin.apk"
echo "$build/hellowin.apk"
