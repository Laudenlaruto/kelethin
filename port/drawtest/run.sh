#!/bin/sh
# What the game draws here and on the PS2, for every level, several at a time: port/drawtest/run.sh IMAGE [frames]        WALK=1 and FIGHT=1 as in picture.cpp
cd "$(dirname "$0")/../.." || exit 1
O=build/port/drawn; mkdir -p $O build/port/frames; rm -f $O/*.txt
[ -f build/port/layout.txt ] || port/reference/layout.py
port/link.py picture port/drawtest/picture.cpp port/playtest/play_game.cpp port/playtest/compare.cpp port/reference/*.cpp port/graphics/gs.cpp port/graphics/vu1.cpp port/graphics/chain.cpp port/graphics/frame.cpp || exit 1
port/link.py objecttest port/objecttest/*.cpp port/reference/*.cpp > /dev/null && ./build/port/objecttest "$1" levels | grep -v :: > $O/levels || exit 1
export IMAGE="$1" FRAMES="${2:-24}" O EVERY=1
xargs -P 9 -n 1 sh -c 'perl -e "alarm shift; exec @ARGV or die" ${SECONDS_EACH:-100} ./build/port/picture "$IMAGE" $0 $FRAMES build/port/frames/$0.png both > $O/$0.txt 2>&1' < $O/levels 2> /dev/null
while read -r l; do grep -aq "the lists are the same" $O/$l.txt || echo "$l: $(grep -a "record\|differ\|crash\|stopped" $O/$l.txt | head -1 | cut -c1-150)"; done < $O/levels
good=$(grep -al "the lists are the same" $O/*.txt | wc -l | tr -d ' ') all=$(wc -l < $O/levels | tr -d ' ')
echo "$good of $all levels draw the same for $FRAMES frames"
[ "$good" = "$all" ] && [ "$all" -gt 0 ]
