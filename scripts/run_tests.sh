#!/usr/bin/env bash
# Run the tc driver on the tiny graphs in tests/graphs with every orientation,
# kernel, partition, sync policy, 1-4 threads and three schedules; --verify
# compares with the reference counter and --expect with the known count.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
fail=0
tail -n +2 "$ROOT/tests/graphs/expected.csv" | while IFS=, read -r file tri; do
  if "$ROOT/bin/tc" "$ROOT/tests/graphs/$file" --orient id,degree,degree-relabel --kernel merge,gallop,hash \
      --partition vertex,edge --sync reduction,atomic,shared-array --threads 1,2,3,4 \
      --schedule static,dynamic:1,guided:1 --seq --runs 1 --warmup 0 --prep-runs 1 \
      --verify --expect "$tri" --quiet; then
    echo "ok    $file ($tri triangles)"
  else
    echo "FAIL  $file"; exit 1
  fi
done
