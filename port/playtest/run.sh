#!/bin/sh
# Every level played for some frames, several at a time: port/playtest/run.sh IMAGE [frames] [random number]
cd "$(dirname "$0")/../.." || exit 1
O=build/port/played; mkdir -p $O; rm -f $O/*.txt
[ -f build/port/layout.txt ] || port/reference/layout.py
./build/port/objecttest "$1" levels | grep -v :: > $O/levels || exit 1
export IMAGE="$1" FRAMES="${2:-300}" RANDOM_GAME="${3:-1234}" O
xargs -P 7 -n 1 sh -c 'perl -e "alarm shift; exec @ARGV or die" ${SECONDS_EACH:-45} ./build/port/playtest "$IMAGE" $0 $FRAMES $RANDOM_GAME > $O/$0.txt 2>&1' < $O/levels 2> /dev/null
while read -r l; do r=$(grep "^$l  *\([0-9]* frames\|different\|the reference\)" $O/$l.txt | tail -1); echo "${r:-$l CRASHED OR TOOK TOO LONG}"; done < $O/levels > $O/summary
grep -v "the same$" $O/summary | cut -c1-170
echo "$(grep -c "the same$" $O/summary) of $(wc -l < $O/levels | tr -d ' ') levels the same for $FRAMES frames"
awk "/the same\$/{f+=\$2;h+=\$8;d+=\$10;p+=\$12;m+=\$16}END{print f\" frames, \"h\" hits, \"d\" deaths, \"p\" hits on the player, \"m\" new objects\"}" $O/summary
[ -s $O/summary ] && ! grep -qv "the same$" $O/summary
