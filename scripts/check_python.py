#!/usr/bin/env python3
"""Independent triangle count in pure Python (no shared code with the C++).

Reads a SNAP edge list (optionally .gz), builds a simple undirected graph with
Python sets, orients every edge from the lower to the higher (degree, id) and
counts |N+(u) & N+(v)| with set intersections. Intended for the small graphs.

    python3 scripts/check_python.py data/gz/ca-HepTh.txt.gz [expected]
"""
import gzip
import sys
import time


def read_edges(path):
    opener = gzip.open if path.endswith(".gz") else open
    adj = {}
    with opener(path, "rt") as f:
        for line in f:
            if not line or line[0] in "#%":
                continue
            parts = line.split()
            if len(parts) < 2:
                continue
            u, v = int(parts[0]), int(parts[1])
            if u == v:
                continue
            adj.setdefault(u, set()).add(v)
            adj.setdefault(v, set()).add(u)
    return adj


def count(adj):
    rank = {u: (len(n), u) for u, n in adj.items()}
    out = {u: {v for v in n if rank[v] > rank[u]} for u, n in adj.items()}
    return sum(len(out[u] & out[v]) for u in out for v in out[u])


def main():
    path = sys.argv[1]
    t0 = time.time()
    adj = read_edges(path)
    m = sum(len(n) for n in adj.values()) // 2
    t = count(adj)
    print(f"{path}: n={len(adj)} m={m} triangles={t} ({time.time() - t0:.1f} s)")
    if len(sys.argv) > 2 and int(sys.argv[2]) != t:
        print("MISMATCH", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
