#!/bin/bash
# SLURM job for the DISI cluster (login node baldo.disi.unitn.it): build the
# code on the compute node and run the suite there. Submit from the repository
# root, for example:
#
#   sbatch --export=ALL,EXPERIMENTS="env validate scaling micro",GAP=1 scripts/cluster/tc_suite.slurm
#
# Results go to results/cluster-disi-<jobid>/ (raw CSV + env.txt + job.log).
# The suite uses one thread per physical core of the allocation
# (thread counts 1, 2, 3, 4, 6, 8, 12, ... up to that number).
#SBATCH --job-name=tc_suite
#SBATCH --partition=cpu
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=40
#SBATCH --mem=48G
#SBATCH --time=06:00:00
#SBATCH --output=tc_suite-%j.out
# For clean timings the job should not share the node; add --exclusive on the
# sbatch command line when the node is otherwise idle.

set -euo pipefail
cd "${SLURM_SUBMIT_DIR:-$(dirname "$0")/../..}"

if command -v module >/dev/null 2>&1; then
  module load "${GCC_MODULE:-gcc}" 2>/dev/null || true
fi

JOB="${SLURM_JOB_ID:-manual}"
OUT="results/cluster-disi-$JOB"
mkdir -p "$OUT"
exec > >(tee -a "$OUT/job.log") 2>&1
echo "job $JOB on $(hostname), SLURM_CPUS_PER_TASK=${SLURM_CPUS_PER_TASK:-?}"
g++ --version | head -1

# Physical cores inside this job's CPU set (hyperthreads count once).
expand() { local IFS=,; for r in $1; do if [[ $r == *-* ]]; then seq "${r%-*}" "${r#*-}"; else echo "$r"; fi; done; }
allowed="$(awk '/Cpus_allowed_list/ {print $2}' /proc/self/status)"
CORES="$(lscpu -p=CPU,Core,Socket | grep -v '^#' | awk -F, -v list=" $(expand "$allowed" | tr '\n' ' ')" \
  'index(list, " " $1 " ") {print $3 ":" $2}' | sort -u | wc -l)"
export NCPUS="${NCPUS:-$CORES}"
echo "allowed CPUs: $allowed -> $NCPUS physical cores"

make clean >/dev/null
make -j"$NCPUS" all

# Large graphs are decompressed to node-local scratch.
export DATA_TXT="${TMPDIR:-/tmp}/tc-data-$JOB"
mkdir -p "$DATA_TXT"
trap 'rm -rf "$DATA_TXT"' EXIT

bash scripts/run_suite.sh "$OUT" ${EXPERIMENTS:-env validate scaling micro}
# Optional external baseline (GAP=1): needs ext/gapbs, cloned on the login node.
if [ "${GAP:-0}" = 1 ]; then bash scripts/gap_baseline.sh "$OUT" "$NCPUS"; fi
echo "finished: $(date -Is)"
