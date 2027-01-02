#!/bin/sh
# The setting "Balance": health and mana of each class, and each skill that hurts. port/balancetest/run.sh IMAGE [duels]: also how the skeleton fights
cd "$(dirname "$0")/../.." || exit 1
port/link.py balancetest port/balancetest/*.cpp port/playtest/play_game.cpp port/reference/start_game.cpp || exit 1
export IMAGE="$1" O=build/port/balance; mkdir -p $O; rm -f $O/*.txt
checks() {
    for race in 0 2 4 6 8; do echo "$race"; done
    for s in 49 35 41 38 9; do echo "0 $s"; done
    for s in 43 44 45 47 46; do echo "2 $s"; done
    for s in 16 17 20 21 22 34; do echo "4 $s"; done
    for s in 23 37 58 1 8 7 56 57 18 12 13 14; do echo "6 $s"; done
    for s in 4 6 36 5 42 49 9; do echo "8 $s"; done
    [ -n "$2" ] && for m in Orc Skeleton; do for w in "20 1 22" "38 1 38" "45 2 45" "62 3 50"; do echo "8 $m $w"; done; done
}
checks "$@" | tr ' ' _ | xargs -P 6 -n 1 sh -c 'perl -e "alarm 60; exec @ARGV or die" ./build/port/balancetest "$IMAGE" $(echo $0 | tr _ " ") > $O/$0.txt 2>&1 || echo "$0 FAILED"' > $O/failed
grep -hE "^class|difficulty" $O/*.txt | sort
cat $O/failed
[ ! -s $O/failed ]
