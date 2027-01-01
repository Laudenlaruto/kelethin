#!/bin/sh
# What the game draws here and on the PS2, for every level, several at a time: pc/drawtest/run.sh IMAGE [frames]        WALK=1 and FIGHT=1 as in picture.cpp
cd "$(dirname "$0")/../.." || exit 1
O=build/pc/drawn; mkdir -p $O build/pc/frames; rm -f $O/*.txt
[ -f build/pc/layout.txt ] || pc/reference/layout.py
pc/link.py picture pc/drawtest/picture.cpp pc/playtest/play_game.cpp pc/playtest/compare.cpp pc/reference/*.cpp pc/graphics/gs.cpp pc/graphics/vu1.cpp pc/graphics/chain.cpp pc/graphics/frame.cpp || exit 1
pc/link.py objecttest pc/objecttest/*.cpp pc/reference/*.cpp > /dev/null && ./build/pc/objecttest "$1" levels | grep -v :: > $O/levels || exit 1
export IMAGE="$1" FRAMES="${2:-24}" O EVERY=1
xargs -P 9 -n 1 sh -c 'perl -e "alarm shift; exec @ARGV" ${SECONDS_EACH:-100} ./build/pc/picture "$IMAGE" $0 $FRAMES build/pc/frames/$0.png both > $O/$0.txt 2>&1' < $O/levels 2> /dev/null
while read -r l; do grep -aq "the lists are the same" $O/$l.txt || echo "$l: $(grep -a "record\|differ\|crash\|stopped" $O/$l.txt | head -1 | cut -c1-150)"; done < $O/levels
echo "$(grep -al "the lists are the same" $O/*.txt | wc -l | tr -d ' ') of $(wc -l < $O/levels | tr -d ' ') levels draw the same for $FRAMES frames"
