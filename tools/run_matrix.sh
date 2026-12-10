#!/bin/sh
# Run every scripted test under several Nuance setups, one after the other (never in
# parallel: the runs would slow each other down), and print a summary per setup.
# usage: tools/run_matrix.sh <scratch dir> [setup ...]
#   setups: a2single a2threads a3threads a2nodma   (default: all four)
here=$(cd "$(dirname "$0")" && pwd)
dir=$1; shift
[ -n "$dir" ] || { echo "usage: $0 <scratch dir> [setup ...]"; exit 1; }
setups=${*:-a2single a2threads a3threads a2nodma}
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
    for t in "stars:-DTEST_DEMO=0" "pic:-DTEST_DEMO=1 -DTEST_BG=0" "black:-DTEST_DEMO=1 -DTEST_BG=2" "quad:-DTEST_DEMO=2"; do
        name=${t%%:*}; defs=${t#*:}
        "$here/run_test.sh" "$dir/$s/$name" "-DTEST_LOG -DTEST_AUTOPLAY $defs" 70 "menu ok" >/dev/null 2>&1
    done
    echo "=== $s"
    grep -h " count " "$dir/$s"/stars/speedtest_log.txt "$dir/$s"/pic/speedtest_log.txt "$dir/$s"/black/speedtest_log.txt 2>/dev/null
    grep -h "^quad active" "$dir/$s"/quad/speedtest_log.txt 2>/dev/null
    grep -h "menu ok" "$dir/$s"/*/speedtest_log.txt 2>/dev/null | wc -l | sed 's/^/menu ok after tests: /'
done
