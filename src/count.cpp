// count.cpp - triangle counting kernels.
//
// Every kernel counts each triangle exactly once: a triangle {u,v,w} with
// rank(u) < rank(v) < rank(w) is found only from the edge u -> v of G+, as
// the common out-neighbour w of u and v.
#include "count.hpp"

#include <omp.h>

#include <algorithm>
#include <stdexcept>

namespace tc {

const char* to_string(Kernel k) {
  switch (k) {
    case Kernel::Merge: return "merge";
    case Kernel::Gallop: return "gallop";
    case Kernel::Hash: return "hash";
  }
  return "?";
}
const char* to_string(Partition p) { return p == Partition::Vertex ? "vertex" : "edge"; }
const char* to_string(Sync s) {
  switch (s) {
    case Sync::Reduction: return "reduction";
    case Sync::Atomic: return "atomic";
    case Sync::SharedArray: return "shared-array";
  }
  return "?";
}
bool parse_kernel(const std::string& s, Kernel* k) {
  if (s == "merge") *k = Kernel::Merge;
  else if (s == "gallop" || s == "bsearch") *k = Kernel::Gallop;
  else if (s == "hash" || s == "bitmap") *k = Kernel::Hash;
  else return false;
  return true;
}
bool parse_partition(const std::string& s, Partition* p) {
  if (s == "vertex") *p = Partition::Vertex;
  else if (s == "edge") *p = Partition::Edge;
  else return false;
  return true;
}
bool parse_sync(const std::string& s, Sync* y) {
  if (s == "reduction") *y = Sync::Reduction;
  else if (s == "atomic") *y = Sync::Atomic;
  else if (s == "shared-array" || s == "array") *y = Sync::SharedArray;
  else return false;
  return true;
}

namespace {

// |A ∩ B| for sorted lists by a branch-free merge: both cursors advance on a
// match, otherwise only the cursor of the smaller element advances.
inline uint64_t isect_merge(const vid_t* a, const vid_t* ae, const vid_t* b, const vid_t* be) {
  if (a == ae || b == be || ae[-1] < *b || be[-1] < *a) return 0;
  uint64_t c = 0;
  while (a < ae && b < be) {
    const vid_t x = *a, y = *b;
    c += (x == y);
    a += (x <= y);
    b += (x >= y);
  }
  return c;
}

// |A ∩ B| by galloping: every element of the shorter list is located in the
// longer one with an exponential probe followed by a binary search.
inline uint64_t isect_gallop(const vid_t* a, const vid_t* ae, const vid_t* b, const vid_t* be) {
  if (ae - a > be - b) { std::swap(a, b); std::swap(ae, be); }
  if (a == ae || b == be || ae[-1] < *b || be[-1] < *a) return 0;
  const size_t nb = static_cast<size_t>(be - b);
  size_t lo = 0;
  uint64_t c = 0;
  for (; a < ae; ++a) {
    const vid_t x = *a;
    if (b[lo] < x) {
      size_t prev = lo, step = 1, cur = lo + 1;
      while (cur < nb && b[cur] < x) { prev = cur; step <<= 1; cur = prev + step; }
      if (cur > nb) cur = nb;
      lo = static_cast<size_t>(std::lower_bound(b + prev + 1, b + cur, x) - b);
      if (lo >= nb) break;
    }
    if (b[lo] == x) {
      ++c;
      if (++lo >= nb) break;
    }
  }
  return c;
}

template <Kernel K>
inline uint64_t isect(const vid_t* a, const vid_t* ae, const vid_t* b, const vid_t* be) {
  if constexpr (K == Kernel::Gallop) return isect_gallop(a, ae, b, be);
  else return isect_merge(a, ae, b, be);
}

// All triangles whose lowest-rank vertex is u. `acc` receives one partial
// count per out-edge (u,v), which lets the Sync variants differ only there.
template <Kernel K, bool Suffix, class Acc>
inline void vertex_task(const eid_t* off, const vid_t* adj, vid_t u, uint64_t* bits, Acc&& acc) {
  const vid_t* a = adj + off[u];
  const vid_t* ae = adj + off[u + 1];
  if (ae - a < 2) return;  // a triangle needs two out-neighbours of u
  if constexpr (K == Kernel::Hash) {
    for (const vid_t* p = a; p < ae; ++p) bits[*p >> 6] |= uint64_t(1) << (*p & 63);
    for (const vid_t* p = a; p < ae; ++p) {
      const vid_t v = *p;
      uint64_t c = 0;
      for (const vid_t* q = adj + off[v], *qe = adj + off[v + 1]; q < qe; ++q)
        c += (bits[*q >> 6] >> (*q & 63)) & 1;
      acc(c);
    }
    for (const vid_t* p = a; p < ae; ++p) bits[*p >> 6] = 0;
  } else {
    for (const vid_t* p = a; p < ae; ++p) {
      const vid_t v = *p;
      const vid_t* s = Suffix ? p + 1 : a;  // with id-ordered ranks w > v
      if (s == ae) break;
      acc(isect<K>(s, ae, adj + off[v], adj + off[v + 1]));
    }
  }
}

template <Kernel K, bool Suffix>
inline uint64_t edge_task(const eid_t* off, const vid_t* adj, const vid_t* esrc, eid_t e) {
  const vid_t u = esrc[e], v = adj[e];
  const vid_t* s = Suffix ? adj + e + 1 : adj + off[u];
  const vid_t* ae = adj + off[u + 1];
  return isect<K>(s, ae, adj + off[v], adj + off[v + 1]);
}

template <Kernel K, bool Suffix>
CountResult seq_impl(const CSR& g) {
  const vid_t n = g.n;
  const eid_t* off = g.off.data();
  const vid_t* adj = g.adj.data();
  CountResult r;
  const double t0 = omp_get_wtime();
  std::vector<uint64_t> bits;
  if constexpr (K == Kernel::Hash) bits.assign((static_cast<size_t>(n) + 63) / 64, 0);
  uint64_t total = 0;
  auto acc = [&total](uint64_t c) { total += c; };
  for (vid_t u = 0; u < n; ++u) vertex_task<K, Suffix>(off, adj, u, bits.data(), acc);
  r.seconds = omp_get_wtime() - t0;
  r.triangles = total;
  r.threads = 1;
  r.busy_max = r.busy_mean = r.busy_min = r.seconds;
  return r;
}

template <Kernel K, bool Suffix, Partition P, Sync S>
CountResult par_impl(const CSR& g, const vid_t* esrc) {
  const int64_t n = g.n;
  const int64_t m = static_cast<int64_t>(g.nnz());
  const eid_t* off = g.off.data();
  const vid_t* adj = g.adj.data();
  const int T = omp_get_max_threads();
  std::vector<double> finish(T, 0.0);
  std::vector<uint64_t> slots(T, 0);  // Sync::SharedArray: adjacent, unpadded
  uint64_t shared_count = 0;          // Sync::Atomic
  uint64_t total = 0;
  int used = 1;
  const double t0 = omp_get_wtime();
#pragma omp parallel reduction(+ : total)
  {
    const int tid = omp_get_thread_num();
#pragma omp single nowait
    used = omp_get_num_threads();
    std::vector<uint64_t> bits;
    if constexpr (K == Kernel::Hash) bits.assign((static_cast<size_t>(n) + 63) / 64, 0);
    uint64_t local = 0;
    volatile uint64_t* slot = slots.data() + tid;
    auto acc = [&](uint64_t c) {
      if constexpr (S == Sync::Reduction) {
        local += c;
      } else if constexpr (S == Sync::Atomic) {
        if (c) {
#pragma omp atomic update
          shared_count += c;
        }
      } else {
        if (c) *slot = *slot + c;
      }
    };
    if constexpr (P == Partition::Vertex) {
#pragma omp for schedule(runtime) nowait
      for (int64_t u = 0; u < n; ++u)
        vertex_task<K, Suffix>(off, adj, static_cast<vid_t>(u), bits.data(), acc);
    } else {
#pragma omp for schedule(runtime) nowait
      for (int64_t e = 0; e < m; ++e) acc(edge_task<K, Suffix>(off, adj, esrc, static_cast<eid_t>(e)));
    }
    finish[tid] = omp_get_wtime() - t0;  // this thread found no more work
    total += local;
  }
  CountResult r;
  r.seconds = omp_get_wtime() - t0;
  if constexpr (S == Sync::Atomic) total = shared_count;
  if constexpr (S == Sync::SharedArray) {
    total = 0;
    for (uint64_t x : slots) total += x;
  }
  r.triangles = total;
  r.threads = used;
  double mx = 0, sum = 0, mn = 1e300;
  for (int t = 0; t < used; ++t) {
    mx = std::max(mx, finish[t]);
    mn = std::min(mn, finish[t]);
    sum += finish[t];
  }
  r.busy_max = mx;
  r.busy_mean = sum / used;
  r.busy_min = mn;
  return r;
}

template <Kernel K, bool Suffix, Partition P>
CountResult dispatch_sync(const CSR& g, Sync s, const vid_t* esrc) {
  switch (s) {
    case Sync::Reduction: return par_impl<K, Suffix, P, Sync::Reduction>(g, esrc);
    case Sync::Atomic: return par_impl<K, Suffix, P, Sync::Atomic>(g, esrc);
    case Sync::SharedArray: return par_impl<K, Suffix, P, Sync::SharedArray>(g, esrc);
  }
  throw std::logic_error("bad sync");
}

template <Kernel K, bool Suffix>
CountResult dispatch_partition(const CSR& g, Partition p, Sync s, const vid_t* esrc) {
  if (p == Partition::Vertex) return dispatch_sync<K, Suffix, Partition::Vertex>(g, s, esrc);
  if constexpr (K == Kernel::Hash) {
    throw std::invalid_argument("the hash kernel needs vertex partitioning");
  } else {
    return dispatch_sync<K, Suffix, Partition::Edge>(g, s, esrc);
  }
}

template <Kernel K>
CountResult dispatch_suffix(const CSR& g, Partition p, Sync s, bool suffix, const vid_t* esrc) {
  return suffix ? dispatch_partition<K, true>(g, p, s, esrc) : dispatch_partition<K, false>(g, p, s, esrc);
}

}  // namespace

uint64_t count_reference(const CSR& g) {
  uint64_t t = 0;
  for (vid_t u = 0; u < g.n; ++u)
    for (const vid_t* p = g.begin(u); p < g.end(u); ++p) {
      const vid_t v = *p;
      if (v <= u) continue;
      for (const vid_t* q = g.begin(v); q < g.end(v); ++q) {
        const vid_t w = *q;
        if (w <= v) continue;
        if (std::binary_search(g.begin(u), g.end(u), w)) ++t;
      }
    }
  return t;
}

uint64_t count_bruteforce(const CSR& g) {
  const size_t n = g.n;
  if (n > 4000) throw std::invalid_argument("brute force is for tiny graphs only");
  std::vector<char> A(n * n, 0);
  for (vid_t u = 0; u < g.n; ++u)
    for (const vid_t* p = g.begin(u); p < g.end(u); ++p) A[u * n + *p] = 1;
  uint64_t t = 0;
  for (size_t i = 0; i < n; ++i)
    for (size_t j = i + 1; j < n; ++j)
      if (A[i * n + j])
        for (size_t k = j + 1; k < n; ++k) t += (A[j * n + k] && A[i * n + k]);
  return t;
}

CountResult count_sequential(const CSR& dag, Kernel k, bool suffix) {
  switch (k) {
    case Kernel::Merge: return suffix ? seq_impl<Kernel::Merge, true>(dag) : seq_impl<Kernel::Merge, false>(dag);
    case Kernel::Gallop: return suffix ? seq_impl<Kernel::Gallop, true>(dag) : seq_impl<Kernel::Gallop, false>(dag);
    case Kernel::Hash: return seq_impl<Kernel::Hash, false>(dag);
  }
  throw std::logic_error("bad kernel");
}

CountResult count_parallel(const CSR& dag, Kernel k, Partition p, Sync s, bool suffix,
                           const std::vector<vid_t>* esrc) {
  if (p == Partition::Edge && (!esrc || esrc->size() != dag.nnz()))
    throw std::invalid_argument("edge partitioning needs the edge-source array");
  const vid_t* es = esrc ? esrc->data() : nullptr;
  switch (k) {
    case Kernel::Merge: return dispatch_suffix<Kernel::Merge>(dag, p, s, suffix, es);
    case Kernel::Gallop: return dispatch_suffix<Kernel::Gallop>(dag, p, s, suffix, es);
    case Kernel::Hash: return dispatch_partition<Kernel::Hash, false>(dag, p, s, es);
  }
  throw std::logic_error("bad kernel");
}

}  // namespace tc
