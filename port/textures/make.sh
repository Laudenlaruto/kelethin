#!/bin/bash
# The game's textures in four times the size, from what it has written itself (WRITE_TEXTURES=folder): port/textures/make.sh WRITTEN UPSCALER OUT [strength]
#   UPSCALER: the unpacked folder of Real-ESRGAN (github.com/xinntao/Real-ESRGAN, realesrgan-ncnn-vulkan). OUT becomes the folder "textures" beside the saved games.
# It goes on where it stopped, takes only what is not there yet, and waits while somebody plays. Textures of the game are the game's: nothing of this may be passed on.
set -u
FROM=$(cd "$1" && pwd) || exit 1; UP=$(cd "$2" && pwd) || exit 1; mkdir -p "$3"; OUT=$(cd "$3" && pwd); STRENGTH=${4:-0.8}
cd "$(dirname "$0")/../.." || exit 1
MIX=build/port/mix; [ -x $MIX ] || { mkdir -p build/port; c++ -std=c++20 -O3 port/textures/mix.cpp $(pkg-config --cflags --libs sdl3) -o $MIX || exit 1; }
W=$(mktemp -d) || exit 1; trap 'rm -rf "$W"' EXIT
while :; do
    while pgrep -f "Norrath.app/Contents/MacOS/champions" > /dev/null; do sleep 20; done
    rm -rf "$W/in" "$W/up"; mkdir "$W/in" "$W/up"
    # not what is only a few pixels wide: there is nothing to add
    comm -23 <(cd "$FROM" && ls | grep '^[0-9]*x[0-9]*-[0-9a-f]*\.png$' | awk -F'[x-]' '$1 > 8 && $2 > 8' | sort) <(cd "$OUT" && ls | sort) | head -n 60 > "$W/names"
    [ -s "$W/names" ] || break
    while read -r f; do cp "$FROM/$f" "$W/in/"; done < "$W/names"
    nice "$UP/realesrgan-ncnn-vulkan" -i "$W/in" -o "$W/up" -n realesrgan-x4plus -s 4 -m "$UP/models" -f png > "$W/log" 2>&1 || { tail -n 3 "$W/log"; exit 1; }
    # (it passes over links: these are copies)
    nice $MIX "$FROM" "$W/up" "$OUT" "$STRENGTH" < "$W/names" > "$W/mixed" || { cat "$W/mixed"; exit 1; }
    echo "$(ls "$OUT" | wc -l | tr -d ' ') done"
done
echo "all done"
