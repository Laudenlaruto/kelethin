#!/bin/sh
# Every level with its objects, several at a time: port/objecttest/run.sh IMAGE [random number]
cd "$(dirname "$0")/../.." || exit 1
O=build/port/objects; mkdir -p $O; rm -f $O/*.txt
./build/port/objecttest "$1" levels | grep -v ::  > $O/levels || exit 1
export IMAGE="$1" RANDOM_LEVEL="${2:-1234}" O
xargs -P 6 -I{} sh -c './build/port/objecttest "$IMAGE" {} $RANDOM_LEVEL > $O/{}.txt 2>&1' < $O/levels
while read -r l; do r=$(grep "^$l .*objects" $O/$l.txt | tail -1); echo "${r:-$l CRASHED}"; done < $O/levels > $O/summary
grep -v "the same$" $O/summary | cut -c1-240
awk '/the same$/{n++} {o+=$2; p+=$4; b+=$6} END{print n+0 " of " NR " levels the same; " o " objects, " p " poses, " b " bones"}' $O/summary
[ -s $O/summary ] && ! grep -qv "the same$" $O/summary
