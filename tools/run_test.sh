#!/bin/sh
# Build a test variant of SpeedTest in a scratch copy and run it headless in Nuance
# (on a hidden desktop, so it never takes focus).
# usage: tools/run_test.sh <scratch dir> "<TEST defines>" [seconds] [log pattern to stop at]
#   e.g. tools/run_test.sh /c/temp/st "-DTEST_LOG -DTEST_AUTOPLAY -DTEST_DEMO=0 -DTEST_DUMP" 60 done
# NUANCE: the Nuance.exe to use (default nuance-all).  NUANCE_CHIP / NUANCE_THREADS /
# NUANCE_DMATIME pass straight through; the default is Aries 2 with threads, as in
# "Aries 2 threads.bat".
# The results (speedtest_log.txt, frame dumps) land in the scratch dir.
set -e
here=$(cd "$(dirname "$0")" && pwd)
repo=$(dirname "$here")
dir=$1; defs=$2; secs=${3:-60}; pat=${4:-done}
: "${NUANCE:=/d/Emulation/Nuon/VLM2/nuance-all/Nuance.exe}"
: "${NUANCE_CHIP:=2}"
: "${NUANCE_THREADS:=1}"
export NUANCE_CHIP NUANCE_THREADS
[ -n "$dir" ] || { echo "usage: $0 <scratch dir> \"<TEST defines>\" [seconds] [pattern]"; exit 1; }
mkdir -p "$dir"
cp "$repo"/*.c "$repo"/*.h "$repo"/Makefile "$dir"/
cp "$repo"/*.s "$repo"/*.ycrcb "$repo"/*.raw "$dir"/ 2>/dev/null || true
[ -d "$repo/art" ] && cp -r "$repo/art" "$dir"/
cd "$dir"
rm -f ./*.o ./*.cof ./speedtest_log.txt ./*_*.raw
gmake TEST="$defs" speedtest.cof </dev/null 2>&1 | grep -iE "error|warning" || true
[ -f speedtest.cof ] || { echo "build failed"; exit 1; }
powershell -ExecutionPolicy Bypass -File "$(cygpath -w "$here/nuance_hidden.ps1")" \
    -Program "$(cygpath -w "$dir/speedtest.cof")" -Nuance "$(cygpath -w "$NUANCE")" -Seconds "$secs" -Pattern "$pat"
