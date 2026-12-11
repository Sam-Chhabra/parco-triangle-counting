# Running the experiments on a cluster

Two clusters are covered: the UniTN HPC cluster `hpc3` (PBS, sections 1-4) and
the DISI department cluster (SLURM, last section). Only the DISI path has been
run; it produced `results/cluster-disi-1547419/`. The PBS job has not been run,
because we had no working `hpc3` login during the project, so treat sections
1-4 as a starting point.

## UniTN HPC cluster (PBS, untested)

Everything below is copy-and-paste. Replace `USERNAME` with your UniTN username.
The job builds the code on the compute node (`-march=native` must match the
node that runs it), runs `scripts/run_suite.sh`, and writes the raw CSV files to
`results/cluster-<jobid>/`.

## 1. Connect and copy the repository (from your laptop)

1. Connect the GlobalProtect VPN (portal `vpn-mfa.icts.unitn.it`).
2. Open PowerShell (Windows) or a terminal (macOS/Linux) in the folder where
   you saved `parco-triangle-counting.tar.gz` and copy it to your cluster home
   (Windows 10/11 include `ssh` and `scp`):

   ```bash
   scp parco-triangle-counting.tar.gz USERNAME@hpc3-login.unitn.it:~/
   ```

3. Log in and unpack it there (unpacking on Linux keeps the file permissions):

   ```bash
   ssh USERNAME@hpc3-login.unitn.it
   tar xzf parco-triangle-counting.tar.gz
   cd ~/parco-triangle-counting
   ```

## 2. Download the graphs (login node, about 670 MB, one time)

```bash
bash scripts/fetch_datasets.sh
```

If the login node cannot reach snap.stanford.edu, run the same command on your
laptop (Git Bash or WSL) and copy `data/gz/` with
`scp -r data/gz USERNAME@hpc3-login.unitn.it:~/parco-triangle-counting/data/`.

## 3. Submit the jobs

Two jobs of about 1.5 h and 2.5 h on a 32-core node (each well under the 6 h
limit of `shortCPUQ`):

```bash
qsub -v EXPERIMENTS="env validate scaling micro" scripts/cluster/tc_suite.pbs
qsub -v EXPERIMENTS="env orient schedule rmat partition sync affinity" scripts/cluster/tc_suite.pbs
qstat -u $USER            # Q = queued, R = running; empty when finished
```

The default request is `select=1:ncpus=32:mem=48gb`. If `pbsnodes -aS` shows
nodes with more cores (for example 48 or 64), edit the `#PBS -l select` line in
`scripts/cluster/tc_suite.pbs`; the suite uses every core it receives
(threads 1, 2, 4, 8, 12, 16, 24, 32, ... up to `NCPUS`). For the cleanest
timings add `#PBS -l place=excl` (whole node, may wait longer in the queue).

Progress is logged to `results/cluster-<jobid>/job.log`.

Optional external baseline (GAP benchmark `tc`, about 20 min): clone it once on
the login node, then add `GAP=1` to the first job:

```bash
git clone https://github.com/sbeamer/gapbs.git ext/gapbs && git -C ext/gapbs checkout 941462c7c42e
qsub -v EXPERIMENTS="env validate scaling micro",GAP=1 scripts/cluster/tc_suite.pbs
```

## 4. Bring the results back

From your laptop (VPN on):

```bash
scp -r USERNAME@hpc3-login.unitn.it:~/parco-triangle-counting/results/cluster-* parco-triangle-counting/results/
```

Then upload the `results/cluster-*` folders (zipped) to the project, or
regenerate figures and tables yourself:

```bash
python3 scripts/analyze.py results/cluster-<jobid-A> results/cluster-<jobid-B>
```

## Interactive alternative

```bash
qsub -I -q shortCPUQ -l select=1:ncpus=32:mem=48gb -l walltime=04:00:00
cd ~/parco-triangle-counting && module load GCC/13.3.0 && make -j
bash scripts/run_suite.sh results/cluster-interactive env validate scaling
```

Run computations only on compute nodes (job or `qsub -I`), never on the login node.

## DISI cluster (SLURM)

The same suite runs on the DISI department cluster (login node
`baldo.disi.unitn.it`, UniTN network or VPN) with `scripts/cluster/tc_suite.slurm`.
The cluster's submit rules require `-N`, `-n`, `--cpus-per-task` and a GPU
count, and allow at most 8 CPUs for a job without a GPU (`--gres=gpu:0`). The
CPU-only partition `cpu` no longer exists, so the job runs in `edu-thesis`.
The cluster wiki asks that downloads do not run on the login node and that the
cluster is not used for storage. Download the graphs on your laptop
(`bash scripts/fetch_datasets.sh`, about 650 MB into `data/gz/`) and copy them
next to the repository:

```bash
scp -r data/gz USERNAME@baldo.disi.unitn.it:~/parco-triangle-counting/data/
```

The run in `results/cluster-disi-1547419/` (edu01, Intel Xeon Silver 4309Y,
4 cores with 2 hardware threads each, all on NUMA node 0) was submitted from
the repository root with this command (also in its `sbatch_command.txt`):

```bash
sbatch --partition=edu-thesis --nodelist=edu01 --gres=gpu:0 --cpus-per-task=8 --mem=48G --time=06:00:00 \
  --export=ALL,EXPERIMENTS="env validate scaling micro affinity",GAP=1,RUNS=5,NCPUS=8,GCC_MODULE=GCC/13.3.0 \
  scripts/cluster/tc_suite.slurm
squeue -u $USER
```

`GAP=1` needs the GAP sources in `ext/gapbs`: clone them on your laptop (the
`git clone` command is in the PBS section above) and copy `ext/gapbs` together
with `data/gz`.

`NCPUS=8` makes the suite run 1, 2, 3, 4, 6 and 8 threads: 1-4 on separate
cores, while 6 and 8 put a second thread on two or on all four cores
(`OMP_PLACES=cores` gives 4 places of 2 hardware threads). The job ran in 52 minutes.
The cluster is not meant for storage: copy `results/cluster-disi-<jobid>/`
back and delete `data/gz/` afterwards.
