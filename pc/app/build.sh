#!/bin/sh
# The program itself, on a Mac and on Linux: pc/app/build.sh       -> build/pc/champions
set -e
cd "$(dirname "$0")/../.."
pc/link.py champions pc/app/main.cpp pc/app/settings.cpp pc/app/canvas.cpp pc/app/letters.cpp pc/render/programs.cpp pc/render/gpu.cpp pc/playtest/play_game.cpp pc/reference/start_game.cpp pc/graphics/gs.cpp pc/graphics/vu1.cpp pc/graphics/chain.cpp pc/graphics/frame.cpp
