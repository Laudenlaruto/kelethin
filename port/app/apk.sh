#!/bin/sh
# The port as an Android app: port/app/apk.sh       -> "build/Champions of Norrath.apk"        TESTS=1: one that takes arguments (Kelethin.java) and can be looked into
# Needs Google's tools and SDL's package in build/android (docs/android.md). Signed with a key made here: a new key means that the old app has to be removed first. Nothing of the game is in it.
set -e
cd "$(dirname "$0")/../.."
ANDROID=1 port/app/build.sh
S=build/android/sdk B=$(ls -d build/android/sdk/build-tools/* | tail -1) J=$(ls build/android/sdk/platforms/*/android.jar | tail -1) AAR=build/android/sdl/aar W=build/port-android/apk O="build/Champions of Norrath.apk"
STRIP=$(ls $S/ndk/*/toolchains/llvm/prebuilt/*/bin/llvm-strip | tail -1)
mkdir -p $W/lib/arm64-v8a $W/classes
"$STRIP" -o $W/lib/arm64-v8a/libmain.so build/port-android/libmain.so
"$STRIP" -o $W/lib/arm64-v8a/libSDL3.so $AAR/prefab/modules/SDL3-shared/libs/android.arm64-v8a/libSDL3.so
javac -nowarn --release 11 -cp "$J:$AAR/classes.jar" -d $W/classes port/app/android/Kelethin.java
"$B/d8" --release --min-api 29 --lib "$J" --output $W $AAR/classes.jar $W/classes/faydark/champions/*.class
"$B/aapt2" link -I "$J" --manifest port/app/android/AndroidManifest.xml ${TESTS:+--debug-mode} -o $W/plain.apk
cp port/app/fonts/LibreCaslonDisplay-OFL.txt port/app/fonts/SortsMillGoudy-OFL.txt build/android/sdl/LICENSE.txt $W/
(cd $W && zip -q plain.apk classes.dex && zip -q -0 plain.apk lib/arm64-v8a/*.so && mkdir -p assets && mv LICENSE.txt "assets/SDL3 licence.txt" && mv LibreCaslonDisplay-OFL.txt SortsMillGoudy-OFL.txt assets/ && zip -q plain.apk assets/*)
"$B/zipalign" -f -P 16 4 $W/plain.apk $W/whole.apk
K=build/android/key.jks
[ -f $K ] || keytool -genkeypair -keystore $K -storepass android -keypass android -alias key -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Kelethin" 2> /dev/null
"$B/apksigner" sign --ks $K --ks-pass pass:android --out "$O" $W/whole.apk
du -h "$O"
