// graph.hpp - edge-list input, simple undirected CSR, and DAG orientations.
//
// Pipeline:  edge list (SNAP text or R-MAT)  ->  EdgeList (compacted ids)
//            ->  CSR (symmetric, sorted, no self-loops / duplicates)
//            ->  oriented CSR "DAG" G+ (each undirected edge kept once).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace tc {

using vid_t = uint32_t;  // vertex id
using eid_t = uint64_t;  // edge offset

// Raw input after id compaction. Ids are mapped monotonically onto [0, n),
// so the relative order of the original SNAP ids is preserved.
struct EdgeList {
  std::vector<vid_t> src, dst;
  vid_t n = 0;               // number of distinct ids that appear
  uint64_t records = 0;      // edge records parsed
  uint64_t skipped = 0;      // comment / malformed lines
  uint64_t max_raw_id = 0;
};

// Compressed sparse row adjacency structure.
struct CSR {
  vid_t n = 0;
  std::vector<eid_t> off;  // size n + 1
  std::vector<vid_t> adj;  // size off[n]
  eid_t nnz() const { return off.empty() ? 0 : off.back(); }
  vid_t degree(vid_t u) const { return static_cast<vid_t>(off[u + 1] - off[u]); }
  const vid_t* begin(vid_t u) const { return adj.data() + off[u]; }
  const vid_t* end(vid_t u) const { return adj.data() + off[u + 1]; }
};

struct BuildInfo {
  uint64_t self_loops = 0;   // input records with u == v (dropped)
  uint64_t duplicates = 0;   // repeated undirected edges (dropped)
  uint64_t isolated = 0;     // vertices left with degree 0
};

// Parse a whitespace-separated edge list held in memory. Lines starting with
// '#' or '%' are comments; extra columns (weights, timestamps) are ignored.
EdgeList parse_edge_list(const char* buf, size_t len);

// Read an edge list from a file, or generate one when `path` has the form
//   rmat:scale=S,ef=E,a=A,b=B,c=C,seed=X[,permute=0|1]
EdgeList read_edge_list(const std::string& path);

// R-MAT generator (Chakrabarti et al. 2004). Edge i depends only on (seed, i),
// so the output is identical for any thread count.
EdgeList generate_rmat(int scale, int edge_factor, double a, double b, double c,
                       uint64_t seed, bool permute);

// Symmetrize, drop self-loops and duplicates, sort every adjacency list.
CSR build_undirected(const EdgeList& el, BuildInfo* info);

// Orientation (total order) used to turn G into the DAG G+:
//   ID             u -> v  iff  u < v                       (no extra work)
//   Degree         u -> v  iff  (deg u, u) < (deg v, v)     (ids unchanged)
//   DegreeRelabel  as Degree, then vertices are renumbered by that rank,
//                  so the order of G+ coincides with the id order again.
enum class Orient { ID, Degree, DegreeRelabel };
const char* to_string(Orient o);
bool parse_orient(const std::string& s, Orient* o);

// When the rank order equals the id order (ID, DegreeRelabel), every common
// out-neighbour w of an edge (u,v) satisfies w > v, so only the suffix of
// N+(u) after v needs to be intersected.
inline bool rank_is_id_order(Orient o) { return o != Orient::Degree; }

// Build G+ (out-lists sorted ascending). For DegreeRelabel the vertex ids of
// the result are ranks. `perm_out` (optional) receives old-id -> new-id.
CSR orient(const CSR& g, Orient o, std::vector<vid_t>* perm_out = nullptr);

// Source vertex of every edge of G+ (for edge-centric partitioning).
std::vector<vid_t> edge_sources(const CSR& dag);

// Structural checks used by the tests: sorted, no duplicates, no self-loops,
// symmetric (undirected) or acyclic-by-order (dag).
bool check_undirected(const CSR& g, std::string* why);
bool check_dag(const CSR& dag, const CSR& g, std::string* why);

struct DegreeStats {
  vid_t n = 0;
  uint64_t m = 0;          // undirected edges
  vid_t dmax = 0;
  double davg = 0;
  double dstd = 0;
  double d2_ratio = 0;     // <d^2> / <d>^2  (1 for regular graphs)
  uint64_t wedges = 0;     // sum_u C(d_u, 2)
};
DegreeStats degree_stats(const CSR& g);

}  // namespace tc
