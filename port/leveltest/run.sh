#!/bin/sh
# All levels, several at a time: port/leveltest/run.sh IMAGE
cd "$(dirname "$0")/../.." || exit 1
for k in 0 1 2 3 4 5 6 7 8 9; do ./build/port/leveltest "$1" $k 10 > build/port/level$k.txt 2> build/port/level$k.err & done; wait
cat build/port/level?.txt | grep "bytes,\|stopped\|not found" | grep -v ": the same$" | sort | cut -c1-240
cat build/port/level?.err | c++filt | cut -c1-160 | sort | uniq -c | sort -rn | head -5
cat build/port/level?.txt | awk '/^levels/{gsub(",","");a+=$2;b+=$4;c+=$6;d+=$NF;n++} END{print a " levels compared, " b " words, " c " pointers; not the same: " d (n<10 ? "; " 10-n " RUNS CRASHED" : ""); exit n < 10 || d > 0}'
