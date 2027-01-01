#!/bin/sh
# The port as one file for Linux: port/app/appimage.sh       -> "build/Champions of Norrath.AppImage"
# APPIMAGETOOL and RUNTIME: the two files from github.com/AppImage (appimagetool, type2-runtime). Nothing of the game is in it.
set -e
cd "$(dirname "$0")/../.."
port/app/build.sh
D=build/AppDir
mkdir -p $D/usr/bin $D/usr/lib
strip -o $D/usr/bin/champions build/port/champions
cp -L "$(ldd build/port/champions | awk '/libSDL3/{print $3}')" $D/usr/lib/libSDL3.so.0
port/app/licences.sh $D/usr/share/licenses/champions "${SDL_LICENCE:-/usr/share/doc/libsdl3-0/copyright}"
cp port/app/icon.png $D/champions.png
cat > $D/champions.desktop <<'F'
[Desktop Entry]
Type=Application
Name=Champions of Norrath
Exec=champions
Icon=champions
Categories=Game;RolePlaying;
F
cat > $D/AppRun <<'F'
#!/bin/sh
export LD_LIBRARY_PATH="$APPDIR/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$APPDIR/usr/bin/champions" "$@"
F
chmod +x $D/AppRun
ARCH=x86_64 "$APPIMAGETOOL" --appimage-extract-and-run --runtime-file "$RUNTIME" $D "build/Champions of Norrath.AppImage"
