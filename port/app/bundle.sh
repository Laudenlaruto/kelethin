#!/bin/sh
# The port as a Mac program that runs without anything else installed: port/app/bundle.sh [folder]       -> "build/Champions of Norrath.app"        VERSION=1.2.3
# Signed for this machine only ("ad hoc"): others have to allow it in the system settings once. Nothing of the game is in it.
set -e
cd "$(dirname "$0")/../.."
port/app/build.sh
A="${1:-build}/Champions of Norrath.app"
rm -rf "$A"
mkdir -p "$A/Contents/MacOS" "$A/Contents/Frameworks" "$A/Contents/Resources"
cp build/port/champions "$A/Contents/MacOS/champions"
LIB=$(otool -L build/port/champions | awk '/libSDL3/{print $1}')
cp "$LIB" "$A/Contents/Frameworks/libSDL3.0.dylib"
chmod u+w "$A/Contents/Frameworks/libSDL3.0.dylib"
install_name_tool -id @rpath/libSDL3.0.dylib "$A/Contents/Frameworks/libSDL3.0.dylib" 2> /dev/null
install_name_tool -change "$LIB" @executable_path/../Frameworks/libSDL3.0.dylib "$A/Contents/MacOS/champions" 2> /dev/null
LICENCE="$(dirname "$(dirname "$LIB")")/share/licenses/SDL3/LICENSE.txt"
port/app/licences.sh "$A/Contents/Resources" "$LICENCE"
I=build/icon.iconset && mkdir -p $I
for s in 16 32 128 256 512; do sips -z $s $s port/app/icon.png --out $I/icon_${s}x$s.png > /dev/null; done
iconutil -c icns $I -o "$A/Contents/Resources/icon.icns"
cat > "$A/Contents/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>Champions of Norrath</string>
<key>CFBundleIdentifier</key><string>faydark.champions</string>
<key>CFBundleExecutable</key><string>champions</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>${VERSION:-0.1.0}</string>
<key>CFBundleVersion</key><string>${VERSION:-0.1.0}</string>
<key>CFBundleIconFile</key><string>icon</string>
<key>LSApplicationCategoryType</key><string>public.app-category.role-playing-games</string>
<key>LSMinimumSystemVersion</key><string>$(sw_vers -productVersion | cut -d. -f1).0</string>
<key>NSHighResolutionCapable</key><true/>
<key>GCSupportsControllerUserInteraction</key><true/>
</dict></plist>
P
codesign --force --sign - "$A/Contents/Frameworks/libSDL3.0.dylib" 2> /dev/null
codesign --force --sign - "$A" 2> /dev/null
codesign --verify --deep "$A" && du -sh "$A" && otool -L "$A/Contents/MacOS/champions" | tail -n +2 | grep -v "/usr/lib\|/System"
