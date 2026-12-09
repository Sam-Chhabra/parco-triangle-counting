// model.hpp - work model of the counting phase and a simulator of OpenMP
// loop schedules. Used to predict, before timing anything, how much work an
// orientation/kernel creates and how evenly a schedule spreads it.
#pragma once

#include <omp.h>

#include <string>
#include <vector>

#include "graph.hpp"

namespace tc {

// Exact cost of every vertex task of the merge kernel, measured by running an
// instrumented copy of the kernel: cost(u) = 1 + sum over its intersections of
// (1 + merge-loop iterations). Units: "element steps".
struct MergeWork {
  std::vector<uint64_t> cost;   // per vertex task
  uint64_t iterations = 0;      // merge-loop iterations in total
  uint64_t intersections = 0;   // calls that reached the merge loop
  uint64_t edge_task_max = 0;   // most expensive single intersection
};
MergeWork merge_work(const CSR& dag, bool suffix);

// Cost of every vertex task of the bitmap (hash) kernel (closed form):
// 1 + [d+(u) >= 2] * (2 d+(u) + sum_{v in N+(u)} (1 + d+(v))).
std::vector<uint64_t> hash_work(const CSR& dag);

// Upper bound used in the literature for merge work: sum over edges (u,v) of
// |A_uv| + d+(v), where A_uv is N+(u) or its suffix after v.
uint64_t merge_work_bound(const CSR& dag, bool suffix);

struct SchedulePrediction {
  double makespan = 0;    // in cost units
  double imbalance = 1;   // max / mean of per-thread finish times
  double speedup = 1;     // total work / makespan (upper bound, no overhead)
};

// Simulate `for (i = 0; i < n; ++i)` with per-iteration `cost` under an OpenMP
// schedule with p threads, following libgomp's chunking rules:
//   static (chunk 0)  one contiguous block per thread
//   static, c         chunks of c dealt round-robin
//   dynamic, c        chunks of c, in order, to the first idle thread
//   guided, c         chunk = max(c, ceil(remaining / p)), to the first idle thread
SchedulePrediction simulate_schedule(const std::vector<uint64_t>& cost, omp_sched_t kind, int chunk, int p);

}  // namespace tc
