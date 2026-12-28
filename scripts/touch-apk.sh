#!/usr/bin/env bash
# Run from repository root after make -C tracker -f Makefile.android android
set -euo pipefail
export PATH="${ANDROID_HOME:?}/build-tools/35.0.0:$PATH"
jar="$ANDROID_HOME/platforms/android-36/android.jar"
src=tracker/platforms/android/app/src
version=$(awk -F'"' '/^[[:space:]]*versionName /{print $2;exit}' "$src/../build.gradle")
out="${AMBR_BUILD_DIR:-$PWD/tracker/build}"
mkdir -p "$out"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
id=se.svensalih.choochootouch
if [[ -z ${CCT_KEYSTORE_FILE:-} ]]; then
    id+=.touch030p46
    export CCT_KEYSTORE_FILE="$tmp/test.p12" CCT_KEY_ALIAS=test
    export CCT_KEY_PASSWORD=testonly CCT_KEYSTORE_PASSWORD=testonly
    keytool -genkeypair -keystore "$CCT_KEYSTORE_FILE" -storepass testonly -alias test \
        -keyalg RSA -keysize 3072 -validity 3650 -dname CN=TouchTest
fi
apk="${APK_DIR:-$out}/$id.apk"
mkdir -p "$tmp"/{classes,lib/arm64-v8a,assets/choochootracker_data,assets/notices}
tar -C tracker/packaging/common --exclude=./samples/ST-01 --exclude=./samples/ChocolateAmen -cf - . | tar -xf - -C "$tmp/assets/choochootracker_data/"
rm -f "$tmp/assets/choochootracker_data/licenses/ABLETON_LINK.txt"
cp LICENSE "$tmp/assets/notices/"
cp tracker/packaging/portmaster/license/LICENSE.mutable-instruments.md "$tmp/assets/notices/"
cp .tmp/SDL2-2.32.10/LICENSE.txt "$tmp/assets/notices/SDL2.txt"
for f in chipnomad_lib/external/{*/[Ll][Ii][Cc]*,signalsmith/signalsmith-linear/LICENSE.txt}; do
    [[ -f $f ]] || continue
    cp "$f" "$tmp/assets/notices/$(basename "$(dirname "$f")")-$(basename "$f")"
done
sed 's/<manifest /<manifest package="com.paiheulevrai.choochootracker" /; /android:versionCode=/d; s/ android:versionName="1.0"//;' "$src/main/AndroidManifest.xml" > "$tmp/AndroidManifest.xml"
aapt2 compile --dir "$src/main/res" -o "$tmp/main.zip"
aapt2 compile --dir "$src/store/res" -o "$tmp/store.zip"
aapt2 link -I "$jar" --manifest "$tmp/AndroidManifest.xml" --rename-manifest-package "$id" \
    --version-code "${VERSION_CODE:-131}" --version-name "${version:?Missing Android versionName}" --min-sdk-version 26 --target-sdk-version 36 \
    -A "$tmp/assets" --java "$tmp/java" -o "$tmp/base.apk" "$tmp/main.zip" "$tmp/store.zip"
javac --release 8 -classpath "$jar" -d "$tmp/classes" $(find "$tmp/java" "$src/main/java" -name '*.java')
jar cf "$tmp/classes.jar" -C "$tmp/classes" .
d8 --min-api 26 --lib "$jar" --output "$tmp" "$tmp/classes.jar"
cp "$src/main/jniLibs/arm64-v8a/libSDL2.so" "$out/android-arm64/libchipnomad.so" "$tmp/lib/arm64-v8a/"
(cd "$tmp" && zip -q -0 base.apk classes.dex lib/arm64-v8a/*.so)
zipalign -P 16 4 "$tmp/base.apk" "$tmp/aligned.apk"
apksigner sign --ks "$CCT_KEYSTORE_FILE" --ks-key-alias "${CCT_KEY_ALIAS:?}" \
    --ks-pass env:CCT_KEYSTORE_PASSWORD --key-pass env:CCT_KEY_PASSWORD --out "$apk" "$tmp/aligned.apk"
apksigner verify --verbose --print-certs "$apk"
zipalign -c -P 16 4 "$apk"
aapt dump badging "$apk" > "$tmp/info"
grep -F "package: name='$id'" "$tmp/info"
grep -F "launchable-activity: name='com.paiheulevrai.choochootracker.ChooChooTrackerActivity'" "$tmp/info"
sha256sum "$apk"
