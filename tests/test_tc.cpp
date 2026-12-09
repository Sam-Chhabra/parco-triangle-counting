// test_tc.cpp - correctness tests.
//
// Every graph goes through the full pipeline (text parser -> CSR -> each
// orientation) and every counting variant (sequential; parallel with every
// kernel, partition, sync policy, several thread counts and schedules) must
// return the known triangle count. Known counts come from closed formulas
// (K_n, wheels, cycles, ...), hand-checked examples from the course slides,
// or an O(n^3) adjacency-matrix brute force (random graphs).
#include <omp.h>

#include <algorithm>
#include <cstdio>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "count.hpp"
#include "graph.hpp"

using namespace tc;

namespace {

int g_checks = 0, g_failures = 0;

void fail(const std::string& name, const std::string& what) {
  ++g_failures;
  std::printf("FAIL  %-34s %s\n", name.c_str(), what.c_str());
}

struct Sched { omp_sched_t kind; int chunk; };

// full = every thread count x schedule; otherwise a smaller sample.
bool check_graph(const std::string& name, const std::string& text, long long expected, bool full = true) {
  const int failures_before = g_failures;
  EdgeList el = parse_edge_list(text.data(), text.size());
  BuildInfo info;
  CSR g = build_undirected(el, &info);
  std::string why;
  if (!check_undirected(g, &why)) { fail(name, "CSR invalid: " + why); return false; }
  const uint64_t bf = count_bruteforce(g);
  const uint64_t ref = count_reference(g);
  const uint64_t exp = expected >= 0 ? static_cast<uint64_t>(expected) : bf;
  ++g_checks;
  if (bf != exp) fail(name, "brute force " + std::to_string(bf) + " != expected " + std::to_string(exp));
  ++g_checks;
  if (ref != exp) fail(name, "reference " + std::to_string(ref) + " != expected " + std::to_string(exp));

  const std::vector<int> threads = full ? std::vector<int>{1, 2, 3, 4, 7} : std::vector<int>{1, 4};
  const std::vector<Sched> scheds = full
      ? std::vector<Sched>{{omp_sched_static, 0}, {omp_sched_static, 1}, {omp_sched_dynamic, 1},
                           {omp_sched_dynamic, 64}, {omp_sched_guided, 1}}
      : std::vector<Sched>{{omp_sched_static, 0}, {omp_sched_dynamic, 1}};
  for (Orient o : {Orient::ID, Orient::Degree, Orient::DegreeRelabel}) {
    CSR d = orient(g, o);
    if (!check_dag(d, g, &why)) { fail(name, std::string("DAG invalid (") + to_string(o) + "): " + why); continue; }
    const bool suffix = rank_is_id_order(o);
    const std::vector<vid_t> es = edge_sources(d);
    for (Kernel k : {Kernel::Merge, Kernel::Gallop, Kernel::Hash}) {
      const uint64_t s = count_sequential(d, k, suffix).triangles;
      ++g_checks;
      if (s != exp)
        fail(name, std::string("seq ") + to_string(o) + "/" + to_string(k) + " = " + std::to_string(s));
      for (Partition p : {Partition::Vertex, Partition::Edge}) {
        if (k == Kernel::Hash && p == Partition::Edge) continue;
        for (Sync y : {Sync::Reduction, Sync::Atomic, Sync::SharedArray})
          for (int t : threads)
            for (const Sched& sc : scheds) {
              omp_set_num_threads(t);
              omp_set_schedule(sc.kind, sc.chunk);
              const uint64_t c = count_parallel(d, k, p, y, suffix, &es).triangles;
              ++g_checks;
              if (c != exp)
                fail(name, std::string("par ") + to_string(o) + "/" + to_string(k) + "/" + to_string(p) + "/" +
                               to_string(y) + " threads=" + std::to_string(t) + " -> " + std::to_string(c));
            }
      }
    }
  }
  const bool ok = g_failures == failures_before;
  std::printf("%s  %-34s n=%-5u m=%-6llu triangles=%llu\n", ok ? "ok  " : "FAIL", name.c_str(), g.n,
              (unsigned long long)(g.nnz() / 2), (unsigned long long)exp);
  return ok;
}

std::string edges_to_text(const std::vector<std::pair<long long, long long>>& e) {
  std::ostringstream os;
  for (auto& x : e) os << x.first << ' ' << x.second << '\n';
  return os.str();
}

std::string complete(int n) {
  std::vector<std::pair<long long, long long>> e;
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j) e.push_back({i, j});
  return edges_to_text(e);
}

std::string cycle(int k, int offset = 0) {
  std::vector<std::pair<long long, long long>> e;
  for (int i = 0; i < k; ++i) e.push_back({offset + i, offset + (i + 1) % k});
  return edges_to_text(e);
}

std::string wheel(int k) {  // hub 0 joined to the cycle 1..k
  std::string s = cycle(k, 1);
  for (int i = 1; i <= k; ++i) s += "0 " + std::to_string(i) + "\n";
  return s;
}

std::string bipartite(int a, int b) {
  std::vector<std::pair<long long, long long>> e;
  for (int i = 0; i < a; ++i)
    for (int j = 0; j < b; ++j) e.push_back({i, a + j});
  return edges_to_text(e);
}

std::string erdos_renyi(int n, double p, unsigned seed) {
  std::mt19937_64 rng(seed);
  std::bernoulli_distribution coin(p);
  std::vector<std::pair<long long, long long>> e;
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j)
      if (coin(rng)) {
        if (rng() & 1) e.push_back({i, j});
        else e.push_back({j, i});      // random direction
        if (rng() % 5 == 0) e.push_back({j, i});  // some duplicates
      }
  for (int i = 0; i < n / 10; ++i) e.push_back({i, i});  // self-loops
  std::shuffle(e.begin(), e.end(), rng);
  return edges_to_text(e);
}

}  // namespace

int main() {
  std::printf("triangle counting tests (omp_get_max_threads=%d)\n", omp_get_max_threads());

  // Degenerate inputs.
  check_graph("empty input", "", 0);
  check_graph("only comments", "# nothing here\n% still nothing\n", 0);
  check_graph("single edge", "0 1\n", 0);
  check_graph("path P4", "0 1\n1 2\n2 3\n", 0);

  // Input cleaning: one triangle hidden behind duplicates, reversed copies,
  // self-loops, comments, CRLF line ends, extra columns and blank lines.
  check_graph("triangle (clean)", "0 1\n1 2\n2 0\n", 1);
  check_graph("triangle (dirty input)",
              "# FromNodeId\tToNodeId\r\n0\t1\r\n1 0\r\n1 2 17\n2 2\n\n2 0\n0 1\n% comment\n1 1\n", 1);
  check_graph("triangle (sparse ids)", "1000000 5\n5 77\n77 1000000\n", 1);
  check_graph("triangle (ids near 2^32)", "4000000000 7\n7 123456789\n123456789 4000000000\n", 1);

  // Closed-form counts.
  for (int n = 3; n <= 12; ++n) check_graph("K" + std::to_string(n), complete(n), (long long)n * (n - 1) * (n - 2) / 6);
  check_graph("K40", complete(40), 40 * 39 * 38 / 6, false);
  for (int k = 4; k <= 9; ++k) check_graph("wheel W" + std::to_string(k), wheel(k), k);
  for (int k = 4; k <= 9; ++k) check_graph("cycle C" + std::to_string(k), cycle(k), 0);
  check_graph("cycle C3", cycle(3), 1);
  check_graph("K3,4 (bipartite)", bipartite(3, 4), 0);
  check_graph("K10,10 (bipartite)", bipartite(10, 10), 0);
  check_graph("star S20", [] { std::string s; for (int i = 1; i <= 20; ++i) s += "0 " + std::to_string(i) + "\n"; return s; }(), 0);
  check_graph("Petersen graph",
              "0 1\n1 2\n2 3\n3 4\n4 0\n0 5\n1 6\n2 7\n3 8\n4 9\n5 7\n7 9\n9 6\n6 8\n8 5\n", 0);
  check_graph("friendship F3 (three triangles)", "0 1\n0 2\n1 2\n0 3\n0 4\n3 4\n0 5\n0 6\n5 6\n", 3);
  check_graph("two K4 joined by a path", complete(4) + "3 10\n10 11\n11 12\n12 13\n12 14\n13 14\n" +
              "13 15\n14 15\n12 15\n", 8);
  // Lab 3 example graph (A..F = 0..5): triangles ABE, ADE, BCE, BCF, BEF, CEF.
  check_graph("Lab 3 example graph", "0 1\n1 5\n5 4\n4 3\n3 0\n0 4\n4 1\n1 2\n2 4\n2 5\n", 6);

  // Random graphs against the brute force.
  unsigned seed = 1;
  for (int n : {10, 40, 120, 300})
    for (double p : {0.02, 0.1, 0.3, 0.7})
      for (int rep = 0; rep < 2; ++rep, ++seed)
        check_graph("G(" + std::to_string(n) + "," + std::to_string(p).substr(0, 4) + ") seed " + std::to_string(seed),
                    erdos_renyi(n, p, seed), -1, n <= 40);
  // Skewed random graphs (R-MAT) against the brute force.
  for (int scale : {6, 8, 10})
    for (double a : {0.25, 0.45, 0.6}) {
      const double r = (1 - a) / 3;
      EdgeList el = generate_rmat(scale, 8, a, r, r, 42 + scale, true);
      std::vector<std::pair<long long, long long>> e;
      for (size_t i = 0; i < el.src.size(); ++i) e.push_back({el.src[i], el.dst[i]});
      check_graph("R-MAT scale " + std::to_string(scale) + " a=" + std::to_string(a).substr(0, 4),
                  edges_to_text(e), -1, false);
    }

  std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
