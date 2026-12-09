// model.cpp - work model and schedule simulator.
#include "model.hpp"

#include <algorithm>
#include <functional>
#include <queue>
#include <stdexcept>

namespace tc {

namespace {

// Same control flow as isect_merge() in count.cpp, but returns the number of
// loop iterations instead of the intersection size.
inline uint64_t merge_iterations(const vid_t* a, const vid_t* ae, const vid_t* b, const vid_t* be, bool* entered) {
  *entered = false;
  if (a == ae || b == be || ae[-1] < *b || be[-1] < *a) return 0;
  *entered = true;
  uint64_t it = 0;
  while (a < ae && b < be) {
    const vid_t x = *a, y = *b;
    a += (x <= y);
    b += (x >= y);
    ++it;
  }
  return it;
}

}  // namespace

MergeWork merge_work(const CSR& dag, bool suffix) {
  MergeWork w;
  const int64_t n = dag.n;
  w.cost.assign(static_cast<size_t>(n), 1);
  const eid_t* off = dag.off.data();
  const vid_t* adj = dag.adj.data();
  uint64_t iters = 0, calls = 0, emax = 0;
#pragma omp parallel for schedule(dynamic, 64) reduction(+ : iters, calls) reduction(max : emax)
  for (int64_t u = 0; u < n; ++u) {
    const vid_t* a = adj + off[u];
    const vid_t* ae = adj + off[u + 1];
    if (ae - a < 2) continue;
    uint64_t c = 1;
    for (const vid_t* p = a; p < ae; ++p) {
      const vid_t v = *p;
      const vid_t* s = suffix ? p + 1 : a;
      if (s == ae) break;
      bool entered = false;
      const uint64_t it = merge_iterations(s, ae, adj + off[v], adj + off[v + 1], &entered);
      c += 1 + it;
      iters += it;
      calls += entered;
      emax = std::max(emax, 1 + it);
    }
    w.cost[u] = c;
  }
  w.iterations = iters;
  w.intersections = calls;
  w.edge_task_max = emax;
  return w;
}

std::vector<uint64_t> hash_work(const CSR& dag) {
  const int64_t n = dag.n;
  std::vector<uint64_t> cost(static_cast<size_t>(n), 1);
#pragma omp parallel for schedule(dynamic, 1024)
  for (int64_t u = 0; u < n; ++u) {
    const uint64_t du = dag.degree(static_cast<vid_t>(u));
    if (du < 2) continue;
    uint64_t c = 1 + 2 * du;
    for (const vid_t* p = dag.begin(static_cast<vid_t>(u)); p < dag.end(static_cast<vid_t>(u)); ++p)
      c += 1 + dag.degree(*p);
    cost[u] = c;
  }
  return cost;
}

uint64_t merge_work_bound(const CSR& dag, bool suffix) {
  uint64_t total = 0;
#pragma omp parallel for schedule(dynamic, 1024) reduction(+ : total)
  for (int64_t u = 0; u < static_cast<int64_t>(dag.n); ++u) {
    const uint64_t du = dag.degree(static_cast<vid_t>(u));
    uint64_t i = 0;
    for (const vid_t* p = dag.begin(static_cast<vid_t>(u)); p < dag.end(static_cast<vid_t>(u)); ++p, ++i)
      total += (suffix ? du - i - 1 : du) + dag.degree(*p);
  }
  return total;
}

SchedulePrediction simulate_schedule(const std::vector<uint64_t>& cost, omp_sched_t kind, int chunk, int p) {
  if (p < 1) throw std::invalid_argument("p must be >= 1");
  const uint64_t n = cost.size();
  std::vector<uint64_t> prefix(n + 1, 0);
  for (uint64_t i = 0; i < n; ++i) prefix[i + 1] = prefix[i] + cost[i];
  const uint64_t total = prefix[n];
  std::vector<double> finish(static_cast<size_t>(p), 0.0);
  const int base_kind = static_cast<int>(kind) & ~static_cast<int>(omp_sched_monotonic);
  if (base_kind == omp_sched_static) {
    if (chunk <= 0) {
      const uint64_t q = n / p, r = n % p;
      uint64_t begin = 0;
      for (int t = 0; t < p; ++t) {
        const uint64_t len = q + (static_cast<uint64_t>(t) < r ? 1 : 0);
        finish[t] = static_cast<double>(prefix[begin + len] - prefix[begin]);
        begin += len;
      }
    } else {
      uint64_t k = 0;
      for (uint64_t begin = 0; begin < n; begin += chunk, ++k) {
        const uint64_t end = std::min<uint64_t>(n, begin + chunk);
        finish[k % p] += static_cast<double>(prefix[end] - prefix[begin]);
      }
    }
  } else {  // dynamic / guided: greedy, earliest-idle thread takes the next chunk
    const uint64_t c = static_cast<uint64_t>(std::max(1, chunk));
    using Item = std::pair<double, int>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> idle;
    for (int t = 0; t < p; ++t) idle.push({0.0, t});
    uint64_t begin = 0;
    while (begin < n) {
      uint64_t len = c;
      if (base_kind == omp_sched_guided) len = std::max<uint64_t>(c, (n - begin + p - 1) / p);
      const uint64_t end = std::min<uint64_t>(n, begin + len);
      Item it = idle.top();
      idle.pop();
      it.first += static_cast<double>(prefix[end] - prefix[begin]);
      finish[it.second] = it.first;
      idle.push(it);
      begin = end;
    }
  }
  SchedulePrediction s;
  double mx = 0, sum = 0;
  for (double f : finish) { mx = std::max(mx, f); sum += f; }
  s.makespan = mx;
  s.imbalance = sum > 0 ? mx / (sum / p) : 1.0;
  s.speedup = mx > 0 ? static_cast<double>(total) / mx : 1.0;
  return s;
}

}  // namespace tc
