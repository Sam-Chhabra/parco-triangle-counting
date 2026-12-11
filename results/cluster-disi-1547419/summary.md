# Summary of results/cluster-disi-1547419

## Validation

- ca-HepTh: [28339] vs SNAP 28339: OK
- ca-CondMat: [173361] vs SNAP 173361: OK
- ca-AstroPh: [1351441] vs SNAP 1351441: OK
- ego-Facebook: [1612010] vs SNAP 1612010: OK
- com-DBLP: [2224385] vs SNAP 2224385: OK
- roadNet-CA: [120676] vs SNAP 120676: OK
- web-Google: [13391903] vs SNAP 13391903: OK
- com-Youtube: [3056386] vs SNAP 3056386: OK
- wiki-Talk: [9203519] vs SNAP 9203519: OK
- as-Skitter: [28769868] vs SNAP 28769868: OK
- com-LiveJournal: [177820130] vs SNAP 177820130: OK
- com-Orkut: [627584181] vs SNAP 627584181: OK

1302 timed samples, 294 distinct configurations, all counts identical per graph and equal to SNAP: True

## External baseline: GAP tc (median trial) vs ours (relabel + count)

- ca-HepTh p=8: GAP 0.00022s (p90 0.00022, n=5) | ours bitmap 0.00032s (GAP/ours 0.68) | ours merge 0.00032s (GAP/ours 0.69)
- ca-CondMat p=8: GAP 0.00102s (p90 0.00103, n=5) | ours bitmap 0.00085s (GAP/ours 1.20) | ours merge 0.00112s (GAP/ours 0.91)
- ca-AstroPh p=8: GAP 0.00501s (p90 0.00502, n=5) | ours bitmap 0.00236s (GAP/ours 2.13) | ours merge 0.00372s (GAP/ours 1.35)
- ego-Facebook p=8: GAP 0.00320s (p90 0.00324, n=5) | ours bitmap 0.00178s (GAP/ours 1.80) | ours merge 0.00330s (GAP/ours 0.97)
- com-DBLP p=8: GAP 0.00828s (p90 0.00839, n=5) | ours bitmap 0.00941s (GAP/ours 0.88) | ours merge 0.00945s (GAP/ours 0.88)
- roadNet-CA p=8: GAP 0.00740s (p90 0.00743, n=5) | ours bitmap 0.02706s (GAP/ours 0.27) | ours merge 0.02516s (GAP/ours 0.29)
- web-Google p=8: GAP 0.16219s (p90 0.16289, n=5) | ours bitmap 0.04108s (GAP/ours 3.95) | ours merge 0.04266s (GAP/ours 3.80)
- com-Youtube p=8: GAP 0.06575s (p90 0.06628, n=5) | ours bitmap 0.03353s (GAP/ours 1.96) | ours merge 0.04707s (GAP/ours 1.40)
- wiki-Talk p=8: GAP 0.11343s (p90 0.11407, n=5) | ours bitmap 0.06591s (GAP/ours 1.72) | ours merge 0.10546s (GAP/ours 1.08)
- as-Skitter p=8: GAP 0.22877s (p90 0.22944, n=5) | ours bitmap 0.12431s (GAP/ours 1.84) | ours merge 0.19629s (GAP/ours 1.17)
- com-LiveJournal p=8: GAP 1.07336s (p90 1.07398, n=5) | ours bitmap 0.78951s (GAP/ours 1.36) | ours merge 1.10984s (GAP/ours 0.97)
- com-Orkut p=8: GAP 10.13932s (p90 10.14437, n=5) | ours bitmap 4.82985s (GAP/ours 2.10) | ours merge 8.81619s (GAP/ours 1.15)

p=8: GAP/ours geomean bitmap 1.39 [0.27, 3.95], merge 1.04 [0.29, 3.80] over 12 graphs

## Strong scaling (median; speedup vs sequential)

- ca-HepTh merge: Tseq=0.00043s, T1/Tseq=1.039; p=1: S=0.96 (p90 0.94) E=0.96, p=2: S=1.94 (p90 1.89) E=0.97, p=3: S=2.59 (p90 2.51) E=0.86, p=4: S=3.35 (p90 3.22) E=0.84, p=6: S=0.96 (p90 0.92) E=0.16, p=8: S=3.32 (p90 1.24) E=0.42
- ca-HepTh hash: Tseq=0.00046s, T1/Tseq=1.033; p=1: S=0.97 (p90 0.93) E=0.97, p=2: S=1.94 (p90 1.91) E=0.97, p=3: S=2.68 (p90 2.67) E=0.89, p=4: S=3.50 (p90 3.39) E=0.88, p=6: S=1.15 (p90 0.41) E=0.19, p=8: S=3.48 (p90 3.28) E=0.44
- ca-CondMat merge: Tseq=0.00246s, T1/Tseq=1.026; p=1: S=0.97 (p90 0.97) E=0.97, p=2: S=2.03 (p90 2.01) E=1.01, p=3: S=2.97 (p90 2.74) E=0.99, p=4: S=3.92 (p90 3.90) E=0.98, p=6: S=1.21 (p90 1.20) E=0.20, p=8: S=3.76 (p90 3.74) E=0.47
- ca-CondMat hash: Tseq=0.00200s, T1/Tseq=1.033; p=1: S=0.97 (p90 0.97) E=0.97, p=2: S=2.08 (p90 2.07) E=1.04, p=3: S=3.06 (p90 3.05) E=1.02, p=4: S=4.03 (p90 3.98) E=1.01, p=6: S=0.65 (p90 0.61) E=0.11, p=8: S=5.20 (p90 2.15) E=0.65
- ca-AstroPh merge: Tseq=0.01606s, T1/Tseq=0.976; p=1: S=1.02 (p90 1.00) E=1.02, p=2: S=1.97 (p90 1.95) E=0.98, p=3: S=2.94 (p90 2.94) E=0.98, p=4: S=3.89 (p90 3.88) E=0.97, p=6: S=5.09 (p90 2.24) E=0.85, p=8: S=6.06 (p90 5.61) E=0.76
- ca-AstroPh hash: Tseq=0.00595s, T1/Tseq=0.848; p=1: S=1.18 (p90 1.14) E=1.18, p=2: S=2.21 (p90 2.20) E=1.11, p=3: S=3.31 (p90 3.29) E=1.10, p=4: S=4.40 (p90 4.37) E=1.10, p=6: S=5.02 (p90 4.99) E=0.84, p=8: S=4.62 (p90 4.61) E=0.58
- ego-Facebook merge: Tseq=0.01062s, T1/Tseq=0.964; p=1: S=1.04 (p90 1.01) E=1.04, p=2: S=1.98 (p90 1.97) E=0.99, p=3: S=2.97 (p90 2.96) E=0.99, p=4: S=3.82 (p90 3.81) E=0.95, p=6: S=3.07 (p90 2.61) E=0.51, p=8: S=4.98 (p90 1.80) E=0.62
- ego-Facebook hash: Tseq=0.00297s, T1/Tseq=0.967; p=1: S=1.03 (p90 1.02) E=1.03, p=2: S=2.36 (p90 2.35) E=1.18, p=3: S=3.49 (p90 3.47) E=1.16, p=4: S=4.51 (p90 4.49) E=1.13, p=6: S=1.16 (p90 1.07) E=0.19, p=8: S=4.85 (p90 3.62) E=0.61
- com-DBLP merge: Tseq=0.02258s, T1/Tseq=0.991; p=1: S=1.01 (p90 1.01) E=1.01, p=2: S=1.90 (p90 1.85) E=0.95, p=3: S=2.80 (p90 2.80) E=0.93, p=4: S=3.76 (p90 3.75) E=0.94, p=6: S=4.69 (p90 2.60) E=0.78, p=8: S=5.43 (p90 5.40) E=0.68
- com-DBLP hash: Tseq=0.02034s, T1/Tseq=0.973; p=1: S=1.03 (p90 1.03) E=1.03, p=2: S=1.93 (p90 1.92) E=0.97, p=3: S=2.86 (p90 2.85) E=0.95, p=4: S=3.82 (p90 3.79) E=0.96, p=6: S=4.60 (p90 4.48) E=0.77, p=8: S=4.93 (p90 4.91) E=0.62
- roadNet-CA merge: Tseq=0.02211s, T1/Tseq=0.984; p=1: S=1.02 (p90 1.01) E=1.02, p=2: S=1.70 (p90 1.67) E=0.85, p=3: S=2.43 (p90 2.41) E=0.81, p=4: S=3.08 (p90 3.07) E=0.77, p=6: S=4.03 (p90 2.37) E=0.67, p=8: S=4.84 (p90 4.63) E=0.60
- roadNet-CA hash: Tseq=0.02808s, T1/Tseq=1.014; p=1: S=0.99 (p90 0.98) E=0.99, p=2: S=1.68 (p90 1.68) E=0.84, p=3: S=2.43 (p90 2.42) E=0.81, p=4: S=3.09 (p90 3.08) E=0.77, p=6: S=3.83 (p90 3.80) E=0.64, p=8: S=4.34 (p90 4.30) E=0.54
- web-Google merge: Tseq=0.10833s, T1/Tseq=1.011; p=1: S=0.99 (p90 0.99) E=0.99, p=2: S=1.93 (p90 1.93) E=0.97, p=3: S=2.91 (p90 2.88) E=0.97, p=4: S=3.84 (p90 3.80) E=0.96, p=6: S=4.66 (p90 4.25) E=0.78, p=8: S=5.68 (p90 5.67) E=0.71
- web-Google hash: Tseq=0.08884s, T1/Tseq=0.996; p=1: S=1.00 (p90 1.00) E=1.00, p=2: S=1.94 (p90 1.92) E=0.97, p=3: S=2.91 (p90 2.91) E=0.97, p=4: S=3.85 (p90 3.84) E=0.96, p=6: S=4.24 (p90 4.05) E=0.71, p=8: S=5.07 (p90 5.00) E=0.63
- com-Youtube merge: Tseq=0.16437s, T1/Tseq=1.010; p=1: S=0.99 (p90 0.99) E=0.99, p=2: S=1.94 (p90 1.94) E=0.97, p=3: S=2.91 (p90 2.84) E=0.97, p=4: S=3.82 (p90 3.76) E=0.96, p=6: S=4.57 (p90 4.29) E=0.76, p=8: S=5.73 (p90 5.72) E=0.72
- com-Youtube hash: Tseq=0.07610s, T1/Tseq=0.994; p=1: S=1.01 (p90 1.01) E=1.01, p=2: S=1.91 (p90 1.90) E=0.95, p=3: S=2.85 (p90 2.84) E=0.95, p=4: S=3.76 (p90 3.73) E=0.94, p=6: S=3.73 (p90 3.68) E=0.62, p=8: S=5.03 (p90 4.93) E=0.63
- wiki-Talk merge: Tseq=0.37978s, T1/Tseq=1.030; p=1: S=0.97 (p90 0.97) E=0.97, p=2: S=1.91 (p90 1.90) E=0.96, p=3: S=2.84 (p90 2.84) E=0.95, p=4: S=3.76 (p90 3.74) E=0.94, p=6: S=4.55 (p90 4.27) E=0.76, p=8: S=5.21 (p90 5.20) E=0.65
- wiki-Talk hash: Tseq=0.15401s, T1/Tseq=0.991; p=1: S=1.01 (p90 1.00) E=1.01, p=2: S=1.95 (p90 1.94) E=0.97, p=3: S=2.88 (p90 2.87) E=0.96, p=4: S=3.79 (p90 3.76) E=0.95, p=6: S=4.25 (p90 3.94) E=0.71, p=8: S=4.61 (p90 4.58) E=0.58
- as-Skitter merge: Tseq=0.81738s, T1/Tseq=1.023; p=1: S=0.98 (p90 0.97) E=0.98, p=2: S=1.92 (p90 1.92) E=0.96, p=3: S=2.88 (p90 2.87) E=0.96, p=4: S=3.81 (p90 3.81) E=0.95, p=6: S=4.81 (p90 4.67) E=0.80, p=8: S=5.57 (p90 5.57) E=0.70
- as-Skitter hash: Tseq=0.37526s, T1/Tseq=0.999; p=1: S=1.00 (p90 1.00) E=1.00, p=2: S=1.93 (p90 1.93) E=0.97, p=3: S=2.89 (p90 2.89) E=0.96, p=4: S=3.83 (p90 3.83) E=0.96, p=6: S=4.46 (p90 4.23) E=0.74, p=8: S=5.02 (p90 5.02) E=0.63
- com-LiveJournal merge: Tseq=5.59438s, T1/Tseq=1.018; p=1: S=0.98 (p90 0.98) E=0.98, p=2: S=1.94 (p90 1.94) E=0.97, p=3: S=2.92 (p90 2.91) E=0.97, p=4: S=3.88 (p90 3.83) E=0.97, p=6: S=5.04 (p90 4.96) E=0.84, p=8: S=6.10 (p90 6.09) E=0.76
- com-LiveJournal hash: Tseq=3.14523s, T1/Tseq=1.000; p=1: S=1.00 (p90 1.00) E=1.00, p=2: S=1.96 (p90 1.96) E=0.98, p=3: S=2.95 (p90 2.95) E=0.98, p=4: S=3.93 (p90 3.92) E=0.98, p=6: S=4.62 (p90 4.57) E=0.77, p=8: S=5.27 (p90 5.23) E=0.66
- com-Orkut merge: Tseq=50.93722s, T1/Tseq=1.007; p=1: S=0.99 (p90 0.99) E=0.99, p=2: S=1.98 (p90 1.97) E=0.99, p=3: S=2.97 (p90 2.96) E=0.99, p=4: S=3.95 (p90 3.93) E=0.99, p=6: S=5.08 (p90 5.06) E=0.85, p=8: S=6.27 (p90 6.25) E=0.78
- com-Orkut hash: Tseq=23.76436s, T1/Tseq=0.999; p=1: S=1.00 (p90 0.99) E=1.00, p=2: S=1.98 (p90 1.96) E=0.99, p=3: S=2.98 (p90 2.95) E=0.99, p=4: S=3.96 (p90 3.92) E=0.99, p=6: S=4.85 (p90 4.80) E=0.81, p=8: S=5.74 (p90 5.69) E=0.72

## Ablations at p_max (time relative to main variant; geomean [min, max], worst graph)

- OMP_PROC_BIND=spread (merge): 1.01 [1.00, 1.02] worst Skitter (n=2)
- OMP_PROC_BIND=false (merge): 1.00 [1.00, 1.00] worst LiveJournal (n=2)
- OMP_PROC_BIND=spread (bitmap): 1.01 [1.00, 1.03] worst Skitter (n=2)
- OMP_PROC_BIND=false (bitmap): 1.00 [1.00, 1.00] worst LiveJournal (n=2)

## Microbenchmarks (cluster-disi-1547419)

kind,threads,value,unit
triad_bandwidth,1,16.293,GB/s
triad_bandwidth,2,30.527,GB/s
triad_bandwidth,3,41.435,GB/s
triad_bandwidth,4,50.592,GB/s
triad_bandwidth,6,45.849,GB/s
triad_bandwidth,8,56.015,GB/s
merge_ns_per_iter,1,1.4230,ns
merge_ns_per_iter,2,1.4278,ns
merge_ns_per_iter,3,1.4301,ns
merge_ns_per_iter,4,1.4307,ns
merge_ns_per_iter,6,1.7186,ns
merge_ns_per_iter,8,1.7309,ns
bitmap_ns_per_probe,1,0.4752,ns
bitmap_ns_per_probe,2,0.4783,ns
bitmap_ns_per_probe,3,0.4745,ns
bitmap_ns_per_probe,4,0.4766,ns
bitmap_ns_per_probe,6,0.9454,ns
bitmap_ns_per_probe,8,0.9589,ns

