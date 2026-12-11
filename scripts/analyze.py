#!/usr/bin/env python3
"""Regenerate every table and figure of the report from the raw CSV samples.

    python3 scripts/analyze.py RESULTS_DIR [RESULTS_DIR ...] [--out DIR]
                               [--second DIR [--second-label NAME]]

The CSV files written by scripts/run_suite.sh are read from every RESULTS_DIR
and concatenated (for example two cluster jobs). Outputs, in --out (default:
the first RESULTS_DIR):
    figures/*.pdf   figures of the report
    tables/*.tex    LaTeX tables of the report
    summary.md      every number quoted in the report, with its source

--second DIR adds a second platform (for example a cluster job): its strong
scaling replaces the efficiency panels of the scaling figure, and summary.md
gets its speedups, the gain from hardware threads, busy times and list-read
rates (computed with the exact work counts of the first platform).

Statistics: median and 90th percentile (nearest rank) of the timed runs.
Speedup S(p) = median T_seq / median T_p, efficiency E(p) = S(p) / p, where
T_seq is the sequential (no OpenMP) run of the same orientation and kernel.
"""
import argparse
import math
import os
import sys

import numpy as np
import pandas as pd
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.lines import Line2D  # noqa: E402
from matplotlib.ticker import FuncFormatter, LogLocator, NullFormatter, NullLocator  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Validated categorical order (blue, orange, aqua, yellow, magenta, green).
PAL = ["#257de0", "#f47230", "#00b894", "#f2a600", "#ee7fac", "#008a17"]
INK, INK2, GRID, AXIS = "#191919", "#666666", "#e7e7e7", "#c2c2c2"
KCOL = {"merge": PAL[0], "hash": PAL[1], "gallop": PAL[2]}
KMARK = {"merge": "o", "hash": "s", "gallop": "^"}
KNAME = {"merge": "merge", "hash": "bitmap", "gallop": "gallop"}
SCOL = {"static": PAL[0], "dynamic": PAL[1], "guided": PAL[2]}
# One marker per graph in the scaling figure, so that lines are told apart without color.
GMARK = ["o", "s", "^", "D", "v", "P"]


def gstyle(i):
    return dict(marker=GMARK[i % len(GMARK)], markersize=3.3, linewidth=0.9,
                markeredgecolor="white", markeredgewidth=0.35)

SHORT = {
    "ca-HepTh": "HepTh", "ca-CondMat": "CondMat", "ca-AstroPh": "AstroPh",
    "ego-Facebook": "Facebook", "com-DBLP": "DBLP", "roadNet-CA": "roadNet-CA",
    "web-Google": "web-Google", "com-Youtube": "Youtube", "wiki-Talk": "wiki-Talk",
    "as-Skitter": "Skitter", "com-LiveJournal": "LiveJournal", "com-Orkut": "Orkut",
}


def style():
    plt.rcParams.update({
        "font.family": "DejaVu Sans", "font.size": 7, "axes.titlesize": 7.5,
        "axes.labelsize": 7, "xtick.labelsize": 6.5, "ytick.labelsize": 6.5,
        "legend.fontsize": 6.3, "axes.edgecolor": AXIS, "axes.linewidth": 0.6,
        "axes.labelcolor": INK, "text.color": INK, "xtick.color": INK2,
        "ytick.color": INK2, "xtick.major.width": 0.6, "ytick.major.width": 0.6,
        "xtick.minor.width": 0.4, "ytick.minor.width": 0.4,
        "axes.grid": True, "grid.color": GRID, "grid.linewidth": 0.5,
        "grid.linestyle": "-", "axes.axisbelow": True,
        "axes.spines.top": False, "axes.spines.right": False,
        "legend.frameon": False, "lines.linewidth": 1.1, "lines.markersize": 3.6,
        "pdf.fonttype": 42, "savefig.bbox": "tight", "savefig.pad_inches": 0.02,
    })


def logticks(ax, which="both", subs=(1.0, 2.0, 5.0)):
    """Plain-number ticks (0.5, 1, 2, 5, 10, ...) on log axes."""
    fmt = FuncFormatter(lambda v, _: f"{v:g}")
    axes = {"x": [ax.xaxis], "y": [ax.yaxis], "both": [ax.xaxis, ax.yaxis]}[which]
    for a in axes:
        a.set_major_locator(LogLocator(base=10, subs=subs))
        a.set_major_formatter(fmt)
        a.set_minor_formatter(NullFormatter())


def p90(x):
    x = np.sort(np.asarray(x, dtype=float))
    return x[max(0, math.ceil(0.9 * len(x)) - 1)] if len(x) else float("nan")


def gmean(x):
    x = np.asarray([v for v in x if v > 0 and np.isfinite(v)], dtype=float)
    return float(np.exp(np.mean(np.log(x)))) if len(x) else float("nan")


class Results:
    def __init__(self, dirs):
        self.dirs = dirs
        self.meta = pd.read_csv(os.path.join(ROOT, "scripts", "datasets.csv"))
        self.order = list(self.meta["name"])

    def load(self, name):
        frames = []
        for d in self.dirs:
            p = os.path.join(d, name + ".csv")
            if os.path.exists(p) and os.path.getsize(p) > 0:
                frames.append(pd.read_csv(p))
        if not frames:
            return None
        df = pd.concat(frames, ignore_index=True)
        if "dataset" in df:
            known = [x for x in self.order if x in set(df["dataset"])]
            others = sorted(set(df["dataset"]) - set(known))
            df["dataset"] = pd.Categorical(df["dataset"], categories=known + others, ordered=True)
        return df


def places_of(dirpath):
    """(cores, hardware threads per core) of a run, from the OMP_PLACES line of its env.txt."""
    path = os.path.join(dirpath, "env.txt")
    if os.path.exists(path):
        for line in open(path):
            if "OMP_PLACES = '" in line:
                places = line.split("'")[1]
                return places.count("{"), places.split("}")[0].count(",") + 1
    return None, None


def summarize(df, keys):
    g = df.groupby(keys, observed=True, dropna=False)
    out = g["time_s"].agg(median="median", p90=p90, n="size", tmin="min").reset_index()
    if "imbalance" in df.columns:
        out["imb"] = g["imbalance"].median().values
    return out


def si(x, digits=3):
    x = float(x)
    for unit, div in (("G", 1e9), ("M", 1e6), ("K", 1e3)):
        if abs(x) >= div:
            return f"{x / div:.{digits}g}{unit}"
    return f"{x:.{digits}g}"


def fmt_time(t):
    if not np.isfinite(t):
        return "--"
    if t >= 10:
        return f"{t:.1f}\\,s"
    if t >= 1:
        return f"{t:.2f}\\,s"
    if t >= 1e-3:
        return f"{t * 1e3:.3g}\\,ms"
    return f"{t * 1e6:.3g}\\,\\textmu s"


def savefig(fig, out, name):
    os.makedirs(os.path.join(out, "figures"), exist_ok=True)
    path = os.path.join(out, "figures", name)
    fig.savefig(path)
    fig.savefig(path.replace(".pdf", ".png"), dpi=200)
    plt.close(fig)
    return path


# ---------------------------------------------------------------------------
# Validation: one count per dataset across every sample of every experiment.
# ---------------------------------------------------------------------------
def validation(R, lines):
    counts = {}
    samples = 0
    configs = set()
    for name in ("validate", "scaling", "orient", "schedule", "partition", "sync", "affinity"):
        df = R.load(name)
        if df is None:
            continue
        samples += len(df)
        for row in df[["dataset", "orient", "kernel", "partition", "sync", "mode", "threads",
                       "schedule", "chunk", "proc_bind"]].drop_duplicates().itertuples(index=False):
            configs.add(tuple(row))
        for ds, grp in df.groupby("dataset", observed=True):
            counts.setdefault(ds, set()).update(int(x) for x in grp["triangles"].unique())
    lines.append("## Validation\n")
    ok = True
    for ds in R.order:
        if ds not in counts:
            continue
        snap = int(R.meta.loc[R.meta["name"] == ds, "snap_triangles"].iloc[0])
        got = counts[ds]
        good = got == {snap}
        ok &= good
        lines.append(f"- {ds}: {sorted(got)} vs SNAP {snap}: {'OK' if good else 'MISMATCH'}")
    lines.append(f"\n{samples} timed samples, {len(configs)} distinct configurations, all counts identical "
                 f"per graph and equal to SNAP: {ok}\n")
    return ok


# ---------------------------------------------------------------------------
# Table I: datasets, preprocessing and main results.
# ---------------------------------------------------------------------------
def dataset_table(R, out, lines, gap=None):
    stats = R.load("stats")
    prep = R.load("prep")
    oprep = R.load("orient_prep")
    sc = R.load("scaling")
    if stats is None or sc is None:
        return None
    pmax = int(sc.loc[sc["mode"] == "par", "threads"].max())
    st = stats[stats["orient"] == "degree-relabel"].drop_duplicates("dataset").set_index("dataset")
    sm = summarize(sc, ["dataset", "kernel", "mode", "threads"])
    pm = prep.groupby(["dataset", "phase", "orient"], observed=True)["time_s"].median()
    om = oprep.groupby(["dataset", "phase", "orient"], observed=True)["time_s"].median() if oprep is not None else None

    def t(ds, kernel, mode, p):
        r = sm[(sm["dataset"] == ds) & (sm["kernel"] == kernel) & (sm["mode"] == mode) & (sm["threads"] == p)]
        return float(r["median"].iloc[0]) if len(r) else float("nan")

    rows = []
    lines.append(f"## Table I (p_max = {pmax})\n")
    for ds in R.order:
        if ds not in st.index:
            continue
        s = st.loc[ds]
        t_read = pm.get((ds, "read", "none"), np.nan)
        t_csr = pm.get((ds, "build_csr", "none"), np.nan)
        t_or = pm.get((ds, "orient", "degree-relabel"), np.nan)
        t_id = om.get((ds, "orient", "id"), np.nan) if om is not None else np.nan
        tm, th = t(ds, "merge", "seq", 1), t(ds, "hash", "seq", 1)
        sm_, sh_ = tm / t(ds, "merge", "par", pmax), th / t(ds, "hash", "par", pmax)
        rows.append((ds, s, t_read, t_csr, t_or, t_id, tm, sm_, th, sh_))
        lines.append(f"- {ds}: n={int(s['n'])} m={int(s['m'])} dmax={int(s['dmax'])} davg={s['davg']:.2f} "
                     f"skew={s['d2_ratio']:.2f} T={int(s['triangles'])} read={t_read:.4f}s csr={t_csr:.4f}s "
                     f"orient(relabel)={t_or:.5f}s orient(id)={t_id:.5f}s | merge Tseq={tm:.5f}s "
                     f"S{pmax}={sm_:.2f} E={sm_ / pmax:.2f} | hash Tseq={th:.5f}s S{pmax}={sh_:.2f} "
                     f"E={sh_ / pmax:.2f} | hash/merge seq speedup={tm / th:.2f}")
    gap = gap or {}
    # The GAP comparison goes into the text (summary.md); a 15th column does not fit the page width.
    has_gap = False and any(k[1] == pmax for k in gap)

    def gapr(ds):
        v = gap.get((str(ds), pmax))
        return f"{v[0] / v[1]:.2f}$\\times$" if v and np.isfinite(v[1]) else "--"

    tex = [r"\begin{table*}[t]", r"\centering",
           r"\caption{Datasets (symmetrized, simple) and VM results; skew "
           r"$=\langle d^2\rangle/\langle d\rangle^2$. Preprocessing: " + str(pmax) +
           r" threads, 1 run (read) or median of 5. $T_{\mathrm{seq}}$: sequential counting; "
           r"$S$ ($E$): speedup (efficiency) at $p=" + str(pmax) + r"$; degree-relabel, dynamic,64; medians of 10 runs "
           r"(5 for LiveJournal, Orkut). Every count equals SNAP's."
           + (r" vs.\ GAP: median time of GAP's \code{tc}~\cite{beamer2015} (relabel heuristic + count) over ours "
              r"(relabel + bitmap count), both at $p=" + str(pmax) + r"$." if has_gap else "") + "}",
           r"\label{tab:datasets}", r"\setlength{\tabcolsep}{3.2pt}" if not has_gap else r"\setlength{\tabcolsep}{2.6pt}",
           r"\footnotesize",
           r"\begin{tabular}{lrrrrrr|rrr|rrrr" + (r"|r}" if has_gap else "}"), r"\toprule",
           r" & & & & & & & \multicolumn{3}{c|}{Preprocessing} & \multicolumn{2}{c}{Merge} & \multicolumn{2}{c"
           + ("|" if has_gap else "") + "}{Bitmap}" + (r" & vs.\\" if has_gap else r" \\"),
           r"Graph & $|V|$ & $|E|$ & $d_{\max}$ & $\bar d$ & Skew & Triangles & Read & CSR & Relabel & "
           r"$T_{\mathrm{seq}}$ & $S$ ($E$) & $T_{\mathrm{seq}}$ & $S$ ($E$)" + (r" & GAP \\" if has_gap else r" \\"),
           r"\midrule"]
    for ds, s, t_read, t_csr, t_or, t_id, tm, sm_, th, sh_ in rows:
        tex.append(f"{ds} & {si(s['n'])} & {si(s['m'])} & {si(s['dmax'])} & {s['davg']:.1f} & "
                   f"{s['d2_ratio']:.1f} & {int(s['triangles']):,} & {fmt_time(t_read)} & {fmt_time(t_csr)} & "
                   f"{fmt_time(t_or)} & {fmt_time(tm)} & {sm_:.2f} ({sm_ / pmax:.2f}) & {fmt_time(th)} & "
                   f"{sh_:.2f} ({sh_ / pmax:.2f})" + (f" & {gapr(ds)}" if has_gap else "") + " \\\\")
    tex += [r"\bottomrule", r"\end{tabular}", r"\end{table*}"]
    os.makedirs(os.path.join(out, "tables"), exist_ok=True)
    with open(os.path.join(out, "tables", "datasets.tex"), "w") as f:
        f.write("\n".join(tex) + "\n")
    lines.append("")
    return pmax


# ---------------------------------------------------------------------------
# Figure: strong scaling (speedup and efficiency) for both kernels.
# ---------------------------------------------------------------------------
def scaling_figure(R, out, lines, graphs=None, second=None, second_label=None):
    sc = R.load("scaling")
    if sc is None:
        return
    sm = summarize(sc, ["dataset", "kernel", "mode", "threads"])
    ps = sorted(sm.loc[sm["mode"] == "par", "threads"].unique())
    pmax = max(ps)
    present = [d for d in R.order if d in set(sm["dataset"])]
    if graphs is None:
        graphs = [d for d in ["ca-AstroPh", "roadNet-CA", "com-Youtube", "as-Skitter", "com-LiveJournal", "com-Orkut"]
                  if d in present][:6]
    fig, axes = plt.subplots(1, 4, figsize=(7.16, 1.62))
    lines.append("## Strong scaling (median; speedup vs sequential)\n")
    s_top, e_top = float(pmax), 1.0
    for k, kernel in enumerate(["merge", "hash"]):
        axS, axE = axes[k], axes[k + 2]
        for i, ds in enumerate(graphs):
            sub = sm[(sm["dataset"] == ds) & (sm["kernel"] == kernel)]
            seq = sub[sub["mode"] == "seq"]["median"]
            if seq.empty:
                continue
            tseq = float(seq.iloc[0])
            par = sub[sub["mode"] == "par"].sort_values("threads")
            S = tseq / par["median"].values
            p = par["threads"].values
            axS.plot(p, S, color=PAL[i], label=SHORT.get(ds, ds), zorder=3, **gstyle(i))
            if second is None:
                axE.plot(p, S / p, color=PAL[i], zorder=3, **gstyle(i))
            s_top, e_top = max(s_top, float(np.max(S))), max(e_top, float(np.max(S / p)))
        axS.plot(ps, ps, color=INK2, linewidth=0.8, linestyle=(0, (3, 2)), zorder=2)
        axS.set_xlabel("threads $p$")
        axE.set_xlabel("threads $p$")
        kname = KNAME[kernel]
        axS.set_title(f"({'ab'[k]}) {R.label}, {kname}" if second is not None else f"({'ab'[k]}) speedup, {kname}",
                      loc="left")
        axE.set_title(f"({'cd'[k]}) efficiency, {kname}", loc="left")
        if second is None:
            axE.axhline(1.0, color=INK2, linewidth=0.8, linestyle=(0, (3, 2)), zorder=0)
        for ax in (axS, axE):
            ax.set_xticks(ps if len(ps) <= 6 else [x for x in ps if x in (1, 2, 4, 8, 16, 32, 48, 64, 96, 128)])
    if second is not None:
        s_top = max(s_top, second_scaling_panels(second, second_label, axes[2:], graphs))
        for k in range(4):
            axes[k].set_ylim(0, s_top * 1.08)
            axes[k].set_yticks(range(0, int(s_top * 1.08) + 1, 2))
        axes[2].set_ylabel(r"speedup $T_{seq}/T_p$")
    else:
        for k in range(2):
            axes[k].set_ylim(0, s_top * 1.08)
            axes[k + 2].set_ylim(0, max(1.25, e_top * 1.06))
        axes[2].set_ylabel("$S(p)/p$")
    axes[0].set_ylabel(r"speedup $T_{seq}/T_p$")
    handles = [Line2D([0], [0], color=PAL[i], label=SHORT.get(g, g), **gstyle(i)) for i, g in enumerate(graphs)]
    handles.append(Line2D([0], [0], color=INK2, linestyle=(0, (3, 2)), linewidth=0.8, label="ideal"))
    fig.legend(handles=handles, loc="upper center", ncol=len(handles), bbox_to_anchor=(0.5, 1.10),
               handlelength=1.8, columnspacing=1.6)
    fig.tight_layout(w_pad=1.0)
    savefig(fig, out, "scaling.pdf")
    for ds in present:
        for kernel in ("merge", "hash"):
            sub = sm[(sm["dataset"] == ds) & (sm["kernel"] == kernel)]
            seq = sub[sub["mode"] == "seq"]["median"]
            if seq.empty:
                continue
            tseq = float(seq.iloc[0])
            par = sub[sub["mode"] == "par"].sort_values("threads")
            txt = ", ".join(f"p={int(r.threads)}: S={tseq / r.median:.2f} (p90 {tseq / r.p90:.2f}) E={tseq / r.median / r.threads:.2f}"
                            for r in par.itertuples())
            t1 = par[par["threads"] == 1]["median"]
            ovh = float(t1.iloc[0]) / tseq if len(t1) else float("nan")
            lines.append(f"- {ds} {kernel}: Tseq={tseq:.5f}s, T1/Tseq={ovh:.3f}; {txt}")
    lines.append("")


def second_scaling_panels(R2, label, axes, graphs):
    """Speedup of a second platform, both kernels; threads beyond the core count are shaded."""
    sm = summarize(R2.load("scaling"), ["dataset", "kernel", "mode", "threads"])
    ps = sorted(sm.loc[sm["mode"] == "par", "threads"].unique())
    cores, tpc = places_of(R2.dirs[0])
    cores = cores or max(ps)
    top = float(cores)
    for k, kernel in enumerate(["merge", "hash"]):
        ax = axes[k]
        if max(ps) > cores:
            ax.axvspan(cores, max(ps), color=GRID, alpha=0.6, linewidth=0, zorder=0)
            ax.text(max(ps), 0.25, f"{tpc} threads/core", ha="right", va="bottom", color=INK2, fontsize=6)
        for i, ds in enumerate(graphs):
            sub = sm[(sm["dataset"] == ds) & (sm["kernel"] == kernel)]
            seq = sub[sub["mode"] == "seq"]["median"]
            if seq.empty:
                continue
            tseq = float(seq.iloc[0])
            par = sub[sub["mode"] == "par"].sort_values("threads")
            S, p = tseq / par["median"].values, par["threads"].values
            ax.plot(p, S, color=PAL[i], zorder=3, **gstyle(i))
            top = max(top, float(np.max(S)))
        ax.plot([1, cores], [1, cores], color=INK2, linewidth=0.8, linestyle=(0, (3, 2)), zorder=2)
        ax.set_xlabel("threads $p$")
        ax.set_xticks(ps if len(ps) <= 6 else [x for x in ps if x in (1, 2, 4, 8, 16, 32, 48, 64, 96, 128)])
        ax.set_title(f"({'cd'[k]}) {label}, {KNAME[kernel]}", loc="left")
    return top


def second_platform(R, R2, label, lines):
    """Numbers quoted for the second platform: speedup, hardware-thread gain, busy time, list-read rate."""
    sc = R2.load("scaling")
    if sc is None:
        return
    sm = summarize(sc, ["dataset", "kernel", "mode", "threads"])
    pmax = int(sm["threads"].max())
    cores, tpc = places_of(R2.dirs[0])
    cores = cores or pmax
    busy = sc[sc["mode"] == "par"].groupby(["dataset", "kernel", "threads"], observed=True)["busy_mean_s"].median()
    rows = []
    for ds in [d for d in R2.order if d in set(sm["dataset"])]:
        for kernel in ("merge", "hash"):
            sub = sm[(sm["dataset"] == ds) & (sm["kernel"] == kernel)]
            seq = sub[sub["mode"] == "seq"]["median"]
            par = sub[sub["mode"] == "par"].set_index("threads")
            if seq.empty or 1 not in par.index or cores not in par.index:
                continue
            tseq, t1 = float(seq.iloc[0]), float(par.loc[1, "median"])
            rows.append(dict(dataset=str(ds), kernel=kernel, tseq=tseq,
                             s_c=tseq / par.loc[cores, "median"], s_c90=tseq / par.loc[cores, "p90"],
                             s_m=tseq / par.loc[pmax, "median"], s_m90=tseq / par.loc[pmax, "p90"],
                             smt=par.loc[cores, "median"] / par.loc[pmax, "median"],
                             infl_c=float(busy[(ds, kernel, cores)]) * cores / t1,
                             infl_m=float(busy[(ds, kernel, pmax)]) * pmax / t1,
                             noise=float((par["p90"] / par["median"]).median())))
    T = pd.DataFrame(rows)
    if T.empty:
        return
    lines.append(f"## Second platform: {label} ({', '.join(R2.dirs)}): {cores} cores x {tpc} hardware threads\n")
    for r in T.itertuples():
        lines.append(f"- {r.dataset} {r.kernel}: Tseq={r.tseq:.5f}s; S({cores})={r.s_c:.2f} (p90 {r.s_c90:.2f}) "
                     f"E={r.s_c / cores:.2f}; S({pmax})={r.s_m:.2f} (p90 {r.s_m90:.2f}); "
                     f"T({cores})/T({pmax})={r.smt:.2f}; p*mean(busy)/T(1): p={cores} {r.infl_c:.3f}, "
                     f"p={pmax} {r.infl_m:.3f}")
    big = T[(T["tseq"] > 0.02) & (T["dataset"] != "roadNet-CA")]
    lines.append(f"\nTseq > 20 ms except roadNet-CA ({big['dataset'].nunique()} graphs, both kernels): "
                 f"S({cores}) {big['s_c'].min():.2f}-{big['s_c'].max():.2f}, p90 >= {big['s_c90'].min():.2f}, "
                 f"E({cores}) {big['s_c'].min() / cores:.2f}-{big['s_c'].max() / cores:.2f}; "
                 f"S({pmax}) {big['s_m'].min():.2f}-{big['s_m'].max():.2f}")
    for kernel in ("merge", "hash"):
        z = T[(T["tseq"] > 0.02) & (T["kernel"] == kernel)]
        lines.append(f"T({cores})/T({pmax}), {kernel}, Tseq > 20 ms: {z['smt'].min():.2f}-{z['smt'].max():.2f}")
    lo = T[T["dataset"].isin(["com-LiveJournal", "com-Orkut"])]
    lines.append(f"LiveJournal and Orkut: S({cores}) {lo['s_c'].min():.2f}-{lo['s_c'].max():.2f}; "
                 f"p*mean(busy)/T(1) at p={cores}: {lo['infl_c'].min():.3f}-{lo['infl_c'].max():.3f}")
    lines.append(f"p90/median of the parallel runs: median over configurations {T['noise'].median():.3f}")
    stats = R.load("stats")
    if stats is not None:
        st = stats.drop_duplicates(["dataset", "orient"]).set_index(["dataset", "orient"])
        for ds in ("com-LiveJournal", "com-Orkut"):
            for kernel in ("merge", "hash"):
                z = sm[(sm["dataset"] == ds) & (sm["kernel"] == kernel) & (sm["mode"] == "par") & (sm["threads"] == cores)]
                if (ds, "degree-relabel") in st.index and len(z):
                    w = float(st.loc[(ds, "degree-relabel"), "merge_work" if kernel == "merge" else "hash_work"])
                    lines.append(f"- {ds} {kernel} p={cores}: list read rate {4.0 * w / float(z['median'].iloc[0]) / 1e9:.2f} GB/s")
    lines.append("")


# ---------------------------------------------------------------------------
# Figure: hypothesis - orientation x kernel versus degree skew.
# ---------------------------------------------------------------------------
def hypothesis_figure(R, out, lines):
    ori = R.load("orient")
    stats = R.load("stats")
    if ori is None or stats is None:
        return
    rm, rstats = R.load("rmat"), R.load("rmat_stats")
    oprep, rprep = R.load("orient_prep"), R.load("rmat_prep")
    frames = [(ori, stats, oprep, False)]
    if rm is not None and rstats is not None:
        frames.append((rm, rstats, rprep, True))
    pts = []
    for df, st, prep, synthetic in frames:
        sm = summarize(df, ["dataset", "orient", "kernel", "threads"])
        pmax = int(sm["threads"].max())
        pm = prep.groupby(["dataset", "phase", "orient"], observed=True)["time_s"].median() if prep is not None else None
        for ds in sm["dataset"].unique():
            s = st[st["dataset"] == ds].set_index("orient")
            if "id" not in s.index or "degree-relabel" not in s.index:
                continue
            skew = float(s.loc["id", "d2_ratio"])
            for kernel in ("merge", "gallop", "hash"):
                def med(o, p):
                    r = sm[(sm["dataset"] == ds) & (sm["orient"] == o) & (sm["kernel"] == kernel) & (sm["threads"] == p)]
                    return float(r["median"].iloc[0]) if len(r) else float("nan")
                t_id1, t_rl1 = med("id", 1), med("degree-relabel", 1)
                t_dg1 = med("degree", 1)
                t_idp, t_rlp = med("id", pmax), med("degree-relabel", pmax)
                if not np.isfinite(t_id1) or not np.isfinite(t_rl1):
                    continue
                o_id = pm.get((ds, "orient", "id"), np.nan) if pm is not None else np.nan
                o_rl = pm.get((ds, "orient", "degree-relabel"), np.nan) if pm is not None else np.nan
                if kernel == "merge":
                    w_pred = float(s.loc["id", "merge_work"]) / float(s.loc["degree-relabel", "merge_work"])
                elif kernel == "hash":
                    w_pred = float(s.loc["id", "hash_work"]) / float(s.loc["degree-relabel", "hash_work"])
                else:
                    w_pred = float("nan")
                pts.append(dict(dataset=str(ds), synthetic=synthetic, kernel=kernel, skew=skew,
                                ratio1=t_id1 / t_rl1, ratio_deg1=t_id1 / t_dg1, pred=w_pred,
                                e2e=(o_id + t_idp) / (o_rl + t_rlp), pmax=pmax,
                                t_id1=t_id1, t_rl1=t_rl1, o_id=o_id, o_rl=o_rl, t_idp=t_idp, t_rlp=t_rlp))
    P = pd.DataFrame(pts)
    if P.empty:
        return
    # Merge and bitmap only (the hypothesis compares these two); SNAP graphs as filled markers, the R-MAT
    # sweep as a dashed line through hollow markers. The work-model ratios are listed in summary.md.
    fig, axes = plt.subplots(1, 2, figsize=(3.5, 1.64), sharey=True)
    for ax, col, title in ((axes[0], "ratio1", "(a) counting, $p=1$"),
                           (axes[1], "e2e", f"(b) orient + count, $p={int(P['pmax'].max())}$")):
        ax.axhline(1.0, color=INK2, linewidth=0.7, zorder=1)
        for kernel in ("merge", "hash"):
            r = P[(P["kernel"] == kernel) & P["synthetic"]].sort_values("skew")
            ax.plot(r["skew"], r[col], color=KCOL[kernel], linewidth=0.7, linestyle=(0, (2.5, 1.5)),
                    marker=KMARK[kernel], markersize=2.7, markerfacecolor="white", markeredgecolor=KCOL[kernel],
                    markeredgewidth=0.7, zorder=2)
            q = P[(P["kernel"] == kernel) & ~P["synthetic"]]
            ax.scatter(q["skew"], q[col], s=16, marker=KMARK[kernel], facecolor=KCOL[kernel],
                       edgecolor="white", linewidth=0.4, zorder=3)
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_xlim(0.75, 1500)
        logticks(ax, "y")
        logticks(ax, "x", subs=(1.0,))
        ax.set_xlabel(r"degree skew $\langle d^2\rangle/\langle d\rangle^2$")
        ax.set_title(title, loc="left")
    axes[0].set_ylabel("time(id) / time(relabel)")
    for name, short, off, va in (("as-Skitter", "Skitter", (-4, 0), "center"),
                                 ("com-Youtube", "Youtube", (-4, 0), "center"),
                                 ("web-Google", "web-Google", (-4, 0), "center"),
                                 ("wiki-Talk", "wiki-Talk", (3, -3.5), "top")):
        q = P[(P["dataset"] == name) & (P["kernel"] == "merge")]
        if len(q):
            axes[0].annotate(short, (q["skew"].iloc[0], q["ratio1"].iloc[0]), xytext=off,
                             textcoords="offset points", ha="right", va=va, fontsize=5.6, color=INK2)
    q = P[P["dataset"].isin(["com-LiveJournal", "com-Orkut"]) & (P["kernel"] == "hash")]
    if len(q) == 2:
        axes[0].annotate("LJ, Orkut", (float(np.sqrt(q["skew"].prod())), float(q["ratio1"].min())), xytext=(0, -4),
                         textcoords="offset points", ha="center", va="top", fontsize=5.6, color=INK2)
    handles = [Line2D([0], [0], marker=KMARK[k], color="none", markerfacecolor=KCOL[k], markeredgecolor="white",
                      markeredgewidth=0.4, markersize=4.5, label=KNAME[k]) for k in ("merge", "hash")]
    handles.append(Line2D([0], [0], marker="o", color=INK2, linewidth=0.7, linestyle=(0, (2.5, 1.5)),
                          markerfacecolor="white", markeredgecolor=INK2, markersize=3, label="R-MAT sweep"))
    fig.legend(handles=handles, loc="upper center", ncol=3, bbox_to_anchor=(0.5, 1.12), handletextpad=0.3,
               columnspacing=1.6)
    fig.tight_layout(w_pad=0.6)
    savefig(fig, out, "hypothesis.pdf")
    lines.append("## Hypothesis: time(id)/time(degree-relabel)\n")
    for r in P.sort_values(["synthetic", "skew"]).itertuples():
        lines.append(f"- {r.dataset} [{r.kernel}] skew={r.skew:.2f}: p=1 ratio={r.ratio1:.2f} "
                     f"(model {r.pred:.2f}; id/degree={r.ratio_deg1:.2f}); end-to-end p={r.pmax} ratio={r.e2e:.2f} "
                     f"[orient id {r.o_id:.4f}s relabel {r.o_rl:.4f}s; count id {r.t_idp:.4f}s relabel {r.t_rlp:.4f}s]")
    lines.append("")
    P.to_csv(os.path.join(out, "tables", "hypothesis_points.csv"), index=False)


# ---------------------------------------------------------------------------
# Figure: predicted vs measured load imbalance for every schedule.
# ---------------------------------------------------------------------------
def schedule_figure(R, out, lines):
    sch, model = R.load("schedule"), R.load("model")
    if sch is None or model is None:
        return
    sm = summarize(sch, ["dataset", "orient", "kernel", "threads", "schedule", "chunk"])
    md = model.drop_duplicates(["dataset", "orient", "kernel", "schedule", "chunk", "p"])
    m = sm.merge(md, left_on=["dataset", "orient", "kernel", "schedule", "chunk", "threads"],
                 right_on=["dataset", "orient", "kernel", "schedule", "chunk", "p"], how="left")
    pmax = int(sm["threads"].max())
    base = sm[(sm["schedule"] == "dynamic") & (sm["chunk"] == 64)][["dataset", "orient", "kernel", "median"]]
    base = base.rename(columns={"median": "t_dyn64"})
    sm = sm.merge(base, on=["dataset", "orient", "kernel"], how="left")
    sm["rel"] = sm["median"] / sm["t_dyn64"]

    fig, axes = plt.subplots(1, 2, figsize=(3.5, 1.62), gridspec_kw=dict(width_ratios=[1, 1.75]))
    ax = axes[0]
    q = m.dropna(subset=["imbalance"])
    for kernel in ("merge", "hash"):
        z = q[q["kernel"] == kernel]
        ax.scatter(z["imbalance"], z["imb"], s=11, marker=KMARK[kernel], facecolor=KCOL[kernel],
                   edgecolor="white", linewidth=0.35, alpha=0.9, zorder=3)
    lim = [0.95, max(1.5, float(np.nanmax([q["imbalance"].max(), q["imb"].max()])) * 1.12)]
    ax.plot(lim, lim, color=INK2, linewidth=0.7, linestyle=(0, (3, 2)), zorder=1)
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlim(lim)
    ax.set_ylim(lim)
    logticks(ax, "both", subs=(1.0, 2.0, 3.0, 4.0))
    ax.xaxis.set_minor_locator(NullLocator())
    ax.yaxis.set_minor_locator(NullLocator())
    ax.set_box_aspect(1)
    ax.set_xlabel(r"predicted $\lambda$")
    ax.set_ylabel(r"measured $\lambda$")
    ax.set_title(f"(a) imbalance, $p={pmax}$", loc="left")

    ax = axes[1]
    groups = [("static", [0, 1]), ("dynamic", [1, 16, 64, 256, 1024, 4096]), ("guided", [1, 64])]
    order = [(kind, c) for kind, chunks in groups for c in chunks]
    labels = [f"{kind},{c}" for kind, c in order]
    z = sm[sm["orient"] == "degree-relabel"]
    rel = {k: [] for k in order}
    for (kind, chunk) in order:
        for kernel in ("merge", "hash"):
            v = z[(z["schedule"] == kind) & (z["chunk"] == chunk) & (z["kernel"] == kernel)]["rel"]
            rel[(kind, chunk)].append(gmean(v))
    # Bars grouped by schedule kind; the tick under each pair is its chunk size (static without a chunk
    # splits the loop into p blocks of n/p vertices), the kind is written under each group.
    xpos, ticks, centers, x = [], [], [], 0.0
    for kind, chunks in groups:
        first = x
        for c in chunks:
            xpos.append(x)
            ticks.append("n/p" if c == 0 else (f"{c // 1024}K" if c >= 1024 else str(c)))
            x += 1.0
        centers.append(((first + x - 1.0) / 2, kind))
        x += 0.5
    xpos = np.asarray(xpos)
    for j, kernel in enumerate(("merge", "hash")):
        ax.bar(xpos + (j - 0.5) * 0.4, [rel[k][j] for k in order], width=0.4, color=KCOL[kernel],
               edgecolor="white", linewidth=0.3, zorder=3)
    ax.axhline(1.0, color=INK2, linewidth=0.7, zorder=4)
    ax.set_xticks(xpos)
    ax.set_xticklabels(ticks, fontsize=5.4)
    ax.tick_params(axis="x", length=0, pad=1.5)
    ax.set_xlim(xpos[0] - 0.6, xpos[-1] + 0.6)
    trans = matplotlib.transforms.blended_transform_factory(ax.transData, ax.transAxes)
    for cx, kind in centers:
        ax.text(cx, -0.17, kind, transform=trans, ha="center", va="top", fontsize=6.3, color=INK)
    ax.set_ylabel("time / dynamic,64")
    ax.set_title("(b) schedule and chunk size", loc="left")
    ax.grid(axis="x", visible=False)
    handles = [Line2D([0], [0], marker=KMARK[k], color="none", markerfacecolor=KCOL[k], markeredgecolor="white",
                      markeredgewidth=0.4, markersize=4.5, label=KNAME[k]) for k in ("merge", "hash")]
    fig.legend(handles=handles, loc="upper center", ncol=2, bbox_to_anchor=(0.5, 1.10), handletextpad=0.3,
               columnspacing=1.6)
    fig.tight_layout(w_pad=0.5)
    savefig(fig, out, "schedule.pdf")

    lines.append(f"## Schedules at p={pmax} (median time relative to dynamic,64)\n")
    for (kind, chunk), lab in zip(order, labels):
        lines.append(f"- {kind},{chunk}: merge {rel[(kind, chunk)][0]:.3f}, bitmap {rel[(kind, chunk)][1]:.3f}")
    lines.append("\nPredicted vs measured imbalance (all points):")
    for r in q.sort_values(["dataset", "orient", "kernel", "schedule", "chunk"]).itertuples():
        lines.append(f"- {r.dataset} {r.orient} {r.kernel} {r.schedule},{r.chunk}: measured {r.imb:.3f} "
                     f"predicted {r.imbalance:.3f}; speedup bound {r.speedup_bound:.2f}")
    if len(q):
        err = np.abs(np.log(q["imb"] / q["imbalance"]))
        lines.append(f"\nmedian |log(measured/predicted)| = {np.median(err):.3f}; "
                     f"90th pct = {p90(err):.3f}; n = {len(q)}")
        good = q[q["imbalance"] > 1.2]
        if len(good):
            e2 = np.abs(good["imb"] / good["imbalance"] - 1)
            lines.append(f"for predicted imbalance > 1.2 (n={len(good)}): median relative error {np.median(e2):.3f}, "
                         f"max {e2.max():.3f}")
    lines.append("")
    # Regret: time of each schedule over the best schedule of the same graph, orientation and kernel.
    best = sm.groupby(["dataset", "orient", "kernel"], observed=True)["median"].transform("min")
    sm["regret"] = sm["median"] / best
    lines.append(f"Regret (time / best schedule of the same graph, orientation, kernel) at p={pmax}:")
    for (kind, chunk), lab in zip(order, labels):
        z = sm[(sm["schedule"] == kind) & (sm["chunk"] == chunk)]
        if len(z):
            w = z.loc[z["regret"].idxmax()]
            lines.append(f"- {kind},{chunk}: geomean {gmean(z['regret']):.3f}, max {z['regret'].max():.2f} "
                         f"({w['dataset']} {w['orient']} {w['kernel']}), within 10% of best in "
                         f"{int((z['regret'] <= 1.10).sum())}/{len(z)}")
    lines.append("")
    # Aggregate thread busy time p * mean(busy) relative to the one-thread time of the
    # same orientation and kernel (orient experiment): < 1 means each thread works
    # faster than a lone thread (shared caches), > 1 means interference.
    ori = R.load("orient")
    if ori is not None:
        o1 = summarize(ori[ori["threads"] == 1], ["dataset", "orient", "kernel"])[["dataset", "orient", "kernel", "median"]]
        o1 = o1.rename(columns={"median": "t1"})
        g = sch.groupby(["dataset", "orient", "kernel", "schedule", "chunk", "threads"], observed=True)
        bz = g["busy_mean_s"].median().reset_index()
        bz = bz.merge(o1, on=["dataset", "orient", "kernel"], how="left")
        bz["inflation"] = bz["busy_mean_s"] * bz["threads"] / bz["t1"]
        bz.to_csv(os.path.join(out, "tables", "busy_inflation.csv"), index=False)
        lines.append(f"Aggregate busy time p*mean(busy)/T(1) at p={pmax} (degree-relabel):")
        for ds in bz["dataset"].unique():
            z = bz[(bz["dataset"] == ds) & (bz["orient"] == "degree-relabel")]
            if len(z):
                txt = "; ".join(f"{r.kernel} {r.schedule},{r.chunk}: {r.inflation:.2f}" for r in z.itertuples()
                                if (r.schedule, r.chunk) in (("static", 0), ("dynamic", 64), ("dynamic", 4096), ("guided", 1)))
                lines.append(f"- {ds}: {txt}")
        lines.append("")
    per = sm.copy()
    per.to_csv(os.path.join(out, "tables", "schedule_summary.csv"), index=False)


# ---------------------------------------------------------------------------
# Table II: ablations at p = p_max (time relative to the main variant).
# ---------------------------------------------------------------------------
def ablation_table(R, out, lines):
    rows = []

    def rel_rows(df, keys, main, variants, label_fn, note=""):
        if df is None:
            return
        sm = summarize(df, keys)
        pmax = int(sm["threads"].max())
        sm = sm[sm["threads"] == pmax]
        mk = sm
        for k, v in main.items():
            mk = mk[mk[k] == v]
        base = mk.set_index("dataset")["median"]
        for var in variants:
            vk = sm
            for k, v in var.items():
                vk = vk[vk[k] == v]
            cur = vk.set_index("dataset")["median"]
            common = [d for d in base.index if d in cur.index]
            if not common:
                continue
            r = [cur[d] / base[d] for d in common]
            worst = common[int(np.argmax(r))]
            rows.append((label_fn(var), gmean(r), min(r), max(r), SHORT.get(worst, worst), len(common), note))

    ori = R.load("orient")
    rel_rows(ori, ["dataset", "orient", "kernel", "threads"], {"orient": "degree-relabel", "kernel": "hash"},
             [{"orient": "degree-relabel", "kernel": "merge"}, {"orient": "degree-relabel", "kernel": "gallop"},
              {"orient": "degree", "kernel": "hash"}, {"orient": "id", "kernel": "hash"}],
             lambda v: f"{v['orient']} + {v['kernel'].replace('hash', 'bitmap')}")
    rel_rows(ori, ["dataset", "orient", "kernel", "threads"], {"orient": "degree-relabel", "kernel": "merge"},
             [{"orient": "degree", "kernel": "merge"}, {"orient": "id", "kernel": "merge"}],
             lambda v: f"{v['orient']} + merge (vs relabel + merge)")
    part = R.load("partition")
    rel_rows(part, ["dataset", "orient", "kernel", "partition", "threads"],
             {"orient": "degree-relabel", "kernel": "merge", "partition": "vertex"},
             [{"orient": "degree-relabel", "kernel": "merge", "partition": "edge"}],
             lambda v: "edge tasks (relabel + merge)")
    rel_rows(part, ["dataset", "orient", "kernel", "partition", "threads"],
             {"orient": "id", "kernel": "merge", "partition": "vertex"},
             [{"orient": "id", "kernel": "merge", "partition": "edge"}],
             lambda v: "edge tasks (id + merge, vs vertex tasks)")
    sy = R.load("sync")
    for kernel in ("merge", "hash"):
        rel_rows(sy[sy["kernel"] == kernel] if sy is not None else None, ["dataset", "sync", "threads"],
                 {"sync": "reduction"}, [{"sync": "atomic"}, {"sync": "shared-array"}],
                 lambda v, k=kernel: f"{v['sync']} counter ({k.replace('hash', 'bitmap')})")
    sch = R.load("schedule")
    if sch is not None:
        z = sch[sch["orient"] == "degree-relabel"]
        for kernel in ("merge", "hash"):
            rel_rows(z[z["kernel"] == kernel], ["dataset", "schedule", "chunk", "threads"],
                     {"schedule": "dynamic", "chunk": 64},
                     [{"schedule": "static", "chunk": 0}, {"schedule": "dynamic", "chunk": 1},
                      {"schedule": "guided", "chunk": 1}],
                     lambda v, k=kernel: f"{v['schedule']},{v['chunk']} ({k.replace('hash', 'bitmap')})")
    aff = R.load("affinity")
    if aff is not None:
        pmax = int(aff["threads"].max())
        a = aff[aff["threads"] == pmax]
        for kernel in ("merge", "hash"):
            rel_rows(a[a["kernel"] == kernel], ["dataset", "proc_bind", "threads"], {"proc_bind": "close"},
                     [{"proc_bind": "spread"}, {"proc_bind": "false"}],
                     lambda v, k=kernel: f"OMP_PROC_BIND={v['proc_bind']} ({k.replace('hash', 'bitmap')})")
    lines.append("## Ablations at p_max (time relative to main variant; geomean [min, max], worst graph)\n")
    for r in rows:
        lines.append(f"- {r[0]}: {r[1]:.2f} [{r[2]:.2f}, {r[3]:.2f}] worst {r[4]} (n={r[5]})")
    lines.append("")
    pd.DataFrame(rows, columns=["variant", "geomean", "min", "max", "worst", "graphs", "note"]).to_csv(
        os.path.join(out, "tables", "ablation.csv"), index=False)


def gap_baseline(R, out, lines):
    """External baseline: GAP tc (scripts/gap_baseline.sh) versus our orientation + count."""
    gap, prep, sc = R.load("gap"), R.load("prep"), R.load("scaling")
    if gap is None or prep is None or sc is None:
        return {}
    g = gap[gap["trial"] > 0].groupby(["dataset", "threads"], observed=True)["time_s"]
    gm = g.agg(median="median", p90=p90, n="size").reset_index()
    sm = summarize(sc, ["dataset", "kernel", "mode", "threads"])
    pm = prep.groupby(["dataset", "phase", "orient"], observed=True)["time_s"].median()
    res = {}
    lines.append("## External baseline: GAP tc (median trial) vs ours (relabel + count)\n")
    for r in gm.itertuples():
        ds, p = r.dataset, int(r.threads)
        t_or = pm.get((ds, "orient", "degree-relabel"), np.nan)
        def cnt(kernel):
            z = sm[(sm["dataset"] == ds) & (sm["kernel"] == kernel) & (sm["mode"] == "par") & (sm["threads"] == p)]
            return float(z["median"].iloc[0]) if len(z) else float("nan")
        tb, tm = t_or + cnt("hash"), t_or + cnt("merge")
        res[(str(ds), p)] = (r.median, tb, tm)
        lines.append(f"- {ds} p={p}: GAP {r.median:.5f}s (p90 {r.p90:.5f}, n={r.n}) | ours bitmap {tb:.5f}s "
                     f"(GAP/ours {r.median / tb:.2f}) | ours merge {tm:.5f}s (GAP/ours {r.median / tm:.2f})")
    for p in sorted(gm["threads"].unique()):
        rb = [v[0] / v[1] for k, v in res.items() if k[1] == p and np.isfinite(v[1])]
        rm = [v[0] / v[2] for k, v in res.items() if k[1] == p and np.isfinite(v[2])]
        if rb:
            lines.append(f"\np={int(p)}: GAP/ours geomean bitmap {gmean(rb):.2f} [{min(rb):.2f}, {max(rb):.2f}], "
                         f"merge {gmean(rm):.2f} [{min(rm):.2f}, {max(rm):.2f}] over {len(rb)} graphs")
    lines.append("")
    return res


def kernel_rates(R, out, lines):
    """Time per unit of modelled work (ns per merge step / bitmap probe) and the list-read rate it implies."""
    ori, stats = R.load("orient"), R.load("stats")
    if ori is None or stats is None:
        return
    sm = summarize(ori, ["dataset", "orient", "kernel", "threads"])
    pmax = int(sm["threads"].max())
    st = stats.drop_duplicates(["dataset", "orient"]).set_index(["dataset", "orient"])
    rows = []
    for r in sm[sm["kernel"].isin(["merge", "hash"])].itertuples():
        key = (r.dataset, r.orient)
        if key not in st.index:
            continue
        w = float(st.loc[key, "merge_work" if r.kernel == "merge" else "hash_work"])
        rows.append(dict(dataset=str(r.dataset), orient=r.orient, kernel=r.kernel, threads=int(r.threads),
                         work=w, time=r.median, ns_per_unit=r.median / w * 1e9 * r.threads,
                         gbs=4.0 * w / r.median / 1e9))
    K = pd.DataFrame(rows)
    if K.empty:
        return
    K.to_csv(os.path.join(out, "tables", "kernel_rates.csv"), index=False)
    lines.append("## Kernel rates (ns per modelled step x threads; list bytes read per second)\n")
    for (kernel, orient), z in K.groupby(["kernel", "orient"]):
        for p in (1, pmax):
            q = z[z["threads"] == p]
            if len(q):
                lines.append(f"- {kernel} {orient} p={p}: ns/unit median {q['ns_per_unit'].median():.2f} "
                             f"[{q['ns_per_unit'].min():.2f}, {q['ns_per_unit'].max():.2f}]; "
                             f"list read rate median {q['gbs'].median():.2f} GB/s, max {q['gbs'].max():.2f} GB/s "
                             f"({q.loc[q['gbs'].idxmax(), 'dataset']})")
    lines.append("")
    big = K[(K["orient"] == "degree-relabel")].sort_values(["kernel", "dataset", "threads"])
    for r in big.itertuples():
        lines.append(f"  - {r.dataset} {r.kernel} p={r.threads}: {r.ns_per_unit:.2f} ns/unit, {r.gbs:.2f} GB/s")
    lines.append("")


def micro_summary(R, lines):
    for d in R.dirs:
        p = os.path.join(d, "micro.csv")
        if os.path.exists(p):
            lines.append(f"## Microbenchmarks ({os.path.basename(d)})\n")
            lines.append(open(p).read())


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dirs", nargs="+")
    ap.add_argument("--out")
    ap.add_argument("--second", metavar="DIR", help="results of a second platform (see above)")
    ap.add_argument("--label", default="VM", help="name of the first platform in the figure")
    ap.add_argument("--second-label", default="bare metal", help="name of the second platform")
    args = ap.parse_args()
    out = args.out or args.dirs[0]
    os.makedirs(os.path.join(out, "tables"), exist_ok=True)
    style()
    R = Results(args.dirs)
    R.label = args.label
    R2 = Results([args.second]) if args.second else None
    lines = [f"# Summary of {', '.join(args.dirs)}\n"]
    validation(R, lines)
    gap = gap_baseline(R, out, lines)
    dataset_table(R, out, lines, gap)
    scaling_figure(R, out, lines, second=R2, second_label=args.second_label)
    if R2 is not None:
        second_platform(R, R2, args.second_label, lines)
    hypothesis_figure(R, out, lines)
    schedule_figure(R, out, lines)
    ablation_table(R, out, lines)
    kernel_rates(R, out, lines)
    micro_summary(R, lines)
    with open(os.path.join(out, "summary.md"), "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"wrote {out}/summary.md, figures/, tables/")


if __name__ == "__main__":
    sys.exit(main())
