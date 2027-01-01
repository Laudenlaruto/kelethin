#!/bin/sh
# The port as a Mac program that runs without anything else installed: pc/app/bundle.sh [folder]       -> "build/Champions of Norrath.app"
# Signed for this machine only ("ad hoc"): others have to allow it in the system settings once. Nothing of the game is in it.
set -e
cd "$(dirname "$0")/../.."
pc/link.py champions pc/app/main.cpp pc/app/settings.cpp pc/app/canvas.cpp pc/app/letters.cpp pc/render/programs.cpp pc/render/gpu.cpp pc/playtest/play_game.cpp pc/reference/start_game.cpp pc/graphics/gs.cpp pc/graphics/vu1.cpp pc/graphics/chain.cpp pc/graphics/frame.cpp
A="${1:-build}/Champions of Norrath.app"
rm -rf "$A"
mkdir -p "$A/Contents/MacOS" "$A/Contents/Frameworks" "$A/Contents/Resources"
cp build/pc/champions "$A/Contents/MacOS/champions"
LIB=$(otool -L build/pc/champions | awk '/libSDL3/{print $1}')
cp "$LIB" "$A/Contents/Frameworks/libSDL3.0.dylib"
chmod u+w "$A/Contents/Frameworks/libSDL3.0.dylib"
install_name_tool -id @rpath/libSDL3.0.dylib "$A/Contents/Frameworks/libSDL3.0.dylib" 2> /dev/null
install_name_tool -change "$LIB" @executable_path/../Frameworks/libSDL3.0.dylib "$A/Contents/MacOS/champions" 2> /dev/null
LICENCE="$(dirname "$(dirname "$LIB")")/share/licenses/SDL3/LICENSE.txt"
[ -f "$LICENCE" ] && cp "$LICENCE" "$A/Contents/Resources/SDL3 licence.txt"
# the typefaces are in the program itself; their licence asks to come along
cp pc/app/fonts/LibreCaslonDisplay-OFL.txt "$A/Contents/Resources/Libre Caslon Display licence.txt"
cp pc/app/fonts/SortsMillGoudy-OFL.txt "$A/Contents/Resources/Sorts Mill Goudy licence.txt"
cat > "$A/Contents/Info.plist" <<'P'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>Champions of Norrath</string>
<key>CFBundleIdentifier</key><string>faydark.champions</string>
<key>CFBundleExecutable</key><string>champions</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>0.1</string>
<key>CFBundleVersion</key><string>1</string>
<key>LSApplicationCategoryType</key><string>public.app-category.role-playing-games</string>
<key>LSMinimumSystemVersion</key><string>27.0</string>
<key>NSHighResolutionCapable</key><true/>
<key>GCSupportsControllerUserInteraction</key><true/>
</dict></plist>
P
codesign --force --sign - "$A/Contents/Frameworks/libSDL3.0.dylib" 2> /dev/null
codesign --force --sign - "$A" 2> /dev/null
codesign --verify --deep "$A" && du -sh "$A" && otool -L "$A/Contents/MacOS/champions" | tail -n +2 | grep -v "/usr/lib\|/System"
