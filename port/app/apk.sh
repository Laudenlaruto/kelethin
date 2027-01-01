#!/bin/sh
# The port as an Android app: port/app/apk.sh       -> "build/Champions of Norrath.apk"        TESTS=1: one that takes arguments (Kelethin.java) and can be looked into; VERSION=1.2.3
# Needs Google's tools and SDL's package in build/android (docs/android.md). Signed with a key made here: a new key means that the old app has to be removed first. Nothing of the game is in it.
set -e
cd "$(dirname "$0")/../.."
ANDROID=1 port/app/build.sh
S=build/android/sdk B=$(ls -d build/android/sdk/build-tools/36* | head -1) J=build/android/sdk/platforms/android-36/android.jar AAR=build/android/sdl/aar W=build/port-android/apk O="build/Champions of Norrath.apk"
STRIP=$(ls $S/ndk/29*/toolchains/llvm/prebuilt/*/bin/llvm-strip | tail -1)
VERSION=${VERSION:-0.1.0}
CODE=$(echo "$VERSION" | awk -F'[.-]' '{print $1 * 10000 + $2 * 100 + $3}')        # Android only installs a higher one over a lower one
mkdir -p $W/lib/arm64-v8a $W/classes $W/res/mipmap-xxxhdpi
cp -R port/app/android/res $W/ && cp port/app/icon.png $W/res/mipmap-xxxhdpi/picture.png
"$STRIP" -o $W/lib/arm64-v8a/libmain.so build/port-android/libmain.so
"$STRIP" -o $W/lib/arm64-v8a/libSDL3.so $AAR/prefab/modules/SDL3-shared/libs/android.arm64-v8a/libSDL3.so
javac -nowarn --release 11 -cp "$J:$AAR/classes.jar" -d $W/classes port/app/android/Kelethin.java
"$B/d8" --release --min-api 29 --lib "$J" --output $W $AAR/classes.jar $W/classes/faydark/champions/*.class
"$B/aapt2" compile --dir $W/res -o $W/res.zip
"$B/aapt2" link -I "$J" --manifest port/app/android/AndroidManifest.xml --version-code "$CODE" --version-name "$VERSION" ${TESTS:+--debug-mode} -o $W/plain.apk $W/res.zip
port/app/licences.sh $W/assets build/android/sdl/LICENSE.txt
(cd $W && zip -q plain.apk classes.dex assets/* && zip -q -0 plain.apk lib/arm64-v8a/*.so)
"$B/zipalign" -f -P 16 4 $W/plain.apk $W/whole.apk
K=build/android/key.jks
[ -f $K ] || keytool -genkeypair -keystore $K -storepass android -keypass android -alias key -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Kelethin" 2> /dev/null
"$B/apksigner" sign --ks $K --ks-pass pass:android --out "$O" $W/whole.apk
du -h "$O"
