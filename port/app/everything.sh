#!/bin/sh
# Somebody who presses everything, in every level, several at a time: port/app/everything.sh IMAGE [pictures] [random number] [players]
#   PROGRAM=build/port-address/champions uses the one with memory checks (SANITIZE=address port/link.py ...); LEVELS="a b" only these
cd "$(dirname "$0")/../.." || exit 1
if [ "$1" = one ]; then
    mkdir -p "$O/$2-card"
    ASAN_OPTIONS=detect_container_overflow=0:allow_user_segv_handler=0 perl -e 'alarm shift; exec @ARGV or die' "${SECONDS_EACH:-110}" "$PROGRAM" "$IMAGE" --hidden --saves "$O/$2-card" --height 448 --fast --level "$2" \
        --players "$PLAYERS" --random "$NUMBER" --frames "$FRAMES" $EXTRA > "$O/$2.txt" 2>&1
    echo "exit $?" >> "$O/$2.txt"
    exit 0
fi
O=build/port/everything; rm -rf $O; mkdir -p $O
export O IMAGE="$1" FRAMES="${2:-1500}" NUMBER="${3:-1}" PLAYERS="${4:-1}" PROGRAM="${PROGRAM:-build/port/champions}"
[ -f build/port/drawn/levels ] || { echo "run port/drawtest/run.sh first: it lists the levels"; exit 1; }
if [ -n "$LEVELS" ]; then echo "$LEVELS" | tr ' ' '\n' > $O/levels; else cp build/port/drawn/levels $O/levels; fi
xargs -P "${JOBS:-8}" -n 1 port/app/everything.sh one < $O/levels 2> /dev/null
while read -r l; do
    grep -aq '^exit 0' $O/$l.txt || echo "$l: $(tail -n 1 $O/$l.txt) $(grep -a 'crashed\|not there yet\|ERROR: Add' $O/$l.txt | head -n 1 | cut -c1-90) $(grep -a -A6 'crashed\|ERROR: Add' $O/$l.txt | grep -a '^ *#*[0-9]' | awk '{print $4}' | head -n 5 | tr '\n' ' ' | cut -c1-240)"
done < $O/levels
echo "$(grep -al '^exit 0' $O/*.txt | wc -l | tr -d ' ') of $(wc -l < $O/levels | tr -d ' ') levels went well for $FRAMES pictures with $PLAYERS player(s), random number $NUMBER"
grep -ah -A2 'through a null' $O/*.txt | grep '^[01] ' | awk '{print $1, $4, $5, $6}' | paste - - | sort | uniq -c | sort -rn | head -n 30
! grep -aL "^exit 0" $O/*.txt | grep -q .        # for other programs: did all go well?
