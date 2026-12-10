#!/bin/sh
# Run the tests in Nuance at the settings Stephen measured on the N501
# (DND-N501 vs Nuance.txt), one run after another, and print one line per step.
# usage: tools/run_n501.sh <scratch dir> [setup ...]
#   setups: a2single a2threads a3threads a2nodma   (default: a2single a2threads a3threads)
# Quad codes: MPEs * 10 + block (0 4x4, 1 8x8, 2 64x1, 3 16x16), + 100 for MPE 0 in asm.
here=$(cd "$(dirname "$0")" && pwd)
dir=$1; shift
[ -n "$dir" ] || { echo "usage: $0 <scratch dir> [setup ...]"; exit 1; }
setups=${*:-a2single a2threads a3threads}
STARS=2500,3250,3550,4800,7550,10750
BALLS=1,11,12,27,28,31,77,78,79,100,126,194
QUAD1=10,11,12,13,20,21,22,23,120,121,122,123
QUAD2=30,31,32,33,40,41,42,43,140,141,142,143
for s in $setups; do
    unset NUANCE_DMATIME
    case $s in
        a2single)  NUANCE_CHIP=2; NUANCE_THREADS=0 ;;
        a2threads) NUANCE_CHIP=2; NUANCE_THREADS=1 ;;
        a3threads) NUANCE_CHIP=3; NUANCE_THREADS=1 ;;
        a2nodma)   NUANCE_CHIP=2; NUANCE_THREADS=1; NUANCE_DMATIME=0; export NUANCE_DMATIME ;;
        *) echo "unknown setup $s"; continue ;;
    esac
    export NUANCE_CHIP NUANCE_THREADS
    for t in "turn:-DTEST_DEMO=0 -DTEST_SPEED=72 -DTEST_TURN=40 -DTEST_SCRIPT=$STARS" \
             "noturn:-DTEST_DEMO=0 -DTEST_SPEED=72 -DTEST_TURN=0 -DTEST_SCRIPT=$STARS" \
             "pic:-DTEST_DEMO=1 -DTEST_BG=0 -DTEST_SCRIPT=$BALLS" \
             "card:-DTEST_DEMO=1 -DTEST_BG=1 -DTEST_SCRIPT=$BALLS" \
             "black:-DTEST_DEMO=1 -DTEST_BG=2 -DTEST_SCRIPT=$BALLS" \
             "quad1:-DTEST_DEMO=2 -DTEST_SCRIPT=$QUAD1" \
             "quad2:-DTEST_DEMO=2 -DTEST_SCRIPT=$QUAD2"; do
        name=${t%%:*}; defs=${t#*:}
        "$here/run_test.sh" "$dir/$s/$name" "-DTEST_LOG -DTEST_AUTOPLAY $defs" 110 "menu ok" >/dev/null 2>&1
    done
    echo "=== $s"
    for n in turn noturn pic card black; do
        grep -h " count " "$dir/$s/$n/speedtest_log.txt" 2>/dev/null | sed "s/^/$n: /"
    done
    # Quad: the last once-a-second reading of each setting
    cat "$dir/$s"/quad1/speedtest_log.txt "$dir/$s"/quad2/speedtest_log.txt 2>/dev/null |
        awk '/^quad active/ { k = $3 " " $5 " " $7; if (!(k in v)) o[n++] = k; v[k] = $0 }
             END { for (i = 0; i < n; i++) print v[o[i]] }'
    grep -h "menu ok" "$dir/$s"/*/speedtest_log.txt 2>/dev/null | wc -l | sed 's/^/menu ok after tests (of 7): /'
done
