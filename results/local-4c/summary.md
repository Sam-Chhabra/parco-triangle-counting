# Summary of results/local-4c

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

8032 timed samples, 761 distinct configurations, all counts identical per graph and equal to SNAP: True

## External baseline: GAP tc (median trial) vs ours (relabel + count)

- ca-HepTh p=4: GAP 0.00039s (p90 0.00042, n=10) | ours bitmap 0.00036s (GAP/ours 1.07) | ours merge 0.00036s (GAP/ours 1.07)
- ca-CondMat p=4: GAP 0.00160s (p90 0.00164, n=10) | ours bitmap 0.00112s (GAP/ours 1.42) | ours merge 0.00126s (GAP/ours 1.27)
- ca-AstroPh p=4: GAP 0.00727s (p90 0.00747, n=10) | ours bitmap 0.00254s (GAP/ours 2.86) | ours merge 0.00526s (GAP/ours 1.38)
- ego-Facebook p=4: GAP 0.00401s (p90 0.00404, n=10) | ours bitmap 0.00157s (GAP/ours 2.55) | ours merge 0.00379s (GAP/ours 1.06)
- com-DBLP p=4: GAP 0.01741s (p90 0.01825, n=10) | ours bitmap 0.01345s (GAP/ours 1.29) | ours merge 0.01448s (GAP/ours 1.20)
- roadNet-CA p=4: GAP 0.01064s (p90 0.01085, n=10) | ours bitmap 0.03643s (GAP/ours 0.29) | ours merge 0.03488s (GAP/ours 0.31)
- web-Google p=4: GAP 0.15473s (p90 0.16122, n=10) | ours bitmap 0.06583s (GAP/ours 2.35) | ours merge 0.07326s (GAP/ours 2.11)
- com-Youtube p=4: GAP 0.08658s (p90 0.08712, n=10) | ours bitmap 0.04802s (GAP/ours 1.80) | ours merge 0.07821s (GAP/ours 1.11)
- wiki-Talk p=4: GAP 0.15571s (p90 0.16079, n=10) | ours bitmap 0.07949s (GAP/ours 1.96) | ours merge 0.14642s (GAP/ours 1.06)
- as-Skitter p=4: GAP 0.30793s (p90 0.31413, n=10) | ours bitmap 0.20797s (GAP/ours 1.48) | ours merge 0.34700s (GAP/ours 0.89)
- com-LiveJournal p=4: GAP 1.89955s (p90 1.93489, n=5) | ours bitmap 1.08012s (GAP/ours 1.76) | ours merge 2.14353s (GAP/ours 0.89)
- com-Orkut p=4: GAP 20.17949s (p90 20.43032, n=5) | ours bitmap 7.84506s (GAP/ours 2.57) | ours merge 17.88748s (GAP/ours 1.13)

p=4: GAP/ours geomean bitmap 1.58 [0.29, 2.86], merge 1.04 [0.31, 2.11] over 12 graphs

## Table I (p_max = 4)

- ca-HepTh: n=9877 m=25973 dmax=65 davg=5.26 skew=2.38 T=28339 read=0.0025s csr=0.0015s orient(relabel)=0.00022s orient(id)=0.00011s | merge Tseq=0.00037s S4=2.59 E=0.65 | hash Tseq=0.00036s S4=2.53 E=0.63 | hash/merge seq speedup=1.02
- ca-CondMat: n=23133 m=93439 dmax=279 davg=8.08 skew=2.73 T=173361 read=0.0080s csr=0.0054s orient(relabel)=0.00066s orient(id)=0.00025s | merge Tseq=0.00215s S4=3.56 E=0.89 | hash Tseq=0.00154s S4=3.34 E=0.83 | hash/merge seq speedup=1.39
- ca-AstroPh: n=18772 m=198050 dmax=504 davg=21.10 skew=3.10 T=1351441 read=0.0142s csr=0.0093s orient(relabel)=0.00129s orient(id)=0.00032s | merge Tseq=0.01522s S4=3.84 E=0.96 | hash Tseq=0.00394s S4=3.15 E=0.79 | hash/merge seq speedup=3.86
- ego-Facebook: n=4039 m=88234 dmax=1045 davg=43.69 skew=2.44 T=1612010 read=0.0048s csr=0.0017s orient(relabel)=0.00093s orient(id)=0.00011s | merge Tseq=0.01010s S4=3.54 E=0.88 | hash Tseq=0.00176s S4=2.75 E=0.69 | hash/merge seq speedup=5.75
- com-DBLP: n=317080 m=1049866 dmax=343 davg=6.62 skew=3.28 T=2224385 read=0.0415s csr=0.0179s orient(relabel)=0.00715s orient(id)=0.00316s | merge Tseq=0.02612s S4=3.56 E=0.89 | hash Tseq=0.02104s S4=3.34 E=0.83 | hash/merge seq speedup=1.24
- roadNet-CA: n=1965206 m=2766607 dmax=12 davg=2.82 skew=1.12 T=120676 read=0.1797s csr=0.1117s orient(relabel)=0.02716s orient(id)=0.01414s | merge Tseq=0.02052s S4=2.66 E=0.67 | hash Tseq=0.02637s S4=2.85 E=0.71 | hash/merge seq speedup=0.78
- web-Google: n=875713 m=4322051 dmax=6332 davg=9.87 skew=17.15 T=13391903 read=0.1752s csr=0.1574s orient(relabel)=0.03881s orient(id)=0.01239s | merge Tseq=0.13376s S4=3.88 E=0.97 | hash Tseq=0.10207s S4=3.78 E=0.94 | hash/merge seq speedup=1.31
- com-Youtube: n=1134890 m=2987624 dmax=28754 davg=5.27 skew=93.93 T=3056386 read=0.1137s csr=0.0849s orient(relabel)=0.02477s orient(id)=0.00999s | merge Tseq=0.19241s S4=3.60 E=0.90 | hash Tseq=0.08729s S4=3.75 E=0.94 | hash/merge seq speedup=2.20
- wiki-Talk: n=2394385 m=4659565 dmax=100029 davg=3.89 skew=694.67 T=9203519 read=0.1601s csr=0.1736s orient(relabel)=0.04316s orient(id)=0.01340s | merge Tseq=0.38726s S4=3.75 E=0.94 | hash Tseq=0.13087s S4=3.60 E=0.90 | hash/merge seq speedup=2.96
- as-Skitter: n=1696415 m=11095298 dmax=35455 davg=13.08 skew=110.47 T=28769868 read=0.3326s csr=0.2467s orient(relabel)=0.10630s orient(id)=0.03521s | merge Tseq=0.96132s S4=3.99 E=1.00 | hash Tseq=0.39051s S4=3.84 E=0.96 | hash/merge seq speedup=2.46
- com-LiveJournal: n=3997962 m=34681189 dmax=14815 davg=17.35 skew=7.13 T=177820130 read=1.2612s csr=0.9038s orient(relabel)=0.33113s orient(id)=0.10599s | merge Tseq=8.64055s S4=4.77 E=1.19 | hash Tseq=3.72702s S4=4.98 E=1.24 | hash/merge seq speedup=2.32
- com-Orkut: n=3072441 m=117185083 dmax=33313 davg=76.28 skew=5.12 T=627584181 read=4.9856s csr=3.5525s orient(relabel)=1.17822s orient(id)=0.27827s | merge Tseq=72.26340s S4=4.32 E=1.08 | hash Tseq=30.69973s S4=4.60 E=1.15 | hash/merge seq speedup=2.35

## Strong scaling (median; speedup vs sequential)

- ca-HepTh merge: Tseq=0.00037s, T1/Tseq=0.964; p=1: S=1.04 (p90 0.92) E=1.04, p=2: S=1.62 (p90 1.52) E=0.81, p=3: S=2.02 (p90 1.86) E=0.67, p=4: S=2.59 (p90 2.41) E=0.65
- ca-HepTh hash: Tseq=0.00036s, T1/Tseq=1.042; p=1: S=0.96 (p90 0.90) E=0.96, p=2: S=1.57 (p90 1.50) E=0.78, p=3: S=1.88 (p90 1.77) E=0.63, p=4: S=2.53 (p90 2.34) E=0.63
- ca-CondMat merge: Tseq=0.00215s, T1/Tseq=0.968; p=1: S=1.03 (p90 1.02) E=1.03, p=2: S=1.93 (p90 1.91) E=0.97, p=3: S=2.74 (p90 2.68) E=0.91, p=4: S=3.56 (p90 3.36) E=0.89
- ca-CondMat hash: Tseq=0.00154s, T1/Tseq=1.017; p=1: S=0.98 (p90 0.98) E=0.98, p=2: S=1.82 (p90 1.57) E=0.91, p=3: S=2.52 (p90 2.41) E=0.84, p=4: S=3.34 (p90 3.07) E=0.83
- ca-AstroPh merge: Tseq=0.01522s, T1/Tseq=0.973; p=1: S=1.03 (p90 1.02) E=1.03, p=2: S=1.98 (p90 1.83) E=0.99, p=3: S=2.90 (p90 2.76) E=0.97, p=4: S=3.84 (p90 3.25) E=0.96
- ca-AstroPh hash: Tseq=0.00394s, T1/Tseq=1.022; p=1: S=0.98 (p90 0.97) E=0.98, p=2: S=1.83 (p90 1.59) E=0.91, p=3: S=2.67 (p90 2.16) E=0.89, p=4: S=3.15 (p90 2.93) E=0.79
- ego-Facebook merge: Tseq=0.01010s, T1/Tseq=0.986; p=1: S=1.01 (p90 0.73) E=1.01, p=2: S=2.00 (p90 1.75) E=1.00, p=3: S=2.84 (p90 2.72) E=0.95, p=4: S=3.54 (p90 2.61) E=0.88
- ego-Facebook hash: Tseq=0.00176s, T1/Tseq=1.025; p=1: S=0.98 (p90 0.95) E=0.98, p=2: S=1.85 (p90 1.48) E=0.92, p=3: S=2.25 (p90 1.96) E=0.75, p=4: S=2.75 (p90 0.25) E=0.69
- com-DBLP merge: Tseq=0.02612s, T1/Tseq=0.975; p=1: S=1.03 (p90 0.81) E=1.03, p=2: S=1.79 (p90 1.76) E=0.89, p=3: S=2.75 (p90 2.57) E=0.92, p=4: S=3.56 (p90 3.33) E=0.89
- com-DBLP hash: Tseq=0.02104s, T1/Tseq=1.022; p=1: S=0.98 (p90 0.84) E=0.98, p=2: S=1.79 (p90 1.57) E=0.89, p=3: S=2.57 (p90 2.40) E=0.86, p=4: S=3.34 (p90 3.21) E=0.83
- roadNet-CA merge: Tseq=0.02052s, T1/Tseq=1.045; p=1: S=0.96 (p90 0.91) E=0.96, p=2: S=1.57 (p90 1.33) E=0.79, p=3: S=2.13 (p90 2.09) E=0.71, p=4: S=2.66 (p90 2.60) E=0.67
- roadNet-CA hash: Tseq=0.02637s, T1/Tseq=1.052; p=1: S=0.95 (p90 0.91) E=0.95, p=2: S=1.56 (p90 1.38) E=0.78, p=3: S=2.22 (p90 2.06) E=0.74, p=4: S=2.85 (p90 2.72) E=0.71
- web-Google merge: Tseq=0.13376s, T1/Tseq=1.000; p=1: S=1.00 (p90 0.98) E=1.00, p=2: S=1.92 (p90 1.73) E=0.96, p=3: S=2.71 (p90 2.52) E=0.90, p=4: S=3.88 (p90 3.58) E=0.97
- web-Google hash: Tseq=0.10207s, T1/Tseq=1.037; p=1: S=0.96 (p90 0.92) E=0.96, p=2: S=1.80 (p90 1.44) E=0.90, p=3: S=2.65 (p90 2.27) E=0.88, p=4: S=3.78 (p90 3.22) E=0.94
- com-Youtube merge: Tseq=0.19241s, T1/Tseq=1.015; p=1: S=0.99 (p90 0.96) E=0.99, p=2: S=1.84 (p90 1.72) E=0.92, p=3: S=2.71 (p90 2.54) E=0.90, p=4: S=3.60 (p90 3.49) E=0.90
- com-Youtube hash: Tseq=0.08729s, T1/Tseq=0.990; p=1: S=1.01 (p90 0.90) E=1.01, p=2: S=1.89 (p90 1.75) E=0.94, p=3: S=2.80 (p90 2.58) E=0.93, p=4: S=3.75 (p90 3.55) E=0.94
- wiki-Talk merge: Tseq=0.38726s, T1/Tseq=1.011; p=1: S=0.99 (p90 0.92) E=0.99, p=2: S=1.92 (p90 1.86) E=0.96, p=3: S=2.84 (p90 2.71) E=0.95, p=4: S=3.75 (p90 3.30) E=0.94
- wiki-Talk hash: Tseq=0.13087s, T1/Tseq=1.009; p=1: S=0.99 (p90 0.95) E=0.99, p=2: S=1.77 (p90 1.73) E=0.88, p=3: S=2.67 (p90 2.51) E=0.89, p=4: S=3.60 (p90 3.28) E=0.90
- as-Skitter merge: Tseq=0.96132s, T1/Tseq=0.924; p=1: S=1.08 (p90 0.98) E=1.08, p=2: S=2.00 (p90 1.89) E=1.00, p=3: S=2.96 (p90 2.88) E=0.99, p=4: S=3.99 (p90 3.82) E=1.00
- as-Skitter hash: Tseq=0.39051s, T1/Tseq=1.031; p=1: S=0.97 (p90 0.88) E=0.97, p=2: S=1.89 (p90 1.78) E=0.94, p=3: S=2.85 (p90 2.63) E=0.95, p=4: S=3.84 (p90 3.40) E=0.96
- com-LiveJournal merge: Tseq=8.64055s, T1/Tseq=0.986; p=1: S=1.01 (p90 0.97) E=1.01, p=2: S=2.28 (p90 2.10) E=1.14, p=3: S=3.41 (p90 3.30) E=1.14, p=4: S=4.77 (p90 4.41) E=1.19
- com-LiveJournal hash: Tseq=3.72702s, T1/Tseq=0.920; p=1: S=1.09 (p90 0.96) E=1.09, p=2: S=2.30 (p90 2.11) E=1.15, p=3: S=3.42 (p90 3.22) E=1.14, p=4: S=4.98 (p90 4.54) E=1.24
- com-Orkut merge: Tseq=72.26340s, T1/Tseq=0.930; p=1: S=1.08 (p90 0.94) E=1.08, p=2: S=2.14 (p90 1.90) E=1.07, p=3: S=3.08 (p90 2.99) E=1.03, p=4: S=4.32 (p90 4.00) E=1.08
- com-Orkut hash: Tseq=30.69973s, T1/Tseq=1.053; p=1: S=0.95 (p90 0.86) E=0.95, p=2: S=2.05 (p90 1.99) E=1.03, p=3: S=3.37 (p90 3.11) E=1.12, p=4: S=4.60 (p90 4.21) E=1.15

## Second platform: bare metal (results/cluster-disi-1547419): 4 cores x 2 hardware threads

- ca-HepTh merge: Tseq=0.00043s; S(4)=3.35 (p90 3.22) E=0.84; S(8)=3.32 (p90 1.24); T(4)/T(8)=0.99; p*mean(busy)/T(1): p=4 1.115, p=8 2.211
- ca-HepTh hash: Tseq=0.00046s; S(4)=3.50 (p90 3.39) E=0.88; S(8)=3.48 (p90 3.28); T(4)/T(8)=1.00; p*mean(busy)/T(1): p=4 1.077, p=8 2.123
- ca-CondMat merge: Tseq=0.00246s; S(4)=3.92 (p90 3.90) E=0.98; S(8)=3.76 (p90 3.74); T(4)/T(8)=0.96; p*mean(busy)/T(1): p=4 0.988, p=8 2.055
- ca-CondMat hash: Tseq=0.00200s; S(4)=4.03 (p90 3.98) E=1.01; S(8)=5.20 (p90 2.15); T(4)/T(8)=1.29; p*mean(busy)/T(1): p=4 0.956, p=8 1.475
- ca-AstroPh merge: Tseq=0.01606s; S(4)=3.89 (p90 3.88) E=0.97; S(8)=6.06 (p90 5.61); T(4)/T(8)=1.56; p*mean(busy)/T(1): p=4 1.044, p=8 1.338
- ca-AstroPh hash: Tseq=0.00595s; S(4)=4.40 (p90 4.37) E=1.10; S(8)=4.62 (p90 4.61); T(4)/T(8)=1.05; p*mean(busy)/T(1): p=4 1.070, p=8 2.026
- ego-Facebook merge: Tseq=0.01062s; S(4)=3.82 (p90 3.81) E=0.95; S(8)=4.98 (p90 1.80); T(4)/T(8)=1.31; p*mean(busy)/T(1): p=4 1.047, p=8 1.485
- ego-Facebook hash: Tseq=0.00297s; S(4)=4.51 (p90 4.49) E=1.13; S(8)=4.85 (p90 3.62); T(4)/T(8)=1.08; p*mean(busy)/T(1): p=4 0.881, p=8 1.512
- com-DBLP merge: Tseq=0.02258s; S(4)=3.76 (p90 3.75) E=0.94; S(8)=5.43 (p90 5.40); T(4)/T(8)=1.45; p*mean(busy)/T(1): p=4 1.052, p=8 1.401
- com-DBLP hash: Tseq=0.02034s; S(4)=3.82 (p90 3.79) E=0.96; S(8)=4.93 (p90 4.91); T(4)/T(8)=1.29; p*mean(busy)/T(1): p=4 1.069, p=8 1.628
- roadNet-CA merge: Tseq=0.02211s; S(4)=3.08 (p90 3.07) E=0.77; S(8)=4.84 (p90 4.63); T(4)/T(8)=1.57; p*mean(busy)/T(1): p=4 1.319, p=8 1.681
- roadNet-CA hash: Tseq=0.02808s; S(4)=3.09 (p90 3.08) E=0.77; S(8)=4.34 (p90 4.30); T(4)/T(8)=1.40; p*mean(busy)/T(1): p=4 1.275, p=8 1.816
- web-Google merge: Tseq=0.10833s; S(4)=3.84 (p90 3.80) E=0.96; S(8)=5.68 (p90 5.67); T(4)/T(8)=1.48; p*mean(busy)/T(1): p=4 1.030, p=8 1.394
- web-Google hash: Tseq=0.08884s; S(4)=3.85 (p90 3.84) E=0.96; S(8)=5.07 (p90 5.00); T(4)/T(8)=1.32; p*mean(busy)/T(1): p=4 1.042, p=8 1.583
- com-Youtube merge: Tseq=0.16437s; S(4)=3.82 (p90 3.76) E=0.96; S(8)=5.73 (p90 5.72); T(4)/T(8)=1.50; p*mean(busy)/T(1): p=4 1.035, p=8 1.378
- com-Youtube hash: Tseq=0.07610s; S(4)=3.76 (p90 3.73) E=0.94; S(8)=5.03 (p90 4.93); T(4)/T(8)=1.34; p*mean(busy)/T(1): p=4 1.070, p=8 1.599
- wiki-Talk merge: Tseq=0.37978s; S(4)=3.76 (p90 3.74) E=0.94; S(8)=5.21 (p90 5.20); T(4)/T(8)=1.38; p*mean(busy)/T(1): p=4 1.030, p=8 1.485
- wiki-Talk hash: Tseq=0.15401s; S(4)=3.79 (p90 3.76) E=0.95; S(8)=4.61 (p90 4.58); T(4)/T(8)=1.22; p*mean(busy)/T(1): p=4 1.065, p=8 1.749
- as-Skitter merge: Tseq=0.81738s; S(4)=3.81 (p90 3.81) E=0.95; S(8)=5.57 (p90 5.57); T(4)/T(8)=1.46; p*mean(busy)/T(1): p=4 1.026, p=8 1.402
- as-Skitter hash: Tseq=0.37526s; S(4)=3.83 (p90 3.83) E=0.96; S(8)=5.02 (p90 5.02); T(4)/T(8)=1.31; p*mean(busy)/T(1): p=4 1.045, p=8 1.594
- com-LiveJournal merge: Tseq=5.59438s; S(4)=3.88 (p90 3.83) E=0.97; S(8)=6.10 (p90 6.09); T(4)/T(8)=1.57; p*mean(busy)/T(1): p=4 1.013, p=8 1.289
- com-LiveJournal hash: Tseq=3.14523s; S(4)=3.93 (p90 3.92) E=0.98; S(8)=5.27 (p90 5.23); T(4)/T(8)=1.34; p*mean(busy)/T(1): p=4 1.018, p=8 1.519
- com-Orkut merge: Tseq=50.93722s; S(4)=3.95 (p90 3.93) E=0.99; S(8)=6.27 (p90 6.25); T(4)/T(8)=1.59; p*mean(busy)/T(1): p=4 1.006, p=8 1.267
- com-Orkut hash: Tseq=23.76436s; S(4)=3.96 (p90 3.92) E=0.99; S(8)=5.74 (p90 5.69); T(4)/T(8)=1.45; p*mean(busy)/T(1): p=4 1.012, p=8 1.394

Tseq > 20 ms except roadNet-CA (7 graphs, both kernels): S(4) 3.76-3.96, p90 >= 3.73, E(4) 0.94-0.99; S(8) 4.61-6.27
T(4)/T(8), merge, Tseq > 20 ms: 1.38-1.59
T(4)/T(8), hash, Tseq > 20 ms: 1.22-1.45
LiveJournal and Orkut: S(4) 3.88-3.96; p*mean(busy)/T(1) at p=4: 1.006-1.018
p90/median of the parallel runs: median over configurations 1.006
- com-LiveJournal merge p=4: list read rate 2.94 GB/s
- com-LiveJournal hash p=4: list read rate 5.16 GB/s
- com-Orkut merge p=4: list read rate 3.53 GB/s
- com-Orkut hash p=4: list read rate 5.95 GB/s

## Hypothesis: time(id)/time(degree-relabel)

- roadNet-CA [merge] skew=1.12: p=1 ratio=1.11 (model 1.14; id/degree=0.77); end-to-end p=4 ratio=0.63 [orient id 0.0141s relabel 0.0283s; count id 0.0099s relabel 0.0099s]
- roadNet-CA [gallop] skew=1.12: p=1 ratio=1.22 (model nan; id/degree=0.80); end-to-end p=4 ratio=0.67 [orient id 0.0141s relabel 0.0283s; count id 0.0114s relabel 0.0097s]
- roadNet-CA [hash] skew=1.12: p=1 ratio=1.25 (model 1.19; id/degree=1.10); end-to-end p=4 ratio=0.73 [orient id 0.0141s relabel 0.0283s; count id 0.0146s relabel 0.0109s]
- ca-HepTh [merge] skew=2.38: p=1 ratio=1.80 (model 1.64; id/degree=0.86); end-to-end p=4 ratio=0.90 [orient id 0.0001s relabel 0.0002s; count id 0.0002s relabel 0.0001s]
- ca-HepTh [gallop] skew=2.38: p=1 ratio=1.71 (model nan; id/degree=0.83); end-to-end p=4 ratio=0.94 [orient id 0.0001s relabel 0.0002s; count id 0.0002s relabel 0.0001s]
- ca-HepTh [hash] skew=2.38: p=1 ratio=1.14 (model 1.07; id/degree=0.93); end-to-end p=4 ratio=0.69 [orient id 0.0001s relabel 0.0002s; count id 0.0001s relabel 0.0001s]
- ego-Facebook [merge] skew=2.44: p=1 ratio=1.52 (model 1.62; id/degree=0.98); end-to-end p=4 ratio=1.18 [orient id 0.0001s relabel 0.0008s; count id 0.0040s relabel 0.0026s]
- ego-Facebook [gallop] skew=2.44: p=1 ratio=1.69 (model nan; id/degree=0.96); end-to-end p=4 ratio=1.30 [orient id 0.0001s relabel 0.0008s; count id 0.0045s relabel 0.0027s]
- ego-Facebook [hash] skew=2.44: p=1 ratio=1.10 (model 1.04; id/degree=1.03); end-to-end p=4 ratio=0.47 [orient id 0.0001s relabel 0.0008s; count id 0.0005s relabel 0.0005s]
- ca-CondMat [merge] skew=2.73: p=1 ratio=1.88 (model 1.97; id/degree=0.98); end-to-end p=4 ratio=1.12 [orient id 0.0002s relabel 0.0006s; count id 0.0011s relabel 0.0006s]
- ca-CondMat [gallop] skew=2.73: p=1 ratio=1.86 (model nan; id/degree=0.90); end-to-end p=4 ratio=1.18 [orient id 0.0002s relabel 0.0006s; count id 0.0013s relabel 0.0007s]
- ca-CondMat [hash] skew=2.73: p=1 ratio=1.14 (model 1.19; id/degree=0.97); end-to-end p=4 ratio=0.70 [orient id 0.0002s relabel 0.0006s; count id 0.0005s relabel 0.0004s]
- ca-AstroPh [merge] skew=3.10: p=1 ratio=1.70 (model 1.79; id/degree=0.96); end-to-end p=4 ratio=1.35 [orient id 0.0003s relabel 0.0013s; count id 0.0070s relabel 0.0041s]
- ca-AstroPh [gallop] skew=3.10: p=1 ratio=1.82 (model nan; id/degree=0.99); end-to-end p=4 ratio=1.46 [orient id 0.0003s relabel 0.0013s; count id 0.0084s relabel 0.0046s]
- ca-AstroPh [hash] skew=3.10: p=1 ratio=1.20 (model 1.13; id/degree=1.02); end-to-end p=4 ratio=0.69 [orient id 0.0003s relabel 0.0013s; count id 0.0014s relabel 0.0012s]
- com-DBLP [merge] skew=3.28: p=1 ratio=2.64 (model 2.27; id/degree=1.10); end-to-end p=4 ratio=1.46 [orient id 0.0032s relabel 0.0069s; count id 0.0171s relabel 0.0069s]
- com-DBLP [gallop] skew=3.28: p=1 ratio=2.40 (model nan; id/degree=1.08); end-to-end p=4 ratio=1.44 [orient id 0.0032s relabel 0.0069s; count id 0.0184s relabel 0.0080s]
- com-DBLP [hash] skew=3.28: p=1 ratio=1.32 (model 1.19; id/degree=0.99); end-to-end p=4 ratio=0.82 [orient id 0.0032s relabel 0.0069s; count id 0.0073s relabel 0.0059s]
- com-Orkut [merge] skew=5.12: p=1 ratio=1.91 (model 3.31; id/degree=1.47); end-to-end p=4 ratio=1.83 [orient id 0.2783s relabel 1.2098s; count id 33.9286s relabel 17.4665s]
- com-Orkut [hash] skew=5.12: p=1 ratio=0.89 (model 1.26; id/degree=0.92); end-to-end p=4 ratio=0.79 [orient id 0.2783s relabel 1.2098s; count id 6.0675s relabel 6.7842s]
- com-LiveJournal [merge] skew=7.13: p=1 ratio=1.73 (model 3.00; id/degree=1.38); end-to-end p=4 ratio=1.60 [orient id 0.1060s relabel 0.3299s; count id 3.1963s relabel 1.7378s]
- com-LiveJournal [hash] skew=7.13: p=1 ratio=0.94 (model 1.26; id/degree=1.08); end-to-end p=4 ratio=0.75 [orient id 0.1060s relabel 0.3299s; count id 0.7317s relabel 0.7872s]
- web-Google [merge] skew=17.15: p=1 ratio=8.18 (model 13.96; id/degree=1.97); end-to-end p=4 ratio=3.36 [orient id 0.0124s relabel 0.0371s; count id 0.2264s relabel 0.0340s]
- web-Google [gallop] skew=17.15: p=1 ratio=3.88 (model nan; id/degree=1.31); end-to-end p=4 ratio=1.89 [orient id 0.0124s relabel 0.0371s; count id 0.1309s relabel 0.0387s]
- web-Google [hash] skew=17.15: p=1 ratio=3.06 (model 7.48; id/degree=1.87); end-to-end p=4 ratio=1.33 [orient id 0.0124s relabel 0.0371s; count id 0.0744s relabel 0.0280s]
- com-Youtube [merge] skew=93.93: p=1 ratio=11.84 (model 20.10; id/degree=6.34); end-to-end p=4 ratio=10.44 [orient id 0.0100s relabel 0.0292s; count id 0.8346s relabel 0.0517s]
- com-Youtube [gallop] skew=93.93: p=1 ratio=2.69 (model nan; id/degree=1.62); end-to-end p=4 ratio=1.79 [orient id 0.0100s relabel 0.0292s; count id 0.1491s relabel 0.0598s]
- com-Youtube [hash] skew=93.93: p=1 ratio=1.89 (model 3.73; id/degree=1.44); end-to-end p=4 ratio=0.99 [orient id 0.0100s relabel 0.0292s; count id 0.0428s relabel 0.0241s]
- as-Skitter [merge] skew=110.47: p=1 ratio=21.85 (model 39.32; id/degree=16.70); end-to-end p=4 ratio=20.54 [orient id 0.0352s relabel 0.0807s; count id 6.7588s relabel 0.2500s]
- as-Skitter [gallop] skew=110.47: p=1 ratio=1.76 (model nan; id/degree=1.44); end-to-end p=4 ratio=1.38 [orient id 0.0352s relabel 0.0807s; count id 0.4492s relabel 0.2701s]
- as-Skitter [hash] skew=110.47: p=1 ratio=1.15 (model 2.03; id/degree=1.29); end-to-end p=4 ratio=0.80 [orient id 0.0352s relabel 0.0807s; count id 0.1135s relabel 0.1040s]
- wiki-Talk [merge] skew=694.67: p=1 ratio=10.36 (model 9.51; id/degree=6.10); end-to-end p=4 ratio=6.75 [orient id 0.0134s relabel 0.0486s; count id 0.9978s relabel 0.1013s]
- wiki-Talk [gallop] skew=694.67: p=1 ratio=5.10 (model nan; id/degree=3.23); end-to-end p=4 ratio=3.45 [orient id 0.0134s relabel 0.0486s; count id 0.5897s relabel 0.1263s]
- wiki-Talk [hash] skew=694.67: p=1 ratio=2.75 (model 2.80; id/degree=2.17); end-to-end p=4 ratio=1.16 [orient id 0.0134s relabel 0.0486s; count id 0.0869s relabel 0.0380s]
- rmat-a0.25 [merge] skew=1.03: p=1 ratio=1.02 (model 1.09; id/degree=0.62); end-to-end p=4 ratio=0.91 [orient id 0.0455s relabel 0.1645s; count id 0.8495s relabel 0.8159s]
- rmat-a0.25 [gallop] skew=1.03: p=1 ratio=0.95 (model nan; id/degree=0.69); end-to-end p=4 ratio=0.89 [orient id 0.0455s relabel 0.1645s; count id 0.7688s relabel 0.7539s]
- rmat-a0.25 [hash] skew=1.03: p=1 ratio=1.14 (model 1.00; id/degree=0.89); end-to-end p=4 ratio=0.68 [orient id 0.0455s relabel 0.1645s; count id 0.2647s relabel 0.2937s]
- rmat-a0.35 [merge] skew=1.45: p=1 ratio=1.27 (model 1.37; id/degree=0.68); end-to-end p=4 ratio=1.09 [orient id 0.0463s relabel 0.1686s; count id 0.9437s relabel 0.7370s]
- rmat-a0.35 [gallop] skew=1.45: p=1 ratio=1.24 (model nan; id/degree=0.71); end-to-end p=4 ratio=1.07 [orient id 0.0463s relabel 0.1686s; count id 0.8406s relabel 0.6574s]
- rmat-a0.35 [hash] skew=1.45: p=1 ratio=0.96 (model 1.02; id/degree=0.71); end-to-end p=4 ratio=0.83 [orient id 0.0463s relabel 0.1686s; count id 0.3319s relabel 0.2858s]
- rmat-a0.45 [merge] skew=3.97: p=1 ratio=2.00 (model 1.93; id/degree=0.88); end-to-end p=4 ratio=1.63 [orient id 0.0464s relabel 0.1791s; count id 1.7924s relabel 0.9494s]
- rmat-a0.45 [gallop] skew=3.97: p=1 ratio=1.81 (model nan; id/degree=0.82); end-to-end p=4 ratio=1.44 [orient id 0.0464s relabel 0.1791s; count id 1.5002s relabel 0.8968s]
- rmat-a0.45 [hash] skew=3.97: p=1 ratio=1.80 (model 1.16; id/degree=0.96); end-to-end p=4 ratio=0.96 [orient id 0.0464s relabel 0.1791s; count id 0.4974s relabel 0.3884s]
- rmat-a0.55 [merge] skew=16.13: p=1 ratio=2.40 (model 2.47; id/degree=1.31); end-to-end p=4 ratio=2.26 [orient id 0.0439s relabel 0.1743s; count id 4.4164s relabel 1.8016s]
- rmat-a0.55 [gallop] skew=16.13: p=1 ratio=1.89 (model nan; id/degree=1.07); end-to-end p=4 ratio=1.78 [orient id 0.0439s relabel 0.1743s; count id 3.9055s relabel 2.0402s]
- rmat-a0.55 [hash] skew=16.13: p=1 ratio=1.22 (model 1.36; id/degree=0.74); end-to-end p=4 ratio=0.95 [orient id 0.0439s relabel 0.1743s; count id 0.7637s relabel 0.6745s]
- rmat-a0.65 [merge] skew=48.36: p=1 ratio=2.75 (model 2.85; id/degree=1.53); end-to-end p=4 ratio=2.64 [orient id 0.0393s relabel 0.1615s; count id 7.7595s relabel 2.7921s]
- rmat-a0.65 [gallop] skew=48.36: p=1 ratio=2.20 (model nan; id/degree=1.32); end-to-end p=4 ratio=2.08 [orient id 0.0393s relabel 0.1615s; count id 7.1713s relabel 3.3100s]
- rmat-a0.65 [hash] skew=48.36: p=1 ratio=1.57 (model 1.58; id/degree=0.97); end-to-end p=4 ratio=1.13 [orient id 0.0393s relabel 0.1615s; count id 0.9878s relabel 0.7434s]

## Schedules at p=4 (median time relative to dynamic,64)

- static,0: merge 2.477, bitmap 2.018
- static,1: merge 1.188, bitmap 1.243
- dynamic,1: merge 2.468, bitmap 3.156
- dynamic,16: merge 1.103, bitmap 1.156
- dynamic,64: merge 1.000, bitmap 1.000
- dynamic,256: merge 0.990, bitmap 0.968
- dynamic,1024: merge 1.108, bitmap 1.067
- dynamic,4096: merge 1.305, bitmap 1.188
- guided,1: merge 0.946, bitmap 0.934
- guided,64: merge 0.950, bitmap 0.924

Predicted vs measured imbalance (all points):
- as-Skitter degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- as-Skitter degree-relabel hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- as-Skitter degree-relabel hash dynamic,1024: measured 1.003 predicted 1.006; speedup bound 3.98
- as-Skitter degree-relabel hash guided,1: measured 1.001 predicted 1.000; speedup bound 4.00
- as-Skitter degree-relabel hash static,0: measured 2.379 predicted 3.007; speedup bound 1.33
- as-Skitter degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- as-Skitter degree-relabel merge dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- as-Skitter degree-relabel merge dynamic,1024: measured 1.010 predicted 1.007; speedup bound 3.97
- as-Skitter degree-relabel merge guided,1: measured 1.003 predicted 1.006; speedup bound 3.98
- as-Skitter degree-relabel merge static,0: measured 3.196 predicted 3.455; speedup bound 1.16
- as-Skitter id hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- as-Skitter id hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- as-Skitter id hash dynamic,1024: measured 1.000 predicted 1.000; speedup bound 4.00
- as-Skitter id hash guided,1: measured 3.421 predicted 3.517; speedup bound 1.14
- as-Skitter id hash static,0: measured 3.328 predicted 3.517; speedup bound 1.14
- as-Skitter id merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- as-Skitter id merge dynamic,64: measured 1.294 predicted 1.322; speedup bound 3.02
- as-Skitter id merge dynamic,1024: measured 1.824 predicted 1.863; speedup bound 2.15
- as-Skitter id merge guided,1: measured 3.905 predicted 3.916; speedup bound 1.02
- as-Skitter id merge static,0: measured 3.906 predicted 3.916; speedup bound 1.02
- ca-AstroPh degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- ca-AstroPh degree-relabel hash dynamic,64: measured 1.006 predicted 1.007; speedup bound 3.97
- ca-AstroPh degree-relabel hash dynamic,1024: measured 1.166 predicted 1.187; speedup bound 3.37
- ca-AstroPh degree-relabel hash guided,1: measured 1.000 predicted 1.001; speedup bound 4.00
- ca-AstroPh degree-relabel hash static,0: measured 2.197 predicted 2.590; speedup bound 1.54
- ca-AstroPh degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- ca-AstroPh degree-relabel merge dynamic,64: measured 1.007 predicted 1.009; speedup bound 3.96
- ca-AstroPh degree-relabel merge dynamic,1024: measured 1.275 predicted 1.259; speedup bound 3.18
- ca-AstroPh degree-relabel merge guided,1: measured 1.006 predicted 1.000; speedup bound 4.00
- ca-AstroPh degree-relabel merge static,0: measured 2.970 predicted 2.920; speedup bound 1.37
- ca-CondMat degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- ca-CondMat degree-relabel hash dynamic,64: measured 1.008 predicted 1.006; speedup bound 3.98
- ca-CondMat degree-relabel hash dynamic,1024: measured 1.073 predicted 1.107; speedup bound 3.61
- ca-CondMat degree-relabel hash guided,1: measured 1.001 predicted 1.001; speedup bound 4.00
- ca-CondMat degree-relabel hash static,0: measured 1.860 predicted 2.050; speedup bound 1.95
- ca-CondMat degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- ca-CondMat degree-relabel merge dynamic,64: measured 1.007 predicted 1.006; speedup bound 3.98
- ca-CondMat degree-relabel merge dynamic,1024: measured 1.143 predicted 1.161; speedup bound 3.45
- ca-CondMat degree-relabel merge guided,1: measured 1.001 predicted 1.008; speedup bound 3.97
- ca-CondMat degree-relabel merge static,0: measured 2.453 predicted 2.463; speedup bound 1.62
- ca-HepTh degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- ca-HepTh degree-relabel hash dynamic,64: measured 1.037 predicted 1.103; speedup bound 3.63
- ca-HepTh degree-relabel hash dynamic,1024: measured 1.307 predicted 1.205; speedup bound 3.32
- ca-HepTh degree-relabel hash guided,1: measured 1.008 predicted 1.106; speedup bound 3.62
- ca-HepTh degree-relabel hash static,0: measured 1.983 predicted 2.083; speedup bound 1.92
- ca-HepTh degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- ca-HepTh degree-relabel merge dynamic,64: measured 1.041 predicted 1.157; speedup bound 3.46
- ca-HepTh degree-relabel merge dynamic,1024: measured 1.232 predicted 1.333; speedup bound 3.00
- ca-HepTh degree-relabel merge guided,1: measured 1.024 predicted 1.133; speedup bound 3.53
- ca-HepTh degree-relabel merge static,0: measured 2.469 predicted 2.504; speedup bound 1.60
- com-DBLP degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- com-DBLP degree-relabel hash dynamic,64: measured 1.003 predicted 1.030; speedup bound 3.88
- com-DBLP degree-relabel hash dynamic,1024: measured 1.022 predicted 1.154; speedup bound 3.47
- com-DBLP degree-relabel hash guided,1: measured 1.003 predicted 1.019; speedup bound 3.92
- com-DBLP degree-relabel hash static,0: measured 1.726 predicted 2.296; speedup bound 1.74
- com-DBLP degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- com-DBLP degree-relabel merge dynamic,64: measured 1.016 predicted 1.048; speedup bound 3.82
- com-DBLP degree-relabel merge dynamic,1024: measured 1.078 predicted 1.240; speedup bound 3.23
- com-DBLP degree-relabel merge guided,1: measured 1.013 predicted 1.029; speedup bound 3.89
- com-DBLP degree-relabel merge static,0: measured 2.355 predicted 2.783; speedup bound 1.44
- com-LiveJournal degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- com-LiveJournal degree-relabel hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- com-LiveJournal degree-relabel hash dynamic,1024: measured 1.001 predicted 1.005; speedup bound 3.98
- com-LiveJournal degree-relabel hash guided,1: measured 1.001 predicted 1.036; speedup bound 3.86
- com-LiveJournal degree-relabel hash static,0: measured 2.415 predicted 3.121; speedup bound 1.28
- com-LiveJournal degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- com-LiveJournal degree-relabel merge dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- com-LiveJournal degree-relabel merge dynamic,1024: measured 1.002 predicted 1.002; speedup bound 3.99
- com-LiveJournal degree-relabel merge guided,1: measured 1.012 predicted 1.019; speedup bound 3.92
- com-LiveJournal degree-relabel merge static,0: measured 3.051 predicted 3.467; speedup bound 1.15
- com-Youtube degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- com-Youtube degree-relabel hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- com-Youtube degree-relabel hash dynamic,1024: measured 1.008 predicted 1.014; speedup bound 3.95
- com-Youtube degree-relabel hash guided,1: measured 1.001 predicted 1.005; speedup bound 3.98
- com-Youtube degree-relabel hash static,0: measured 3.145 predicted 3.510; speedup bound 1.14
- com-Youtube degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- com-Youtube degree-relabel merge dynamic,64: measured 1.000 predicted 1.001; speedup bound 4.00
- com-Youtube degree-relabel merge dynamic,1024: measured 1.023 predicted 1.022; speedup bound 3.91
- com-Youtube degree-relabel merge guided,1: measured 1.005 predicted 1.003; speedup bound 3.99
- com-Youtube degree-relabel merge static,0: measured 3.695 predicted 3.804; speedup bound 1.05
- com-Youtube id hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- com-Youtube id hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- com-Youtube id hash dynamic,1024: measured 1.000 predicted 1.000; speedup bound 4.00
- com-Youtube id hash guided,1: measured 3.591 predicted 3.607; speedup bound 1.11
- com-Youtube id hash static,0: measured 3.530 predicted 3.607; speedup bound 1.11
- com-Youtube id merge dynamic,1: measured 1.417 predicted 1.533; speedup bound 2.61
- com-Youtube id merge dynamic,64: measured 1.449 predicted 1.527; speedup bound 2.62
- com-Youtube id merge dynamic,1024: measured 1.526 predicted 1.586; speedup bound 2.52
- com-Youtube id merge guided,1: measured 3.892 predicted 3.894; speedup bound 1.03
- com-Youtube id merge static,0: measured 3.892 predicted 3.894; speedup bound 1.03
- ego-Facebook degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- ego-Facebook degree-relabel hash dynamic,64: measured 1.044 predicted 1.062; speedup bound 3.76
- ego-Facebook degree-relabel hash dynamic,1024: measured 2.352 predicted 2.637; speedup bound 1.52
- ego-Facebook degree-relabel hash guided,1: measured 1.053 predicted 1.051; speedup bound 3.80
- ego-Facebook degree-relabel hash static,0: measured 2.014 predicted 2.687; speedup bound 1.49
- ego-Facebook degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- ego-Facebook degree-relabel merge dynamic,64: measured 1.053 predicted 1.061; speedup bound 3.77
- ego-Facebook degree-relabel merge dynamic,1024: measured 2.554 predicted 2.650; speedup bound 1.51
- ego-Facebook degree-relabel merge guided,1: measured 1.053 predicted 1.055; speedup bound 3.79
- ego-Facebook degree-relabel merge static,0: measured 2.499 predicted 2.702; speedup bound 1.48
- ego-Facebook id hash dynamic,1: measured 1.001 predicted 1.000; speedup bound 4.00
- ego-Facebook id hash dynamic,64: measured 1.003 predicted 1.001; speedup bound 4.00
- ego-Facebook id hash dynamic,1024: measured 1.657 predicted 1.737; speedup bound 2.30
- ego-Facebook id hash guided,1: measured 1.261 predicted 1.743; speedup bound 2.30
- ego-Facebook id hash static,0: measured 1.834 predicted 1.643; speedup bound 2.43
- ego-Facebook id merge dynamic,1: measured 1.031 predicted 1.060; speedup bound 3.77
- ego-Facebook id merge dynamic,64: measured 1.040 predicted 1.065; speedup bound 3.76
- ego-Facebook id merge dynamic,1024: measured 1.752 predicted 1.746; speedup bound 2.29
- ego-Facebook id merge guided,1: measured 1.414 predicted 1.517; speedup bound 2.64
- ego-Facebook id merge static,0: measured 1.562 predicted 1.631; speedup bound 2.45
- roadNet-CA degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- roadNet-CA degree-relabel hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- roadNet-CA degree-relabel hash dynamic,1024: measured 1.000 predicted 1.000; speedup bound 4.00
- roadNet-CA degree-relabel hash guided,1: measured 1.057 predicted 1.030; speedup bound 3.89
- roadNet-CA degree-relabel hash static,0: measured 1.424 predicted 1.343; speedup bound 2.98
- roadNet-CA degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- roadNet-CA degree-relabel merge dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- roadNet-CA degree-relabel merge dynamic,1024: measured 1.000 predicted 1.000; speedup bound 4.00
- roadNet-CA degree-relabel merge guided,1: measured 1.077 predicted 1.000; speedup bound 4.00
- roadNet-CA degree-relabel merge static,0: measured 1.421 predicted 1.217; speedup bound 3.29
- web-Google degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google degree-relabel hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google degree-relabel hash dynamic,1024: measured 1.000 predicted 1.001; speedup bound 4.00
- web-Google degree-relabel hash guided,1: measured 1.002 predicted 1.002; speedup bound 3.99
- web-Google degree-relabel hash static,0: measured 1.718 predicted 2.237; speedup bound 1.79
- web-Google degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google degree-relabel merge dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google degree-relabel merge dynamic,1024: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google degree-relabel merge guided,1: measured 1.005 predicted 1.000; speedup bound 4.00
- web-Google degree-relabel merge static,0: measured 2.050 predicted 2.512; speedup bound 1.59
- web-Google id hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google id hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google id hash dynamic,1024: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google id hash guided,1: measured 2.213 predicted 2.200; speedup bound 1.82
- web-Google id hash static,0: measured 2.181 predicted 2.200; speedup bound 1.82
- web-Google id merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google id merge dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google id merge dynamic,1024: measured 1.000 predicted 1.000; speedup bound 4.00
- web-Google id merge guided,1: measured 2.432 predicted 2.396; speedup bound 1.67
- web-Google id merge static,0: measured 2.457 predicted 2.396; speedup bound 1.67
- wiki-Talk degree-relabel hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- wiki-Talk degree-relabel hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- wiki-Talk degree-relabel hash dynamic,1024: measured 1.034 predicted 1.049; speedup bound 3.81
- wiki-Talk degree-relabel hash guided,1: measured 1.002 predicted 1.003; speedup bound 3.99
- wiki-Talk degree-relabel hash static,0: measured 3.807 predicted 3.885; speedup bound 1.03
- wiki-Talk degree-relabel merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- wiki-Talk degree-relabel merge dynamic,64: measured 1.002 predicted 1.001; speedup bound 4.00
- wiki-Talk degree-relabel merge dynamic,1024: measured 1.118 predicted 1.078; speedup bound 3.71
- wiki-Talk degree-relabel merge guided,1: measured 1.009 predicted 1.000; speedup bound 4.00
- wiki-Talk degree-relabel merge static,0: measured 3.942 predicted 3.928; speedup bound 1.02
- wiki-Talk id hash dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- wiki-Talk id hash dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- wiki-Talk id hash dynamic,1024: measured 1.048 predicted 1.227; speedup bound 3.26
- wiki-Talk id hash guided,1: measured 3.960 predicted 3.986; speedup bound 1.00
- wiki-Talk id hash static,0: measured 3.967 predicted 3.986; speedup bound 1.00
- wiki-Talk id merge dynamic,1: measured 1.000 predicted 1.000; speedup bound 4.00
- wiki-Talk id merge dynamic,64: measured 1.000 predicted 1.000; speedup bound 4.00
- wiki-Talk id merge dynamic,1024: measured 1.165 predicted 1.172; speedup bound 3.41
- wiki-Talk id merge guided,1: measured 3.997 predicted 3.995; speedup bound 1.00
- wiki-Talk id merge static,0: measured 3.997 predicted 3.995; speedup bound 1.00

median |log(measured/predicted)| = 0.003; 90th pct = 0.110; n = 160
for predicted imbalance > 1.2 (n=56): median relative error 0.044, max 0.276

Regret (time / best schedule of the same graph, orientation, kernel) at p=4:
- static,0: geomean 2.575, max 4.15 (wiki-Talk id hash), within 10% of best in 0/32
- static,1: geomean 1.288, max 2.12 (roadNet-CA degree-relabel merge), within 10% of best in 0/32
- dynamic,1: geomean 2.378, max 23.68 (roadNet-CA degree-relabel merge), within 10% of best in 4/32
- dynamic,16: geomean 1.171, max 2.43 (roadNet-CA degree-relabel merge), within 10% of best in 14/32
- dynamic,64: geomean 1.072, max 1.33 (roadNet-CA degree-relabel merge), within 10% of best in 27/32
- dynamic,256: geomean 1.056, max 1.32 (as-Skitter id merge), within 10% of best in 27/32
- dynamic,1024: geomean 1.183, max 2.77 (ego-Facebook degree-relabel merge), within 10% of best in 20/32
- dynamic,4096: geomean 1.503, max 3.80 (ego-Facebook degree-relabel merge), within 10% of best in 15/32
- guided,1: geomean 1.381, max 4.06 (wiki-Talk id merge), within 10% of best in 22/32
- guided,64: geomean 1.381, max 4.18 (wiki-Talk id hash), within 10% of best in 22/32

Aggregate busy time p*mean(busy)/T(1) at p=4 (degree-relabel):
- ca-HepTh: hash dynamic,64: 1.17; hash dynamic,4096: 0.98; hash guided,1: 1.11; hash static,0: 1.13; merge dynamic,64: 1.10; merge dynamic,4096: 1.17; merge guided,1: 1.05; merge static,0: 1.06
- ca-CondMat: hash dynamic,64: 1.02; hash dynamic,4096: 0.98; hash guided,1: 1.00; hash static,0: 1.00; merge dynamic,64: 0.96; merge dynamic,4096: 0.92; merge guided,1: 0.91; merge static,0: 0.92
- ca-AstroPh: hash dynamic,64: 1.06; hash dynamic,4096: 1.00; hash guided,1: 1.01; hash static,0: 1.05; merge dynamic,64: 1.01; merge dynamic,4096: 0.98; merge guided,1: 1.00; merge static,0: 0.99
- ego-Facebook: hash dynamic,64: 1.13; hash dynamic,4096: 1.00; hash guided,1: 1.16; hash static,0: 1.13; merge dynamic,64: 1.05; merge dynamic,4096: 1.01; merge guided,1: 1.09; merge static,0: 1.08
- com-DBLP: hash dynamic,64: 1.12; hash dynamic,4096: 1.04; hash guided,1: 1.02; hash static,0: 1.03; merge dynamic,64: 1.03; merge dynamic,4096: 0.98; merge guided,1: 0.96; merge static,0: 0.94
- roadNet-CA: hash dynamic,64: 1.17; hash dynamic,4096: 0.91; hash guided,1: 0.85; hash static,0: 0.83; merge dynamic,64: 1.07; merge dynamic,4096: 0.81; merge guided,1: 0.76; merge static,0: 0.76
- web-Google: hash dynamic,64: 1.04; hash dynamic,4096: 0.92; hash guided,1: 0.92; hash static,0: 0.90; merge dynamic,64: 1.07; merge dynamic,4096: 1.01; merge guided,1: 0.99; merge static,0: 1.04
- com-Youtube: hash dynamic,64: 0.93; hash dynamic,4096: 0.88; hash guided,1: 0.89; hash static,0: 0.96; merge dynamic,64: 1.03; merge dynamic,4096: 0.98; merge guided,1: 0.99; merge static,0: 1.00
- wiki-Talk: hash dynamic,64: 1.05; hash dynamic,4096: 0.95; hash guided,1: 0.96; hash static,0: 0.99; merge dynamic,64: 1.03; merge dynamic,4096: 1.00; merge guided,1: 0.99; merge static,0: 1.00
- as-Skitter: hash dynamic,64: 1.07; hash dynamic,4096: 1.04; hash guided,1: 1.02; hash static,0: 1.07; merge dynamic,64: 1.05; merge dynamic,4096: 1.01; merge guided,1: 1.00; merge static,0: 1.04
- com-LiveJournal: hash dynamic,64: 0.88; hash dynamic,4096: 0.89; hash guided,1: 0.88; hash static,0: 0.96; merge dynamic,64: 0.94; merge dynamic,4096: 0.89; merge guided,1: 0.91; merge static,0: 1.01

## Ablations at p_max (time relative to main variant; geomean [min, max], worst graph)

- degree-relabel + merge: 1.93 [0.90, 5.50] worst Facebook (n=12)
- degree-relabel + gallop: 2.10 [0.89, 5.77] worst Facebook (n=10)
- degree + bitmap: 1.13 [0.91, 1.48] worst web-Google (n=12)
- id + bitmap: 1.31 [0.89, 2.65] worst web-Google (n=12)
- degree + merge (vs relabel + merge): 1.69 [1.24, 2.62] worst web-Google (n=12)
- id + merge (vs relabel + merge): 3.36 [1.01, 27.03] worst Skitter (n=12)
- edge tasks (relabel + merge): 1.04 [0.94, 1.17] worst HepTh (n=11)
- edge tasks (id + merge, vs vertex tasks): 0.93 [0.70, 1.07] worst HepTh (n=10)
- atomic counter (merge): 2.63 [1.11, 6.14] worst HepTh (n=11)
- shared-array counter (merge): 1.19 [1.01, 1.63] worst DBLP (n=11)
- atomic counter (bitmap): 5.00 [1.36, 12.09] worst Facebook (n=11)
- shared-array counter (bitmap): 1.57 [1.12, 3.03] worst Facebook (n=11)
- static,0 (merge): 2.48 [1.01, 3.81] worst wiki-Talk (n=11)
- dynamic,1 (merge): 2.47 [1.02, 17.79] worst roadNet-CA (n=11)
- guided,1 (merge): 0.95 [0.76, 1.05] worst Facebook (n=11)
- static,0 (bitmap): 2.02 [1.03, 3.57] worst wiki-Talk (n=11)
- dynamic,1 (bitmap): 3.16 [1.27, 14.83] worst roadNet-CA (n=11)
- guided,1 (bitmap): 0.93 [0.77, 1.03] worst Facebook (n=11)
- OMP_PROC_BIND=spread (merge): 1.01 [1.01, 1.02] worst LiveJournal (n=2)
- OMP_PROC_BIND=false (merge): 0.97 [0.94, 1.01] worst Skitter (n=2)
- OMP_PROC_BIND=spread (bitmap): 0.94 [0.90, 0.99] worst Skitter (n=2)
- OMP_PROC_BIND=false (bitmap): 0.98 [0.89, 1.07] worst Skitter (n=2)

## Kernel rates (ns per modelled step x threads; list bytes read per second)

- hash degree p=1: ns/unit median 2.59 [0.66, 5.32]; list read rate median 1.56 GB/s, max 6.02 GB/s (ego-Facebook)
- hash degree p=4: ns/unit median 2.60 [0.71, 5.54]; list read rate median 6.17 GB/s, max 22.56 GB/s (ego-Facebook)
- hash degree-relabel p=1: ns/unit median 2.13 [0.62, 3.58]; list read rate median 1.89 GB/s, max 6.44 GB/s (ego-Facebook)
- hash degree-relabel p=4: ns/unit median 2.38 [0.67, 4.57]; list read rate median 6.83 GB/s, max 23.98 GB/s (ego-Facebook)
- hash id p=1: ns/unit median 1.61 [0.66, 3.31]; list read rate median 2.57 GB/s, max 6.07 GB/s (ego-Facebook)
- hash id p=4: ns/unit median 1.59 [0.65, 5.15]; list read rate median 10.78 GB/s, max 24.56 GB/s (wiki-Talk)
- merge degree p=1: ns/unit median 5.17 [2.89, 13.28]; list read rate median 0.78 GB/s, max 1.38 GB/s (wiki-Talk)
- merge degree p=4: ns/unit median 5.27 [3.03, 11.11]; list read rate median 3.03 GB/s, max 5.27 GB/s (wiki-Talk)
- merge degree-relabel p=1: ns/unit median 4.41 [2.40, 7.63]; list read rate median 0.91 GB/s, max 1.66 GB/s (wiki-Talk)
- merge degree-relabel p=4: ns/unit median 4.66 [2.46, 11.08]; list read rate median 3.43 GB/s, max 6.50 GB/s (wiki-Talk)
- merge id p=1: ns/unit median 3.65 [2.40, 7.42]; list read rate median 1.10 GB/s, max 1.67 GB/s (as-Skitter)
- merge id p=4: ns/unit median 3.83 [2.55, 9.79]; list read rate median 4.19 GB/s, max 6.27 GB/s (wiki-Talk)

  - as-Skitter hash p=1: 1.61 ns/unit, 2.48 GB/s
  - as-Skitter hash p=4: 1.75 ns/unit, 9.16 GB/s
  - ca-AstroPh hash p=1: 0.92 ns/unit, 4.35 GB/s
  - ca-AstroPh hash p=4: 1.11 ns/unit, 14.46 GB/s
  - ca-CondMat hash p=1: 1.98 ns/unit, 2.02 GB/s
  - ca-CondMat hash p=4: 2.09 ns/unit, 7.67 GB/s
  - ca-HepTh hash p=1: 2.29 ns/unit, 1.75 GB/s
  - ca-HepTh hash p=4: 2.67 ns/unit, 5.99 GB/s
  - com-DBLP hash p=1: 2.34 ns/unit, 1.71 GB/s
  - com-DBLP hash p=4: 2.75 ns/unit, 5.82 GB/s
  - com-LiveJournal hash p=1: 3.30 ns/unit, 1.21 GB/s
  - com-LiveJournal hash p=4: 3.05 ns/unit, 5.25 GB/s
  - com-Orkut hash p=1: 3.58 ns/unit, 1.12 GB/s
  - com-Orkut hash p=4: 3.04 ns/unit, 5.27 GB/s
  - com-Youtube hash p=1: 1.80 ns/unit, 2.22 GB/s
  - com-Youtube hash p=4: 1.92 ns/unit, 8.32 GB/s
  - ego-Facebook hash p=1: 0.62 ns/unit, 6.44 GB/s
  - ego-Facebook hash p=4: 0.67 ns/unit, 23.98 GB/s
  - roadNet-CA hash p=1: 3.13 ns/unit, 1.28 GB/s
  - roadNet-CA hash p=4: 4.57 ns/unit, 3.50 GB/s
  - web-Google hash p=1: 3.24 ns/unit, 1.24 GB/s
  - web-Google hash p=4: 3.34 ns/unit, 4.79 GB/s
  - wiki-Talk hash p=1: 0.72 ns/unit, 5.58 GB/s
  - wiki-Talk hash p=4: 0.80 ns/unit, 20.12 GB/s
  - as-Skitter merge p=1: 4.31 ns/unit, 0.93 GB/s
  - as-Skitter merge p=4: 4.56 ns/unit, 3.51 GB/s
  - ca-AstroPh merge p=1: 3.88 ns/unit, 1.03 GB/s
  - ca-AstroPh merge p=4: 4.20 ns/unit, 3.81 GB/s
  - ca-CondMat merge p=1: 4.51 ns/unit, 0.89 GB/s
  - ca-CondMat merge p=4: 4.77 ns/unit, 3.36 GB/s
  - ca-HepTh merge p=1: 4.07 ns/unit, 0.98 GB/s
  - ca-HepTh merge p=4: 4.55 ns/unit, 3.52 GB/s
  - com-DBLP merge p=1: 5.00 ns/unit, 0.80 GB/s
  - com-DBLP merge p=4: 5.32 ns/unit, 3.01 GB/s
  - com-LiveJournal merge p=1: 7.32 ns/unit, 0.55 GB/s
  - com-LiveJournal merge p=4: 6.56 ns/unit, 2.44 GB/s
  - com-Orkut merge p=1: 6.30 ns/unit, 0.63 GB/s
  - com-Orkut merge p=4: 6.14 ns/unit, 2.61 GB/s
  - com-Youtube merge p=1: 4.30 ns/unit, 0.93 GB/s
  - com-Youtube merge p=4: 4.55 ns/unit, 3.51 GB/s
  - ego-Facebook merge p=1: 3.29 ns/unit, 1.21 GB/s
  - ego-Facebook merge p=4: 3.51 ns/unit, 4.55 GB/s
  - roadNet-CA merge p=1: 7.63 ns/unit, 0.52 GB/s
  - roadNet-CA merge p=4: 11.08 ns/unit, 1.44 GB/s
  - web-Google merge p=1: 5.20 ns/unit, 0.77 GB/s
  - web-Google merge p=4: 5.51 ns/unit, 2.90 GB/s
  - wiki-Talk merge p=1: 2.40 ns/unit, 1.66 GB/s
  - wiki-Talk merge p=4: 2.46 ns/unit, 6.50 GB/s

## Microbenchmarks (local-4c)

kind,threads,value,unit
triad_bandwidth,1,14.273,GB/s
triad_bandwidth,2,25.299,GB/s
triad_bandwidth,3,38.346,GB/s
triad_bandwidth,4,46.288,GB/s
merge_ns_per_iter,1,1.3706,ns
merge_ns_per_iter,2,1.3777,ns
merge_ns_per_iter,3,1.4662,ns
merge_ns_per_iter,4,1.4854,ns
bitmap_ns_per_probe,1,0.2845,ns
bitmap_ns_per_probe,2,0.3325,ns
bitmap_ns_per_probe,3,0.4919,ns
bitmap_ns_per_probe,4,0.4522,ns

