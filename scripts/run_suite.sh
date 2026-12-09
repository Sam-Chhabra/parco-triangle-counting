#!/usr/bin/env bash
# Run the experimental suite on this machine and write raw CSV files.
#
#   scripts/run_suite.sh OUTDIR [experiment ...]
#
# Experiments (default: all, in this order):
#   env        machine, compiler and OpenMP description
#   validate   unit tests + sequential count vs reference counter and SNAP value
#   scaling    strong scaling of the main variants (degree-relabel; merge, hash)
#   orient     hypothesis: orientation x kernel at p=1 and p=PMAX, work model
#   schedule   OpenMP schedules / chunk sizes at p=PMAX + simulated imbalance
#   partition  vertex vs edge tasks
#   sync       reduction vs shared atomic counter vs per-thread array
#   affinity   OMP_PROC_BIND close / spread / false
#   rmat       controlled degree-skew sweep on R-MAT graphs
#   micro      memory bandwidth and in-cache kernel speed
#
# Environment variables:
#   THREADS    thread counts for strong scaling   (default 1 2 4 8 ... up to nproc)
#   PMAX       thread count of fixed-p experiments (default nproc)
#   RUNS       timed repetitions per configuration (default 10; >= 5)
#   DATASETS   dataset names (default: every row of scripts/datasets.csv)
#   DATA_GZ    directory with the downloaded .gz files (default data/gz)
#   DATA_TXT   directory for decompressed edge lists (default $TMPDIR/tc-data or data/txt)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${1:?usage: run_suite.sh OUTDIR [experiment ...]}"
shift || true
EXPS=("$@")
[ ${#EXPS[@]} -eq 0 ] && EXPS=(env validate scaling orient schedule partition sync affinity rmat micro)
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"

NPROC="${NCPUS:-$(nproc)}"
PMAX="${PMAX:-$NPROC}"
if [ -z "${THREADS:-}" ]; then
  THREADS=""
  for t in 1 2 3 4 6 8 12 16 24 32 48 64 96 128; do
    if [ "$t" -le "$NPROC" ]; then THREADS="$THREADS $t"; fi
  done
  case " $THREADS " in *" $NPROC "*) ;; *) THREADS="$THREADS $NPROC";; esac
fi
THREADS_CSV="$(echo $THREADS | tr ' ' ',')"
MODEL_P="$(echo $THREADS 64 | tr ' ' '\n' | sort -n | uniq | paste -sd, -)"
RUNS="${RUNS:-10}"
DATA_GZ="${DATA_GZ:-$ROOT/data/gz}"
if [ -z "${DATA_TXT:-}" ]; then
  if [ -n "${TMPDIR:-}" ] && [ -d "${TMPDIR}" ]; then DATA_TXT="$TMPDIR/tc-data"; else DATA_TXT="$ROOT/data/txt"; fi
fi
mkdir -p "$DATA_TXT"
if [ -z "${DATASETS:-}" ]; then DATASETS="$(tail -n +2 "$ROOT/scripts/datasets.csv" | cut -d, -f1 | tr '\n' ' ')"; fi

export OMP_PROC_BIND="${OMP_PROC_BIND:-close}"
export OMP_PLACES="${OMP_PLACES:-cores}"
export OMP_DYNAMIC=false

TC="$ROOT/bin/tc"
log() { echo "[$(date +%H:%M:%S)] $*"; }

field() {  # field NAME COLUMN
  awk -F, -v n="$1" -v c="$2" 'NR > 1 && $1 == n { print $c }' "$ROOT/scripts/datasets.csv"
}

graph_path() {  # decompress on first use
  local name="$1" file txt
  file="$(field "$name" 2)"
  txt="$DATA_TXT/${file%.gz}"
  if [ ! -s "$txt" ]; then
    [ -s "$DATA_GZ/$file" ] || { echo "missing $DATA_GZ/$file (run scripts/fetch_datasets.sh)" >&2; exit 1; }
    gunzip -c "$DATA_GZ/$file" > "$txt.part" && mv "$txt.part" "$txt"
  fi
  echo "$txt"
}

is_big() { case "$1" in com-LiveJournal|com-Orkut) return 0;; *) return 1;; esac; }
runs_for() { if is_big "$1"; then echo $(( RUNS < 5 ? RUNS : 5 )); else echo "$RUNS"; fi; }

for exp in "${EXPS[@]}"; do
  log "experiment $exp (threads: $THREADS; PMAX=$PMAX; runs=$RUNS)"
  case "$exp" in
  env)
    {
      echo "date: $(date -Is)"; echo "host: $(hostname)"; uname -a
      echo "commit: $(git -C "$ROOT" rev-parse HEAD 2>/dev/null || echo unknown)"
      echo "dirty: $(git -C "$ROOT" status --porcelain 2>/dev/null | wc -l) files"
      echo "compiler: $(${CXX:-g++} --version | head -1)"
      echo "flags: $(grep '^CXXFLAGS' "$ROOT/Makefile")"
      echo "nproc: $(nproc)  NCPUS: ${NCPUS:-unset}  PMAX: $PMAX  THREADS: $THREADS"
      echo "OMP_PROC_BIND=$OMP_PROC_BIND OMP_PLACES=$OMP_PLACES OMP_DYNAMIC=$OMP_DYNAMIC"
      echo; lscpu || true
      echo; (numactl -H || true) 2>/dev/null
      echo; free -g || true
      echo; OMP_DISPLAY_ENV=verbose "$TC" rmat:scale=4,ef=2 --runs 1 --warmup 0 --prep-runs 1 --quiet 2>&1 | head -40 || true
    } > "$OUT/env.txt" 2>&1
    ;;
  validate)
    "$ROOT/bin/test_tc" > "$OUT/unit_tests.txt" 2>&1 || { echo "unit tests failed" >&2; exit 1; }
    tail -1 "$OUT/unit_tests.txt"
    for d in $DATASETS; do
      g="$(graph_path "$d")"
      kernels="merge,gallop,hash"; is_big "$d" && kernels="merge,hash"
      "$TC" "$g" --label "$d" --orient degree-relabel,degree,id --kernel "$kernels" --seq --no-par \
        --runs 1 --warmup 0 --prep-runs 1 --verify --expect "$(field "$d" 4)" \
        --csv "$OUT/validate.csv" --prep-csv "$OUT/validate_prep.csv" --quiet
      log "  $d: count matches reference counter and SNAP ($(field "$d" 4))"
    done
    ;;
  scaling)
    for d in $DATASETS; do
      g="$(graph_path "$d")"
      "$TC" "$g" --label "$d" --orient degree-relabel --kernel merge,hash --threads "$THREADS_CSV" \
        --schedule dynamic:64 --seq --runs "$(runs_for "$d")" --warmup 1 --prep-runs 5 \
        --csv "$OUT/scaling.csv" --prep-csv "$OUT/prep.csv" --quiet
      log "  $d done"
    done
    ;;
  orient)
    for d in $DATASETS; do
      g="$(graph_path "$d")"
      kernels="merge,gallop,hash"; is_big "$d" && kernels="merge,hash"
      "$TC" "$g" --label "$d" --orient id,degree,degree-relabel --kernel "$kernels" --threads "1,$PMAX" \
        --schedule dynamic:64 --runs "$(runs_for "$d")" --warmup 1 --prep-runs 5 \
        --csv "$OUT/orient.csv" --prep-csv "$OUT/orient_prep.csv" --stats-csv "$OUT/stats.csv" \
        --model-csv "$OUT/model.csv" --model-p "$MODEL_P" \
        --model-schedule static,dynamic:1,dynamic:64,dynamic:1024,guided:1 --quiet
      log "  $d done"
    done
    ;;
  schedule)
    for d in $DATASETS; do
      g="$(graph_path "$d")"
      orients="degree-relabel"
      case "$d" in com-Youtube|wiki-Talk|as-Skitter|web-Google|ego-Facebook) orients="degree-relabel,id";; esac
      "$TC" "$g" --label "$d" --orient "$orients" --kernel merge,hash --threads "$PMAX" \
        --schedule static,static:1,dynamic:1,dynamic:16,dynamic:64,dynamic:256,dynamic:1024,dynamic:4096,guided:1,guided:64 \
        --runs "$(runs_for "$d")" --warmup 1 --prep-runs 1 --csv "$OUT/schedule.csv" --quiet
      log "  $d done"
    done
    ;;
  partition)
    for d in $DATASETS; do
      g="$(graph_path "$d")"
      orients="degree-relabel,id"
      is_big "$d" && orients="degree-relabel"
      "$TC" "$g" --label "$d" --orient "$orients" --kernel merge,gallop --partition vertex,edge --threads "$PMAX" \
        --schedule dynamic:64 --runs "$(runs_for "$d")" --warmup 1 --prep-runs 3 \
        --csv "$OUT/partition.csv" --prep-csv "$OUT/partition_prep.csv" --quiet
      log "  $d done"
    done
    ;;
  sync)
    for d in $DATASETS; do
      g="$(graph_path "$d")"
      "$TC" "$g" --label "$d" --orient degree-relabel --kernel merge,hash --sync reduction,atomic,shared-array \
        --threads "$PMAX" --schedule dynamic:64 --runs "$(runs_for "$d")" --warmup 1 --prep-runs 1 \
        --csv "$OUT/sync.csv" --quiet
      log "  $d done"
    done
    ;;
  affinity)
    for d in ${AFFINITY_DATASETS:-as-Skitter com-LiveJournal}; do
      g="$(graph_path "$d")"
      for bind in close spread false; do
        OMP_PROC_BIND=$bind OMP_PLACES=cores "$TC" "$g" --label "$d" --orient degree-relabel --kernel merge,hash \
          --threads "$THREADS_CSV" --schedule dynamic:64 --runs "$(runs_for "$d")" --warmup 1 --prep-runs 1 \
          --csv "$OUT/affinity.csv" --quiet
      done
      log "  $d done"
    done
    ;;
  rmat)
    for a in 0.25 0.35 0.45 0.55 0.65; do
      r=$(awk -v a="$a" 'BEGIN { printf "%.6f", (1 - a) / 3 }')
      "$TC" "rmat:scale=${RMAT_SCALE:-20},ef=16,a=$a,b=$r,c=$r,seed=1,permute=1" --label "rmat-a$a" \
        --orient id,degree,degree-relabel --kernel merge,gallop,hash --threads "1,$PMAX" --schedule dynamic:64 \
        --runs 5 --warmup 1 --prep-runs 3 --csv "$OUT/rmat.csv" --prep-csv "$OUT/rmat_prep.csv" \
        --stats-csv "$OUT/rmat_stats.csv" --model-csv "$OUT/rmat_model.csv" --model-p "1,$PMAX" \
        --model-schedule dynamic:64 --quiet
      log "  rmat a=$a done"
    done
    ;;
  micro)
    "$ROOT/bin/microbench" --threads "$THREADS_CSV" > "$OUT/micro.csv"
    cat "$OUT/micro.csv"
    ;;
  *) echo "unknown experiment $exp" >&2; exit 2;;
  esac
done
log "all done -> $OUT"
