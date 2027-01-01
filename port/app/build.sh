#!/bin/sh
# The program itself, on a Mac and on Linux: port/app/build.sh       -> build/port/champions, with ANDROID=1 build/port-android/libmain.so (apk.sh)
set -e
cd "$(dirname "$0")/../.."
NAME=champions
[ -n "$ANDROID" ] && NAME=libmain.so
port/link.py $NAME port/app/main.cpp port/app/pads.cpp port/app/touch.cpp port/app/testing.cpp port/app/meter.cpp port/app/saves.cpp port/app/character_game.cpp port/app/warp_game.cpp port/app/story_game.cpp port/app/settings.cpp port/app/canvas.cpp port/app/letters.cpp port/render/programs.cpp port/render/gpu.cpp port/playtest/play_game.cpp port/reference/start_game.cpp port/graphics/gs.cpp port/graphics/vu1.cpp port/graphics/chain.cpp port/graphics/frame.cpp
