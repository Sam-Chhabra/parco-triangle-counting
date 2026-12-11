# Parallel triangle counting with OpenMP (PARCO Deliverable 1)

Exact triangle counting on simple undirected graphs, parallelized with OpenMP.
Course: *Introduction to Parallel Computing*, University of Trento, a.y. 2026-27.
Author: Samrath Singh Chhabra (237275), samrathsingh.chhabra@studenti.unitn.it

Repository: https://github.com/Sam-Chhabra/PARCO-Computing-2027-237275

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
| Tests | `tests/test_tc.cpp` | 66,310 checks: tiny graphs with known counts and 41 random and R-MAT graphs against a brute force, for every variant with 1-4 and 7 threads and up to 5 schedules |

## Build and test

Requirements: a C++17 compiler with OpenMP (tested with GCC 13.3.0 and its libgomp),
GNU make, bash, curl; Python 3 with numpy, pandas and matplotlib for the plots.

```bash
make            # bin/tc, bin/test_tc, bin/microbench
make test       # unit tests + CLI checks on tests/graphs
```

Compiler flags (Makefile): `-O3 -march=native -std=c++17 -fopenmp -Wall -Wextra -DNDEBUG`.
The binary embeds the git commit and the flags and writes the commit to every CSV row.

OpenMP settings used for every measurement (exported by `scripts/run_suite.sh`):

| Setting | Value |
|---|---|
| `OMP_PROC_BIND` | `close` (the `affinity` experiment also runs `spread` and `false`) |
| `OMP_PLACES` | `cores` (on a node with 2 hardware threads per core, each place holds both) |
| `OMP_DYNAMIC` | `false` |
| `OMP_WAIT_POLICY` | not set (libgomp default) |
| threads | `--threads`, applied with `omp_set_num_threads` |
| schedule | `--schedule` (default `dynamic:64`), applied with `omp_set_schedule`; the counting loops use `schedule(runtime)` |

## Run

```bash
bash scripts/fetch_datasets.sh                  # SNAP graphs -> data/gz/ (SHA-256 checked)
gunzip -c data/gz/com-youtube.ungraph.txt.gz > /tmp/youtube.txt
OMP_PROC_BIND=close OMP_PLACES=cores \
  bin/tc /tmp/youtube.txt --orient degree-relabel --kernel merge,hash \
         --threads 1,2,4 --schedule dynamic:64 --seq --runs 10 --verify
```

Expected output after two header lines with the commit, compiler flags and host
(times depend on the machine; these are from the 4-vCPU VM of the report):

```
graph youtube: n=1134890 m=2987624 dmax=28754 davg=5.27 d2ratio=93.93  (records=2987624 self-loops=0 duplicates=0 isolated=0)
read 0.073 s, build CSR 0.064 s (median of 3)
orient degree-relabel 0.0283 s  dplus_max=164
reference count 3056386 (1.400 s)
triangles 3056386  transitivity 0.006219
orient         kernel part   sync         mode thr schedule       median_s      p90_s    imbal
degree-relabel merge  vertex reduction    seq    1 -               0.16467    0.17743    1.000
degree-relabel merge  vertex reduction    par    1 dynamic:64      0.16788    0.18310    1.000
degree-relabel merge  vertex reduction    par    2 dynamic:64      0.08857    0.09536    1.000
degree-relabel merge  vertex reduction    par    4 dynamic:64      0.04533    0.04619    1.001
degree-relabel hash   vertex reduction    seq    1 -               0.06530    0.07381    1.000
degree-relabel hash   vertex reduction    par    1 dynamic:64      0.06486    0.07470    1.000
degree-relabel hash   vertex reduction    par    2 dynamic:64      0.03445    0.04023    1.000
degree-relabel hash   vertex reduction    par    4 dynamic:64      0.01859    0.01978    1.000
```

3,056,386 is the count SNAP publishes for com-Youtube; `scripts/datasets.csv` lists it for every graph.

Main options: `--orient id,degree,degree-relabel`, `--kernel merge,gallop,hash`,
`--partition vertex,edge`, `--sync reduction,atomic,shared-array`,
`--threads 1,2,4`, `--schedule static,dynamic:64,guided:1`, `--runs`, `--warmup`,
`--verify`, `--expect N`, `--model`, `--csv/--prep-csv/--stats-csv/--model-csv FILE`.
Synthetic graphs: `bin/tc "rmat:scale=20,ef=16,a=0.57,b=0.19,c=0.19,seed=1"`.

Timing protocol: input reading, CSR construction and orientation are timed
separately from the counting phase; each configuration gets 1 warm-up run and
10 timed runs (5 for com-LiveJournal, com-Orkut and the R-MAT graphs, and 5 for
every configuration of the bare-metal run), interleaved across configurations;
we report the median and the 90th percentile (nearest rank).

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
(`941462c7c42e`), compiles its `tc` with the same optimization flags
(`-std=c++11 -O3 -march=native -fopenmp`), runs it on every
dataset (1 warm-up + 10 trials, 5 for the two largest graphs), checks its count
against SNAP and writes `OUTDIR/gap.csv`; `analyze.py` compares it with our
orientation + counting time.

## Where each claim of the report comes from

Files are in `results/local-4c/` (VM); "both platforms" means the file of the
same name in `results/cluster-disi-1547419/` (bare metal) as well. `analyze.py`
turns them into the figures, the tables and `summary.md`.

| Report item | Raw data |
|---|---|
| Table II (graphs, preprocessing, sequential time, 4-thread speedup) | `stats.csv`, `prep.csv`, `scaling.csv` |
| Fig. 1 (strong scaling) | `scaling.csv` on both platforms |
| Fig. 2 and the hypothesis paragraph (P1-P3, R-MAT, per-step costs) | `orient.csv`, `orient_prep.csv`, `stats.csv`, `rmat*.csv` |
| Fig. 3 and the scheduling paragraph | `schedule.csv`, `model.csv` |
| Partition, synchronization, binding | `partition*.csv`, `sync.csv`, `affinity.csv` (both platforms) |
| GAP comparison | `gap.csv`, `prep.csv`, `scaling.csv` (both platforms) |
| Triad bandwidth, in-cache loop speed | `micro.csv` (both platforms) |
| List-read rates, second hardware thread, busy-time ratios | `scaling.csv` (both platforms), `stats.csv`, `orient.csv` |
| Correctness | `unit_tests.txt`, `validate*.csv`, `python_check.txt`, the `triangles` column of every CSV |

## Results in this repository

`results/local-4c/` holds every raw timing behind the report, measured on a
4-vCPU KVM virtual machine (Intel Xeon, Ubuntu 24.04, GCC 13.3.0): `env.txt`
(CPU, compiler, OpenMP environment), `unit_tests.txt`, one CSV per experiment
(one row per timed run, with host, binding and code commit `5fd04bc`), the GAP
baseline (`gap.csv`), the suite log, `python_check.txt` (an independent
pure-Python count of the ten graphs below 12 million edges, all equal to SNAP's),
and the `summary.md`, `figures/` and `tables/` that `analyze.py` writes. `report/figures` and `report/tables` are
copies of those outputs.

`results/cluster-disi-1547419/` holds the bare-metal run (DISI cluster, SLURM
job 1547419 on edu01: Intel Xeon Silver 4309Y, 4 cores with 2 hardware threads
each, GCC 13.3.0; scaling, affinity, microbenchmarks, GAP baseline; 5 timed runs
per configuration), with the submitted job script and `sbatch` command. It ran
the package of commit `43471ec`, whose sources are identical to `5fd04bc`.
The CSV files and `env.txt` record the ids these two commits had when the runs
were made, `d4d30a2` (now `5fd04bc`) and `3e2458a` (now `43471ec`): the commit
messages were reworded afterwards, which changed the ids but no file.

Main numbers: all 8,032 timed runs on the SNAP graphs on the VM and 1,302 on
bare metal return SNAP's triangle counts; with degree-relabel and `dynamic,64` the 4-thread
speedup is 3.3-5.0 on every graph above a million edges except roadNet-CA
(2.7-2.9) on the VM and 3.76-3.96 on bare metal, where a second hardware thread
per core reaches up to 6.3; sequentially, the bitmap kernel is 1.2-5.8x faster than
merge on 10 of the 12 SNAP graphs; including orientation it is 1.6x (VM) and 1.4x (bare metal,
8 threads) faster than GAP's `tc` (geometric mean over the 12 graphs).

## Cluster

The bare-metal results come from the DISI cluster (SLURM):
`scripts/cluster/tc_suite.slurm`; the exact `sbatch` command, the cluster's
limits and how to bring the datasets there are in `scripts/cluster/README.md`.

`scripts/cluster/tc_suite.pbs` is a PBS version for the UniTN HPC cluster
(`hpc3`). It has not been run, because we had no working `hpc3` login during the
project; treat it as a starting point.

## Datasets

`scripts/datasets.csv` lists every graph with its URL, SHA-256 and the triangle
count published by SNAP; the `validate` experiment checks that our count equals
it. Directed SNAP graphs are symmetrized (an edge in either direction becomes
one undirected edge); self-loops and duplicates are removed.

## Repository layout

```
src/            C++ sources (tc driver, graph, kernels, model, microbenchmark)
tests/          unit tests and tiny graphs with known counts
scripts/        dataset download, experiment suite, analysis, SLURM job (and an untested PBS job)
results/<host>/ raw CSV samples, environment description, figures, tables
report/         LaTeX source and PDF of the report
```
