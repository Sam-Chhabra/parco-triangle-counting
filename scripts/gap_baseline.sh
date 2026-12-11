#!/usr/bin/env bash
# External baseline: triangle counting of the GAP Benchmark Suite (Beamer et al.)
# on the same graphs, machine and compiler, with the same optimization flags.
#
#   scripts/gap_baseline.sh OUTDIR [threads ...]      (default threads: nproc)
#
# The script clones gapbs at a pinned commit into ext/gapbs (once), compiles
# src/tc.cc with -O3 -march=native -fopenmp (and GAP's own -std=c++11) and runs it on every dataset of
# scripts/datasets.csv. GAP reads plain edge lists (".el", no comment lines),
# so the SNAP header lines are stripped on the fly through a named pipe.
# GAP's "Trial Time" covers its relabelling heuristic, the optional relabel by
# degree and the count; compare it with our orientation + counting time.
#
# Output: OUTDIR/gap.csv  dataset,threads,trial,time_s,triangles,host,gap_commit
# The first trial of each run is a warm-up and is stored with trial = 0.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${1:?usage: gap_baseline.sh OUTDIR [threads ...]}"
shift || true
THREADS=("$@")
[ ${#THREADS[@]} -eq 0 ] && THREADS=("${NCPUS:-$(nproc)}")
RUNS="${RUNS:-10}"
GAP_COMMIT=941462c7c42e786e4e006a9211b0576ef78d23f7
EXT="${GAP_DIR:-$ROOT/ext}"
GAP="$EXT/bin/gap_tc"
DATA_GZ="${DATA_GZ:-$ROOT/data/gz}"
DATA_TXT="${DATA_TXT:-$ROOT/data/txt}"
if [ -z "${DATASETS:-}" ]; then DATASETS="$(tail -n +2 "$ROOT/scripts/datasets.csv" | cut -d, -f1 | tr '\n' ' ')"; fi
mkdir -p "$OUT" "$EXT/bin"
OUT="$(cd "$OUT" && pwd)"

export OMP_PROC_BIND="${OMP_PROC_BIND:-close}"
export OMP_PLACES="${OMP_PLACES:-cores}"
export OMP_DYNAMIC=false

if [ ! -x "$GAP" ]; then
  if [ ! -d "$EXT/gapbs" ]; then
    git clone https://github.com/sbeamer/gapbs.git "$EXT/gapbs"
    git -C "$EXT/gapbs" checkout -q "$GAP_COMMIT"
  fi
  ${CXX:-g++} -std=c++11 -O3 -march=native -fopenmp "$EXT/gapbs/src/tc.cc" -o "$GAP"
fi
gap_commit="$(git -C "$EXT/gapbs" rev-parse --short=12 HEAD 2>/dev/null || echo "$GAP_COMMIT")"

field() { awk -F, -v n="$1" -v c="$2" 'NR > 1 && $1 == n { print $c }' "$ROOT/scripts/datasets.csv"; }
is_big() { case "$1" in com-LiveJournal|com-Orkut) return 0;; *) return 1;; esac; }

csv="$OUT/gap.csv"
[ -s "$csv" ] || echo "dataset,threads,trial,time_s,triangles,host,gap_commit" > "$csv"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for d in $DATASETS; do
  file="$(field "$d" 2)"
  txt="$DATA_TXT/${file%.gz}"
  src=(cat "$txt")
  [ -s "$txt" ] || src=(gunzip -c "$DATA_GZ/$file")
  runs="$RUNS"; is_big "$d" && runs=$(( RUNS < 5 ? RUNS : 5 ))
  for p in "${THREADS[@]}"; do
    fifo="$tmp/$d.el"
    rm -f "$fifo"; mkfifo "$fifo"
    "${src[@]}" | grep -v '^[#%]' > "$fifo" &
    OMP_NUM_THREADS="$p" "$GAP" -f "$fifo" -s -n $((runs + 1)) -a > "$tmp/log" 2>&1
    wait
    tri="$(awk '/triangles/ { print $1 }' "$tmp/log")"
    expect="$(field "$d" 4)"
    [ "$tri" = "$expect" ] || { echo "GAP count for $d is $tri, SNAP says $expect" >&2; exit 1; }
    awk -v d="$d" -v p="$p" -v t="$tri" -v h="$(hostname)" -v c="$gap_commit" \
      '/^Trial Time/ { printf "%s,%s,%d,%s,%s,%s,%s\n", d, p, i++, $3, t, h, c }' "$tmp/log" >> "$csv"
    echo "[$(date +%H:%M:%S)] GAP $d p=$p: $(grep -m1 'Graph has' "$tmp/log"); median trial $(awk '/^Trial Time/ { if (i++) print $3 }' "$tmp/log" | sort -g | awk '{ a[NR] = $1 } END { print a[int((NR + 1) / 2)] }') s"
  done
done
