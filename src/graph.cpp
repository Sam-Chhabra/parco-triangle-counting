// graph.cpp - input parsing, R-MAT generation, CSR construction, orientation.
#include "graph.hpp"

#include <omp.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace tc {

// ---------------------------------------------------------------------------
// Parsing
// ---------------------------------------------------------------------------
namespace {

inline bool is_digit(char c) { return c >= '0' && c <= '9'; }

struct Part {
  std::vector<vid_t> u, v;
  uint64_t skipped = 0;
  uint64_t maxid = 0;
  bool overflow = false;
};

void parse_range(const char* p, const char* e, Part& P) {
  P.u.reserve(static_cast<size_t>(e - p) / 12 + 1);
  P.v.reserve(static_cast<size_t>(e - p) / 12 + 1);
  while (p < e) {
    while (p < e && (*p == ' ' || *p == '\t' || *p == '\r')) ++p;
    if (p >= e) break;
    if (*p == '\n') { ++p; continue; }
    if (!is_digit(*p)) {  // comment ('#', '%') or header line
      ++P.skipped;
      while (p < e && *p != '\n') ++p;
      continue;
    }
    uint64_t a = 0, b = 0;
    while (p < e && is_digit(*p)) a = a * 10 + static_cast<uint64_t>(*p++ - '0');
    while (p < e && (*p == ' ' || *p == '\t' || *p == ',' || *p == ';')) ++p;
    if (p >= e || !is_digit(*p)) {  // malformed: a single number
      ++P.skipped;
      while (p < e && *p != '\n') ++p;
      continue;
    }
    while (p < e && is_digit(*p)) b = b * 10 + static_cast<uint64_t>(*p++ - '0');
    while (p < e && *p != '\n') ++p;  // ignore remaining columns
    if (a >= UINT32_MAX || b >= UINT32_MAX) { P.overflow = true; continue; }
    P.u.push_back(static_cast<vid_t>(a));
    P.v.push_back(static_cast<vid_t>(b));
    P.maxid = std::max(P.maxid, std::max(a, b));
  }
}

// Map the ids that occur onto [0, n) preserving their order.
void compact_ids(EdgeList& el) {
  const size_t E = el.src.size();
  if (E == 0) { el.n = 0; return; }
  const uint64_t maxid = el.max_raw_id;
  const uint64_t dense_limit = std::max<uint64_t>(4 * E + 1024, uint64_t(1) << 26);
  if (maxid + 1 <= dense_limit) {
    std::vector<vid_t> map(maxid + 1, 0);
#pragma omp parallel for schedule(static)
    for (int64_t e = 0; e < static_cast<int64_t>(E); ++e) {
      __atomic_store_n(&map[el.src[e]], vid_t(1), __ATOMIC_RELAXED);
      __atomic_store_n(&map[el.dst[e]], vid_t(1), __ATOMIC_RELAXED);
    }
    vid_t next = 0;
    for (uint64_t i = 0; i <= maxid; ++i) {
      const vid_t used = map[i];
      map[i] = next;
      next += used;
    }
    el.n = next;
#pragma omp parallel for schedule(static)
    for (int64_t e = 0; e < static_cast<int64_t>(E); ++e) {
      el.src[e] = map[el.src[e]];
      el.dst[e] = map[el.dst[e]];
    }
  } else {  // very sparse id space: sort the distinct ids instead
    std::vector<vid_t> ids;
    ids.reserve(2 * E);
    ids.insert(ids.end(), el.src.begin(), el.src.end());
    ids.insert(ids.end(), el.dst.begin(), el.dst.end());
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    el.n = static_cast<vid_t>(ids.size());
#pragma omp parallel for schedule(static)
    for (int64_t e = 0; e < static_cast<int64_t>(E); ++e) {
      el.src[e] = static_cast<vid_t>(std::lower_bound(ids.begin(), ids.end(), el.src[e]) - ids.begin());
      el.dst[e] = static_cast<vid_t>(std::lower_bound(ids.begin(), ids.end(), el.dst[e]) - ids.begin());
    }
  }
}

inline uint64_t splitmix64(uint64_t x) {
  x += 0x9E3779B97F4A7C15ull;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
  return x ^ (x >> 31);
}

}  // namespace

EdgeList parse_edge_list(const char* buf, size_t len) {
  const int T = std::max(1, omp_get_max_threads());
  std::vector<size_t> start(T + 1, 0);
  start[T] = len;
  for (int t = 1; t < T; ++t) {  // chunk boundaries at line starts
    size_t s = len / T * t;
    while (s > 0 && s < len && buf[s - 1] != '\n') ++s;
    start[t] = std::max(std::min(s, len), start[t - 1]);
  }
  std::vector<Part> parts(T);
#pragma omp parallel num_threads(T)
  {
    const int t = omp_get_thread_num();
    parse_range(buf + start[t], buf + start[t + 1], parts[t]);
  }
  EdgeList el;
  std::vector<size_t> base(T + 1, 0);
  for (int t = 0; t < T; ++t) {
    if (parts[t].overflow) throw std::runtime_error("vertex id does not fit in 32 bits");
    base[t + 1] = base[t] + parts[t].u.size();
    el.skipped += parts[t].skipped;
    el.max_raw_id = std::max(el.max_raw_id, parts[t].maxid);
  }
  el.records = base[T];
  el.src.resize(base[T]);
  el.dst.resize(base[T]);
#pragma omp parallel for schedule(static, 1) num_threads(T)
  for (int t = 0; t < T; ++t) {
    std::copy(parts[t].u.begin(), parts[t].u.end(), el.src.begin() + base[t]);
    std::copy(parts[t].v.begin(), parts[t].v.end(), el.dst.begin() + base[t]);
    std::vector<vid_t>().swap(parts[t].u);
    std::vector<vid_t>().swap(parts[t].v);
  }
  compact_ids(el);
  return el;
}

EdgeList generate_rmat(int scale, int edge_factor, double a, double b, double c,
                       uint64_t seed, bool permute) {
  if (scale < 1 || scale > 31) throw std::runtime_error("rmat: scale must be in [1,31]");
  if (a < 0 || b < 0 || c < 0 || a + b + c > 1.0 + 1e-12) throw std::runtime_error("rmat: bad probabilities");
  const uint64_t n = uint64_t(1) << scale;
  const uint64_t M = n * static_cast<uint64_t>(edge_factor);
  const double ab = a + b, abc = a + b + c;
  EdgeList el;
  el.src.resize(M);
  el.dst.resize(M);
#pragma omp parallel for schedule(static)
  for (int64_t i = 0; i < static_cast<int64_t>(M); ++i) {
    uint64_t state = splitmix64(seed * 0x2545F4914F6CDD1Dull ^ splitmix64(static_cast<uint64_t>(i)));
    uint64_t u = 0, v = 0;
    for (int l = 0; l < scale; ++l) {
      state = splitmix64(state);
      const double r = static_cast<double>(state >> 11) * (1.0 / 9007199254740992.0);
      const uint64_t bu = (r >= ab) ? 1 : 0;                       // quadrants c, d
      const uint64_t bv = (r >= a && r < ab) || (r >= abc) ? 1 : 0;  // quadrants b, d
      u = (u << 1) | bu;
      v = (v << 1) | bv;
    }
    el.src[i] = static_cast<vid_t>(u);
    el.dst[i] = static_cast<vid_t>(v);
  }
  if (permute) {  // random relabelling hides the id/degree correlation of R-MAT
    std::vector<vid_t> perm(n);
    for (uint64_t i = 0; i < n; ++i) perm[i] = static_cast<vid_t>(i);
    uint64_t s = splitmix64(seed + 0x9E37);
    for (uint64_t i = n - 1; i > 0; --i) {
      s = splitmix64(s);
      const uint64_t j = s % (i + 1);
      std::swap(perm[i], perm[j]);
    }
#pragma omp parallel for schedule(static)
    for (int64_t i = 0; i < static_cast<int64_t>(M); ++i) {
      el.src[i] = perm[el.src[i]];
      el.dst[i] = perm[el.dst[i]];
    }
  }
  el.records = M;
  el.max_raw_id = n - 1;
  el.n = static_cast<vid_t>(n);  // keep all 2^scale ids (isolated ones get degree 0)
  return el;
}

EdgeList read_edge_list(const std::string& path) {
  if (path.rfind("rmat:", 0) == 0) {
    std::map<std::string, std::string> kv = {{"scale", "16"}, {"ef", "16"}, {"a", "0.57"},
                                             {"b", "0.19"},   {"c", "0.19"}, {"seed", "1"},
                                             {"permute", "1"}};
    std::stringstream ss(path.substr(5));
    std::string item;
    while (std::getline(ss, item, ',')) {
      const auto eq = item.find('=');
      if (eq == std::string::npos) throw std::runtime_error("rmat: expected key=value, got " + item);
      const std::string key = item.substr(0, eq);
      if (!kv.count(key)) throw std::runtime_error("rmat: unknown key " + key);
      kv[key] = item.substr(eq + 1);
    }
    return generate_rmat(std::stoi(kv["scale"]), std::stoi(kv["ef"]), std::stod(kv["a"]),
                         std::stod(kv["b"]), std::stod(kv["c"]), std::stoull(kv["seed"]),
                         kv["permute"] != "0");
  }
  std::FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) throw std::runtime_error("cannot open " + path);
  std::fseek(f, 0, SEEK_END);
  const long size = std::ftell(f);
  std::fseek(f, 0, SEEK_SET);
  if (size < 0) { std::fclose(f); throw std::runtime_error("cannot stat " + path); }
  std::vector<char> buf(static_cast<size_t>(size));
  const size_t got = size > 0 ? std::fread(buf.data(), 1, buf.size(), f) : 0;
  std::fclose(f);
  if (got != buf.size()) throw std::runtime_error("short read on " + path);
  return parse_edge_list(buf.data(), buf.size());
}

// ---------------------------------------------------------------------------
// CSR construction
// ---------------------------------------------------------------------------
CSR build_undirected(const EdgeList& el, BuildInfo* info) {
  const vid_t n = el.n;
  const int64_t E = static_cast<int64_t>(el.src.size());
  std::vector<eid_t> cnt(static_cast<size_t>(n) + 1, 0);
  uint64_t loops = 0;
#pragma omp parallel for schedule(static) reduction(+ : loops)
  for (int64_t e = 0; e < E; ++e) {
    const vid_t u = el.src[e], v = el.dst[e];
    if (u == v) { ++loops; continue; }
    __atomic_fetch_add(&cnt[u], eid_t(1), __ATOMIC_RELAXED);
    __atomic_fetch_add(&cnt[v], eid_t(1), __ATOMIC_RELAXED);
  }
  std::vector<eid_t> off(static_cast<size_t>(n) + 1, 0);
  for (vid_t u = 0; u < n; ++u) off[u + 1] = off[u] + cnt[u];
  std::vector<vid_t> tmp(off[n]);
  std::vector<eid_t>& pos = cnt;  // reuse as insertion cursor
  std::copy(off.begin(), off.end(), pos.begin());
#pragma omp parallel for schedule(static)
  for (int64_t e = 0; e < E; ++e) {
    const vid_t u = el.src[e], v = el.dst[e];
    if (u == v) continue;
    tmp[__atomic_fetch_add(&pos[u], eid_t(1), __ATOMIC_RELAXED)] = v;
    tmp[__atomic_fetch_add(&pos[v], eid_t(1), __ATOMIC_RELAXED)] = u;
  }
  std::vector<vid_t> ndeg(n, 0);
#pragma omp parallel for schedule(dynamic, 256)
  for (int64_t u = 0; u < static_cast<int64_t>(n); ++u) {
    auto b = tmp.begin() + static_cast<std::ptrdiff_t>(off[u]);
    auto e = tmp.begin() + static_cast<std::ptrdiff_t>(off[u + 1]);
    std::sort(b, e);
    ndeg[u] = static_cast<vid_t>(std::unique(b, e) - b);
  }
  CSR g;
  g.n = n;
  g.off.assign(static_cast<size_t>(n) + 1, 0);
  for (vid_t u = 0; u < n; ++u) g.off[u + 1] = g.off[u] + ndeg[u];
  g.adj.resize(g.off[n]);
#pragma omp parallel for schedule(dynamic, 1024)
  for (int64_t u = 0; u < static_cast<int64_t>(n); ++u)
    std::copy(tmp.begin() + static_cast<std::ptrdiff_t>(off[u]),
              tmp.begin() + static_cast<std::ptrdiff_t>(off[u] + ndeg[u]),
              g.adj.begin() + static_cast<std::ptrdiff_t>(g.off[u]));
  if (info) {
    info->self_loops = loops;
    info->duplicates = (off[n] - g.off[n]) / 2;
    uint64_t iso = 0;
    for (vid_t u = 0; u < n; ++u) iso += (ndeg[u] == 0);
    info->isolated = iso;
  }
  return g;
}

const char* to_string(Orient o) {
  switch (o) {
    case Orient::ID: return "id";
    case Orient::Degree: return "degree";
    case Orient::DegreeRelabel: return "degree-relabel";
  }
  return "?";
}

bool parse_orient(const std::string& s, Orient* o) {
  if (s == "id") *o = Orient::ID;
  else if (s == "degree") *o = Orient::Degree;
  else if (s == "degree-relabel" || s == "relabel") *o = Orient::DegreeRelabel;
  else return false;
  return true;
}

CSR orient(const CSR& g, Orient o, std::vector<vid_t>* perm_out) {
  const vid_t n = g.n;
  CSR d;
  d.n = n;
  d.off.assign(static_cast<size_t>(n) + 1, 0);
  if (o == Orient::DegreeRelabel) {
    // rank = position in the order (degree, id): stable counting sort.
    vid_t dmax = 0;
    for (vid_t u = 0; u < n; ++u) dmax = std::max(dmax, g.degree(u));
    std::vector<vid_t> bucket(static_cast<size_t>(dmax) + 2, 0);
    for (vid_t u = 0; u < n; ++u) ++bucket[g.degree(u) + 1];
    for (size_t k = 0; k + 1 < bucket.size(); ++k) bucket[k + 1] += bucket[k];
    std::vector<vid_t> rank(n);
    for (vid_t u = 0; u < n; ++u) rank[u] = bucket[g.degree(u)]++;
#pragma omp parallel for schedule(dynamic, 1024)
    for (int64_t u = 0; u < static_cast<int64_t>(n); ++u) {
      const vid_t r = rank[u];
      eid_t c = 0;
      for (const vid_t* p = g.begin(u); p < g.end(u); ++p) c += (rank[*p] > r);
      d.off[r + 1] = c;
    }
    for (vid_t u = 0; u < n; ++u) d.off[u + 1] += d.off[u];
    d.adj.resize(d.off[n]);
#pragma omp parallel for schedule(dynamic, 1024)
    for (int64_t u = 0; u < static_cast<int64_t>(n); ++u) {
      const vid_t r = rank[u];
      vid_t* out = d.adj.data() + d.off[r];
      vid_t* w = out;
      for (const vid_t* p = g.begin(u); p < g.end(u); ++p)
        if (rank[*p] > r) *w++ = rank[*p];
      std::sort(out, w);
    }
    if (perm_out) perm_out->swap(rank);
    return d;
  }
  const bool by_id = (o == Orient::ID);
  auto keep = [&](vid_t u, vid_t v) {
    if (by_id) return v > u;
    const vid_t du = g.degree(u), dv = g.degree(v);
    return du < dv || (du == dv && u < v);
  };
#pragma omp parallel for schedule(dynamic, 1024)
  for (int64_t u = 0; u < static_cast<int64_t>(n); ++u) {
    eid_t c = 0;
    if (by_id) {
      c = static_cast<eid_t>(g.end(u) - std::upper_bound(g.begin(u), g.end(u), static_cast<vid_t>(u)));
    } else {
      for (const vid_t* p = g.begin(u); p < g.end(u); ++p) c += keep(static_cast<vid_t>(u), *p);
    }
    d.off[u + 1] = c;
  }
  for (vid_t u = 0; u < n; ++u) d.off[u + 1] += d.off[u];
  d.adj.resize(d.off[n]);
#pragma omp parallel for schedule(dynamic, 1024)
  for (int64_t u = 0; u < static_cast<int64_t>(n); ++u) {
    vid_t* w = d.adj.data() + d.off[u];
    for (const vid_t* p = g.begin(u); p < g.end(u); ++p)
      if (keep(static_cast<vid_t>(u), *p)) *w++ = *p;  // filtering keeps the order
  }
  if (perm_out) {
    perm_out->resize(n);
    for (vid_t u = 0; u < n; ++u) (*perm_out)[u] = u;
  }
  return d;
}

std::vector<vid_t> edge_sources(const CSR& dag) {
  std::vector<vid_t> src(dag.nnz());
#pragma omp parallel for schedule(dynamic, 1024)
  for (int64_t u = 0; u < static_cast<int64_t>(dag.n); ++u)
    std::fill(src.begin() + static_cast<std::ptrdiff_t>(dag.off[u]),
              src.begin() + static_cast<std::ptrdiff_t>(dag.off[u + 1]), static_cast<vid_t>(u));
  return src;
}

// ---------------------------------------------------------------------------
// Checks and statistics
// ---------------------------------------------------------------------------
bool check_undirected(const CSR& g, std::string* why) {
  for (vid_t u = 0; u < g.n; ++u) {
    for (const vid_t* p = g.begin(u); p < g.end(u); ++p) {
      if (*p >= g.n) { if (why) *why = "neighbour id out of range"; return false; }
      if (*p == u) { if (why) *why = "self-loop at " + std::to_string(u); return false; }
      if (p + 1 < g.end(u) && !(p[0] < p[1])) { if (why) *why = "list of " + std::to_string(u) + " not strictly increasing"; return false; }
      if (!std::binary_search(g.begin(*p), g.end(*p), u)) { if (why) *why = "edge not symmetric"; return false; }
    }
  }
  return true;
}

bool check_dag(const CSR& dag, const CSR& g, std::string* why) {
  if (dag.n != g.n || 2 * dag.nnz() != g.nnz()) { if (why) *why = "G+ must contain every undirected edge exactly once"; return false; }
  for (vid_t u = 0; u < dag.n; ++u)
    for (const vid_t* p = dag.begin(u); p < dag.end(u); ++p) {
      if (*p == u || *p >= dag.n) { if (why) *why = "bad out-neighbour"; return false; }
      if (p + 1 < dag.end(u) && !(p[0] < p[1])) { if (why) *why = "out-list not strictly increasing"; return false; }
    }
  return true;
}

DegreeStats degree_stats(const CSR& g) {
  DegreeStats s;
  s.n = g.n;
  s.m = g.nnz() / 2;
  double sum = 0, sum2 = 0;
  for (vid_t u = 0; u < g.n; ++u) {
    const double d = g.degree(u);
    s.dmax = std::max(s.dmax, g.degree(u));
    sum += d;
    sum2 += d * d;
    s.wedges += static_cast<uint64_t>(g.degree(u)) * (g.degree(u) > 0 ? g.degree(u) - 1 : 0) / 2;
  }
  if (g.n > 0) {
    s.davg = sum / g.n;
    s.dstd = std::sqrt(std::max(0.0, sum2 / g.n - s.davg * s.davg));
    s.d2_ratio = s.davg > 0 ? (sum2 / g.n) / (s.davg * s.davg) : 0;
  }
  return s;
}

}  // namespace tc
