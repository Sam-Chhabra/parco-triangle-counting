# Parallel triangle counting with OpenMP (PARCO Deliverable 1)

Exact triangle counting on simple undirected graphs, parallelized with OpenMP.
Course: *Introduction to Parallel Computing*, University of Trento, a.y. 2026-27.
Author: Samrath Singh Chhabra (237275), samrathsingh.chhabra@studenti.unitn.it

Repository: https://github.com/Sam-Chhabra/parco-triangle-counting

The report is in [`report/report.pdf`](report/report.pdf); every figure and table
in it is regenerated from the raw CSV files in `results/` by `scripts/analyze.py`.

## What is implemented

| Stage | File | Notes |
|---|---|---|
| Edge-list reader | `src/graph.cpp` | SNAP text format (`#`/`%` comments, extra columns ignored), parallel parsing, ids compacted monotonically to `[0, n)` |
| Simple undirected CSR | `src/graph.cpp` | symmetrize, drop self-loops and duplicate edges, sorted adjacency lists |
| Orientation (DAG `G+`) | `src/graph.cpp` | `id` (u→v iff u<v), `degree` (by (degree, id)), `degree-relabel` (same order, vertices renumbered by rank) |
| Counting kernels | `src/count.cpp` | `merge` (branch-free two-pointer), `gallop` (exponential + binary search), `hash` (per-thread bitmap) |
| Parallelization | `src/count.cpp` | `omp for schedule(runtime)` over vertices or over edges of `G+`; `reduction(+)`, or (ablation) a shared `omp atomic` counter / an unpadded per-thread array |
| Sequential baseline | `src/count.cpp` | same kernels without any OpenMP construct (`--seq`) |
| Reference counter | `src/count.cpp` | independent u<v<w check with binary search, used by `--verify` |
| Work model + schedule simulator | `src/model.cpp` | exact merge cost per vertex task (instrumented kernel); predicted imbalance of `static`/`dynamic`/`guided` |
| Microbenchmarks | `src/microbench.cpp` | STREAM-like triad bandwidth, in-cache merge and bitmap loop speed |
| Tests | `tests/test_tc.cpp` | 66,310 checks: tiny graphs with known counts, random graphs vs brute force, every variant, thread count and schedule |

## Build and test

Requirements: a C++17 compiler with OpenMP (GCC ≥ 9), GNU make, bash, curl;
Python 3 with numpy, pandas and matplotlib for the plots.

```bash
make            # bin/tc, bin/test_tc, bin/microbench
make test       # unit tests + CLI checks on tests/graphs
```

Compiler flags (Makefile): `-O3 -march=native -std=c++17 -fopenmp -Wall -Wextra -DNDEBUG`.
The binary embeds the git commit and the flags and writes them to every CSV row.

## Run

```bash
bash scripts/fetch_datasets.sh                  # SNAP graphs -> data/gz/ (SHA-256 checked)
gunzip -c data/gz/com-youtube.ungraph.txt.gz > /tmp/youtube.txt
OMP_PROC_BIND=close OMP_PLACES=cores \
  bin/tc /tmp/youtube.txt --orient degree-relabel --kernel merge,hash \
         --threads 1,2,4 --schedule dynamic:64 --seq --runs 10 --verify
```

Main options: `--orient id,degree,degree-relabel`, `--kernel merge,gallop,hash`,
`--partition vertex,edge`, `--sync reduction,atomic,shared-array`,
`--threads 1,2,4`, `--schedule static,dynamic:64,guided:1`, `--runs`, `--warmup`,
`--verify`, `--expect N`, `--model`, `--csv/--prep-csv/--stats-csv/--model-csv FILE`.
Synthetic graphs: `bin/tc "rmat:scale=20,ef=16,a=0.57,b=0.19,c=0.19,seed=1"`.

Timing protocol: input reading, CSR construction and orientation are timed
separately from the counting phase; each configuration gets 1 warm-up run and
10 timed runs (5 for com-LiveJournal and com-Orkut), interleaved across
configurations; we report the median and the 90th percentile (nearest rank).

## Reproduce the experiments

```bash
DATA_GZ=data/gz bash scripts/run_suite.sh results/<machine>   # all experiments
python3 scripts/analyze.py results/<machine>               # figures + tables
```

The report's figures come from both platforms:
`python3 scripts/analyze.py results/local-4c --second results/cluster-disi-1547419`
(the bare-metal run replaces the efficiency panels of the scaling figure and
adds its numbers to `results/local-4c/summary.md`);
`python3 scripts/analyze.py results/cluster-disi-1547419` writes that run's own
summary (validation, GAP, binding, microbenchmarks).

External baseline: `scripts/gap_baseline.sh OUTDIR [threads ...]` clones the
[GAP Benchmark Suite](https://github.com/sbeamer/gapbs) at a pinned commit
(`941462c7c42e`), compiles its `tc` with the same flags, runs it on every
dataset (1 warm-up + 10 trials, 5 for the two largest graphs), checks its count
against SNAP and writes `OUTDIR/gap.csv`; `analyze.py` compares it with our
orientation + counting time.

## Results in this repository

`results/local-4c/` holds every raw timing behind the report, measured on a
4-vCPU KVM virtual machine (Intel Xeon, Ubuntu 24.04, GCC 13.3.0): `env.txt`
(CPU, compiler, OpenMP environment), `unit_tests.txt`, one CSV per experiment
(one row per timed run, with host, binding and code commit `d4d30a2`), the GAP
baseline (`gap.csv`), the suite log, and the `summary.md`, `figures/` and
`tables/` that `analyze.py` writes. `report/figures` and `report/tables` are
copies of those outputs.

`results/cluster-disi-1547419/` holds the bare-metal run (DISI cluster, SLURM
job 1547419 on edu01: Intel Xeon Silver 4309Y, 4 cores with 2 hardware threads
each, GCC 13.3.0; scaling, affinity, microbenchmarks, GAP baseline; 5 timed runs
per configuration), with the submitted job script and `sbatch` command. It ran
the package of commit `3e2458a`, whose sources are identical to `d4d30a2`.

Main numbers: all 8,032 timed runs on the VM and 1,302 on bare metal return
SNAP's triangle counts; with degree-relabel and `dynamic,64` the 4-thread
speedup is 3.3-5.0 on every graph above a million edges except roadNet-CA
(2.7-2.9) on the VM and 3.76-3.96 on bare metal, where a second hardware thread
per core reaches up to 6.3; the bitmap kernel is 1.2-5.8x faster than merge on
10 of 12 graphs; including orientation it is 1.6x (VM) and 1.4x (bare metal,
8 threads) faster than GAP's `tc` (geometric mean over the 12 graphs).

## Cluster

On the UniTN cluster (PBS), from the repository root on the login node:

```bash
bash scripts/fetch_datasets.sh
qsub scripts/cluster/tc_suite.pbs       # see scripts/cluster/README.md
```

On the DISI cluster (SLURM), `scripts/cluster/tc_suite.slurm`; the exact
`sbatch` command and the cluster's limits are in `scripts/cluster/README.md`.

## Datasets

`scripts/datasets.csv` lists every graph with its URL, SHA-256 and the triangle
count published by SNAP; the `validate` experiment checks that our count equals
it. Directed SNAP graphs are symmetrized (an edge in either direction becomes
one undirected edge); self-loops and duplicates are removed.

## Repository layout

```
src/            C++ sources (tc driver, graph, kernels, model, microbenchmark)
tests/          unit tests and tiny graphs with known counts
scripts/        dataset download, experiment suite, analysis, PBS and SLURM jobs
results/<host>/ raw CSV samples, environment description, figures, tables
report/         LaTeX source and PDF of the report
```
