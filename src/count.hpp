// count.hpp - triangle counting kernels (sequential and OpenMP).
#pragma once

#include <string>
#include <vector>

#include "graph.hpp"

namespace tc {

// How |N+(u) ∩ N+(v)| is computed.
//   Merge   two-pointer scan of both sorted lists, O(|A| + |B|)
//   Gallop  exponential + binary search of the shorter list's elements in the
//           longer one, O(|S| log(|L| / |S|))
//   Hash    mark N+(u) once in a per-thread bitmap, then probe every N+(v),
//           O(|N+(u)| + sum |N+(v)|); only with vertex partitioning
enum class Kernel { Merge, Gallop, Hash };

// Unit of work handed to OpenMP: one vertex u (all its out-edges) or one edge.
enum class Partition { Vertex, Edge };

// How partial counts are combined.
//   Reduction    private counter per thread + OpenMP reduction (no sharing)
//   Atomic       one shared counter, `omp atomic` after every intersection
//   SharedArray  per-thread slots packed in one array (false sharing)
enum class Sync { Reduction, Atomic, SharedArray };

const char* to_string(Kernel k);
const char* to_string(Partition p);
const char* to_string(Sync s);
bool parse_kernel(const std::string& s, Kernel* k);
bool parse_partition(const std::string& s, Partition* p);
bool parse_sync(const std::string& s, Sync* y);

struct CountResult {
  uint64_t triangles = 0;
  double seconds = 0;     // wall-clock time of the counting phase
  int threads = 1;
  double busy_max = 0;    // per-thread time until the thread ran out of work
  double busy_mean = 0;
  double busy_min = 0;
  double imbalance() const { return busy_mean > 0 ? busy_max / busy_mean : 1.0; }
};

// Independent reference used for validation: for every u < v < w with
// {u,v}, {v,w} in E, look up {u,w} by binary search in N(u).
uint64_t count_reference(const CSR& g);

// Adjacency-matrix brute force over all vertex triples (tests only).
uint64_t count_bruteforce(const CSR& g);

// Counting phase on G+ without any OpenMP construct (the T_seq baseline).
CountResult count_sequential(const CSR& dag, Kernel k, bool suffix);

// Counting phase on G+ with OpenMP. The work-sharing loop uses
// schedule(runtime): select the policy with omp_set_schedule()/OMP_SCHEDULE.
// `esrc` (edge sources) is required for Partition::Edge.
CountResult count_parallel(const CSR& dag, Kernel k, Partition p, Sync s, bool suffix,
                           const std::vector<vid_t>* esrc);

}  // namespace tc
