#!/usr/bin/env bash
# Download the SNAP edge lists listed in scripts/datasets.csv into data/gz/
# and check their SHA-256. Run on a machine with internet access; for a cluster,
# follow its rules (for the DISI cluster: run it on your laptop and copy data/gz
# with scp, see scripts/cluster/README.md).
#
#   scripts/fetch_datasets.sh                 # all datasets
#   scripts/fetch_datasets.sh ca-HepTh com-DBLP
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DEST="${DATA_GZ:-$ROOT/data/gz}"
mkdir -p "$DEST"
want=("$@")
tail -n +2 "$ROOT/scripts/datasets.csv" | while IFS=, read -r name file url tri sha kind; do
  if [ ${#want[@]} -gt 0 ] && [[ ! " ${want[*]} " =~ " ${name} " ]]; then continue; fi
  if [ ! -s "$DEST/$file" ]; then
    echo "downloading $name"
    curl -fsSL --retry 3 -o "$DEST/$file.part" "$url"
    mv "$DEST/$file.part" "$DEST/$file"
  fi
  got=$(sha256sum "$DEST/$file" | cut -d' ' -f1)
  if [ "$got" != "$sha" ]; then echo "checksum mismatch for $file" >&2; exit 1; fi
  echo "ok  $name  ($file)"
done
