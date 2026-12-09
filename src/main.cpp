// main.cpp - command-line driver: load a graph once, build the requested
// orientations, then time every requested configuration of the counting phase
// (warm-up + interleaved repetitions) and write raw samples as CSV.
#include <omp.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "count.hpp"
#include "graph.hpp"
#include "model.hpp"

#ifndef TC_COMMIT
#define TC_COMMIT "unknown"
#endif
#ifndef TC_FLAGS
#define TC_FLAGS "unknown"
#endif

using namespace tc;

namespace {

struct Schedule {
  omp_sched_t kind = omp_sched_dynamic;
  int chunk = 64;  // 0 = implementation default
  std::string name() const {
    std::string k;
    switch (static_cast<int>(kind) & ~static_cast<int>(omp_sched_monotonic)) {
      case omp_sched_static: k = "static"; break;
      case omp_sched_dynamic: k = "dynamic"; break;
      case omp_sched_guided: k = "guided"; break;
      case omp_sched_auto: k = "auto"; break;
      default: k = "other";
    }
    return k;
  }
};

struct Options {
  std::string graph, label, csv, prep_csv, stats_csv, model_csv;
  std::vector<Orient> orients{Orient::DegreeRelabel};
  std::vector<Kernel> kernels{Kernel::Merge};
  std::vector<Partition> partitions{Partition::Vertex};
  std::vector<Sync> syncs{Sync::Reduction};
  std::vector<int> threads;
  std::vector<Schedule> schedules{Schedule{}};
  bool seq = false, par = true, verify = false, quiet = false, model = false;
  std::vector<int> model_ps{1, 2, 4, 8, 16, 32, 64};
  std::vector<Schedule> model_scheds;
  int runs = 10, warmup = 1, prep_runs = 3;
  long long expect = -1;
};

[[noreturn]] void usage(const char* argv0) {
  std::fprintf(stderr,
      "usage: %s GRAPH [options]\n"
      "  GRAPH               SNAP edge list, or rmat:scale=S,ef=E,a=A,b=B,c=C,seed=X[,permute=0|1]\n"
      "  --orient LIST       id,degree,degree-relabel          (default degree-relabel)\n"
      "  --kernel LIST       merge,gallop,hash                 (default merge)\n"
      "  --partition LIST    vertex,edge                       (default vertex)\n"
      "  --sync LIST         reduction,atomic,shared-array     (default reduction)\n"
      "  --threads LIST      e.g. 1,2,4                        (default omp_get_max_threads())\n"
      "  --schedule LIST     static[:c],dynamic[:c],guided[:c] (default dynamic:64)\n"
      "  --seq               also time the sequential counter (no OpenMP)\n"
      "  --no-par            skip the OpenMP counter\n"
      "  --runs R            timed repetitions per configuration (default 10)\n"
      "  --warmup W          untimed warm-up runs per configuration (default 1)\n"
      "  --prep-runs K       repetitions of CSR build / orientation timing (default 3)\n"
      "  --verify            run the independent reference counter and compare\n"
      "  --expect T          fail unless the count equals T\n"
      "  --model             compute the work model (exact merge cost per vertex)\n"
      "                      and simulate the schedules for --model-p thread counts\n"
      "  --model-p LIST      thread counts for the simulation (default 1,2,4,...,64)\n"
      "  --model-schedule L  schedules to simulate (default: static + --schedule)\n"
      "  --label NAME        dataset name used in the CSV files\n"
      "  --csv F             append per-run counting times\n"
      "  --prep-csv F        append preprocessing times\n"
      "  --stats-csv F       append graph statistics and work totals (implies --model)\n"
      "  --model-csv F       append simulated schedule predictions (implies --model)\n"
      "  --quiet             less output\n",
      argv0);
  std::exit(2);
}

std::vector<std::string> split(const std::string& s, char sep = ',') {
  std::vector<std::string> out;
  std::stringstream ss(s);
  std::string x;
  while (std::getline(ss, x, sep))
    if (!x.empty()) out.push_back(x);
  return out;
}

Schedule parse_schedule(const std::string& s) {
  Schedule sc;
  const auto parts = split(s, ':');
  if (parts.empty()) throw std::runtime_error("empty schedule");
  if (parts[0] == "static") sc.kind = omp_sched_static;
  else if (parts[0] == "dynamic") sc.kind = omp_sched_dynamic;
  else if (parts[0] == "guided") sc.kind = omp_sched_guided;
  else if (parts[0] == "auto") sc.kind = omp_sched_auto;
  else throw std::runtime_error("unknown schedule " + s);
  sc.chunk = parts.size() > 1 ? std::stoi(parts[1]) : 0;
  return sc;
}

Options parse_args(int argc, char** argv) {
  Options o;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    auto next = [&]() -> std::string {
      if (i + 1 >= argc) usage(argv[0]);
      return argv[++i];
    };
    if (a == "--orient") {
      o.orients.clear();
      for (auto& x : split(next())) { Orient v; if (!parse_orient(x, &v)) usage(argv[0]); o.orients.push_back(v); }
    } else if (a == "--kernel") {
      o.kernels.clear();
      for (auto& x : split(next())) { Kernel v; if (!parse_kernel(x, &v)) usage(argv[0]); o.kernels.push_back(v); }
    } else if (a == "--partition") {
      o.partitions.clear();
      for (auto& x : split(next())) { Partition v; if (!parse_partition(x, &v)) usage(argv[0]); o.partitions.push_back(v); }
    } else if (a == "--sync") {
      o.syncs.clear();
      for (auto& x : split(next())) { Sync v; if (!parse_sync(x, &v)) usage(argv[0]); o.syncs.push_back(v); }
    } else if (a == "--threads") {
      o.threads.clear();
      for (auto& x : split(next())) o.threads.push_back(std::stoi(x));
    } else if (a == "--schedule") {
      o.schedules.clear();
      for (auto& x : split(next())) o.schedules.push_back(parse_schedule(x));
    } else if (a == "--seq") o.seq = true;
    else if (a == "--no-par") o.par = false;
    else if (a == "--runs") o.runs = std::stoi(next());
    else if (a == "--warmup") o.warmup = std::stoi(next());
    else if (a == "--prep-runs") o.prep_runs = std::stoi(next());
    else if (a == "--verify") o.verify = true;
    else if (a == "--expect") o.expect = std::stoll(next());
    else if (a == "--model" || a == "--stats") o.model = true;
    else if (a == "--model-p") {
      o.model_ps.clear();
      for (auto& x : split(next())) o.model_ps.push_back(std::stoi(x));
    } else if (a == "--model-schedule") {
      for (auto& x : split(next())) o.model_scheds.push_back(parse_schedule(x));
    }
    else if (a == "--label") o.label = next();
    else if (a == "--csv") o.csv = next();
    else if (a == "--prep-csv") o.prep_csv = next();
    else if (a == "--stats-csv") o.stats_csv = next();
    else if (a == "--model-csv") o.model_csv = next();
    else if (a == "--quiet") o.quiet = true;
    else if (a == "-h" || a == "--help") usage(argv[0]);
    else if (!a.empty() && a[0] == '-') usage(argv[0]);
    else if (o.graph.empty()) o.graph = a;
    else usage(argv[0]);
  }
  if (o.graph.empty()) usage(argv[0]);
  if (!o.stats_csv.empty() || !o.model_csv.empty()) o.model = true;
  if (o.model_scheds.empty()) {
    o.model_scheds.push_back(Schedule{omp_sched_static, 0});
    for (const Schedule& s : o.schedules)
      if (!(s.kind == omp_sched_static && s.chunk == 0)) o.model_scheds.push_back(s);
  }
  if (o.threads.empty()) o.threads.push_back(omp_get_max_threads());
  if (o.label.empty()) {
    std::string base = o.graph.substr(o.graph.find_last_of('/') + 1);
    o.label = base.substr(0, base.find('.'));
  }
  return o;
}

std::string env_or(const char* name, const char* def) {
  const char* v = std::getenv(name);
  return v ? v : def;
}

std::string hostname() {
  char buf[256] = {0};
  gethostname(buf, sizeof(buf) - 1);
  return buf;
}

std::string cpu_model() {
  std::ifstream f("/proc/cpuinfo");
  std::string line;
  while (std::getline(f, line))
    if (line.rfind("model name", 0) == 0) {
      auto p = line.find(':');
      std::string m = line.substr(p + 2);
      std::replace(m.begin(), m.end(), ',', ' ');
      return m;
    }
  return "unknown";
}

std::FILE* open_csv(const std::string& path, const char* header) {
  if (path.empty()) return nullptr;
  bool fresh = true;
  if (std::FILE* t = std::fopen(path.c_str(), "r")) {
    std::fseek(t, 0, SEEK_END);
    fresh = std::ftell(t) == 0;
    std::fclose(t);
  }
  std::FILE* f = std::fopen(path.c_str(), "a");
  if (!f) throw std::runtime_error("cannot open " + path);
  if (fresh) std::fprintf(f, "%s\n", header);
  return f;
}

double median_of(std::vector<double> v) {
  if (v.empty()) return 0;
  std::sort(v.begin(), v.end());
  const size_t n = v.size();
  return n % 2 ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

struct Config {
  size_t orient_idx;
  Kernel kernel;
  Partition partition;
  Sync sync;
  bool seq;
  int threads;
  Schedule sched;
  std::vector<CountResult> samples;
};

}  // namespace

int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IOLBF, 0);
  Options opt = parse_args(argc, argv);
  const std::string host = hostname(), cpu = cpu_model();
  const std::string bind = env_or("OMP_PROC_BIND", "unset"), places = env_or("OMP_PLACES", "unset");
  const int max_threads = omp_get_max_threads();
  if (!opt.quiet)
    std::printf("# tc  commit=%s  compiler=%s  flags=%s\n# host=%s  cpu=%s  omp_max_threads=%d  OMP_PROC_BIND=%s  OMP_PLACES=%s\n",
                TC_COMMIT, __VERSION__, TC_FLAGS, host.c_str(), cpu.c_str(), max_threads, bind.c_str(), places.c_str());

  try {
    // ---- input + preprocessing ------------------------------------------
    double t0 = omp_get_wtime();
    EdgeList el = read_edge_list(opt.graph);
    const double t_read = omp_get_wtime() - t0;

    std::vector<double> t_build;
    BuildInfo info;
    CSR g;
    for (int r = 0; r < std::max(1, opt.prep_runs); ++r) {
      t0 = omp_get_wtime();
      CSR tmp = build_undirected(el, &info);
      t_build.push_back(omp_get_wtime() - t0);
      if (r == 0) g = std::move(tmp);
    }
    std::vector<vid_t>().swap(el.src);  // the edge list is no longer needed
    std::vector<vid_t>().swap(el.dst);

    const DegreeStats ds = degree_stats(g);
    if (!opt.quiet)
      std::printf("graph %s: n=%u m=%llu dmax=%u davg=%.2f d2ratio=%.2f  (records=%llu self-loops=%llu duplicates=%llu isolated=%llu)\n"
                  "read %.3f s, build CSR %.3f s (median of %zu)\n",
                  opt.label.c_str(), ds.n, (unsigned long long)ds.m, ds.dmax, ds.davg, ds.d2_ratio,
                  (unsigned long long)el.records, (unsigned long long)info.self_loops,
                  (unsigned long long)info.duplicates, (unsigned long long)info.isolated, t_read,
                  median_of(t_build), t_build.size());

    std::vector<CSR> dags(opt.orients.size());
    std::vector<std::vector<vid_t>> esrcs(opt.orients.size());
    std::vector<std::vector<double>> t_orient(opt.orients.size()), t_esrc(opt.orients.size());
    const bool need_esrc = std::find(opt.partitions.begin(), opt.partitions.end(), Partition::Edge) != opt.partitions.end();
    for (size_t i = 0; i < opt.orients.size(); ++i) {
      for (int r = 0; r < std::max(1, opt.prep_runs); ++r) {
        t0 = omp_get_wtime();
        CSR d = orient(g, opt.orients[i]);
        t_orient[i].push_back(omp_get_wtime() - t0);
        if (r == 0) dags[i] = std::move(d);
      }
      std::string why;
      if (!check_dag(dags[i], g, &why)) throw std::runtime_error(std::string("orientation check failed: ") + why);
      if (need_esrc)
        for (int r = 0; r < std::max(1, opt.prep_runs); ++r) {
          t0 = omp_get_wtime();
          auto es = edge_sources(dags[i]);
          t_esrc[i].push_back(omp_get_wtime() - t0);
          if (r == 0) esrcs[i] = std::move(es);
        }
      if (!opt.quiet)
        std::printf("orient %-14s %.4f s  dplus_max=%u\n", to_string(opt.orients[i]), median_of(t_orient[i]),
                    [&] { vid_t mx = 0; for (vid_t u = 0; u < dags[i].n; ++u) mx = std::max(mx, dags[i].degree(u)); return mx; }());
    }

    // ---- validation -------------------------------------------------------
    long long ref = -1;
    double t_ref = 0;
    if (opt.verify) {
      std::string why;
      if (!check_undirected(g, &why)) throw std::runtime_error("CSR check failed: " + why);
      t0 = omp_get_wtime();
      ref = static_cast<long long>(count_reference(g));
      t_ref = omp_get_wtime() - t0;
      if (!opt.quiet) std::printf("reference count %lld (%.3f s)\n", ref, t_ref);
    }

    // ---- work model + schedule simulation ---------------------------------------
    struct ModelRow { size_t orient_idx; std::string kernel; Schedule sched; int p; SchedulePrediction pred; uint64_t work; };
    struct ModelTotals { vid_t dplus_max = 0; uint64_t merge_iters = 0, merge_calls = 0, merge_work = 0, merge_bound = 0,
                         merge_task_max = 0, edge_task_max = 0, hash_work = 0, hash_task_max = 0; };
    std::vector<ModelRow> model_rows;
    std::vector<ModelTotals> totals(opt.orients.size());
    if (opt.model)
      for (size_t i = 0; i < opt.orients.size(); ++i) {
        const bool suffix = rank_is_id_order(opt.orients[i]);
        ModelTotals& T = totals[i];
        for (vid_t u = 0; u < dags[i].n; ++u) T.dplus_max = std::max(T.dplus_max, dags[i].degree(u));
        t0 = omp_get_wtime();
        MergeWork mw = merge_work(dags[i], suffix);
        const double t_mw = omp_get_wtime() - t0;
        std::vector<uint64_t> hw = hash_work(dags[i]);
        T.merge_iters = mw.iterations;
        T.merge_calls = mw.intersections;
        for (uint64_t c : mw.cost) { T.merge_work += c; T.merge_task_max = std::max(T.merge_task_max, c); }
        for (uint64_t c : hw) { T.hash_work += c; T.hash_task_max = std::max(T.hash_task_max, c); }
        T.edge_task_max = mw.edge_task_max;
        T.merge_bound = merge_work_bound(dags[i], suffix);
        for (const Schedule& sc : opt.model_scheds)
          for (int p : opt.model_ps) {
            model_rows.push_back(ModelRow{i, "merge", sc, p, simulate_schedule(mw.cost, sc.kind, sc.chunk, p), T.merge_work});
            model_rows.push_back(ModelRow{i, "hash", sc, p, simulate_schedule(hw, sc.kind, sc.chunk, p), T.hash_work});
          }
        if (!opt.quiet) {
          std::printf("model %-14s dplus_max=%u merge: work=%.4g (iters=%.4g, bound=%.4g) task_max/W=%.3g | hash: work=%.4g task_max/W=%.3g  [%.2f s]\n",
                      to_string(opt.orients[i]), T.dplus_max, (double)T.merge_work, (double)T.merge_iters,
                      (double)T.merge_bound, (double)T.merge_task_max / std::max<uint64_t>(1, T.merge_work),
                      (double)T.hash_work, (double)T.hash_task_max / std::max<uint64_t>(1, T.hash_work), t_mw);
          for (const ModelRow& r : model_rows)
            if (r.orient_idx == i && (r.p == 4 || r.p == 64))
              std::printf("  predicted %-6s %-8s chunk=%-5d p=%-3d imbalance=%.3f speedup<=%.2f\n", r.kernel.c_str(),
                          r.sched.name().c_str(), r.sched.chunk, r.p, r.pred.imbalance, r.pred.speedup);
        }
      }

    // ---- configurations -------------------------------------------------------
    std::vector<Config> configs;
    for (size_t i = 0; i < opt.orients.size(); ++i)
      for (Kernel k : opt.kernels) {
        if (opt.seq) configs.push_back(Config{i, k, Partition::Vertex, Sync::Reduction, true, 1, Schedule{}, {}});
        if (!opt.par) continue;
        for (Partition p : opt.partitions) {
          if (k == Kernel::Hash && p == Partition::Edge) continue;
          for (Sync s : opt.syncs)
            for (int t : opt.threads)
              for (const Schedule& sc : opt.schedules)
                configs.push_back(Config{i, k, p, s, false, t, sc, {}});
        }
      }

    auto run_once = [&](Config& c) -> CountResult {
      const CSR& d = dags[c.orient_idx];
      const bool suffix = rank_is_id_order(opt.orients[c.orient_idx]);
      if (c.seq) return count_sequential(d, c.kernel, suffix);
      omp_set_num_threads(c.threads);
      omp_set_schedule(c.sched.kind, c.sched.chunk);
      return count_parallel(d, c.kernel, c.partition, c.sync, suffix, &esrcs[c.orient_idx]);
    };

    long long expected = opt.expect >= 0 ? opt.expect : ref;
    auto check = [&](const Config& c, const CountResult& r) {
      if (expected < 0) expected = static_cast<long long>(r.triangles);
      if (static_cast<long long>(r.triangles) != expected) {
        std::fprintf(stderr, "MISMATCH: %s %s %s %s threads=%d count=%llu expected=%lld\n",
                     to_string(opt.orients[c.orient_idx]), to_string(c.kernel), to_string(c.partition),
                     c.seq ? "seq" : "par", c.threads, (unsigned long long)r.triangles, expected);
        std::exit(3);
      }
    };

    for (Config& c : configs)
      for (int w = 0; w < opt.warmup; ++w) check(c, run_once(c));
    for (int r = 0; r < opt.runs; ++r)  // interleave configurations
      for (Config& c : configs) {
        CountResult res = run_once(c);
        check(c, res);
        c.samples.push_back(res);
      }

    // ---- output ---------------------------------------------------------------
    const uint64_t triangles = static_cast<uint64_t>(expected);
    if (!opt.quiet) {
      std::printf("triangles %llu  transitivity %.6f\n", (unsigned long long)triangles,
                  ds.wedges ? 3.0 * triangles / ds.wedges : 0.0);
      std::printf("%-14s %-6s %-6s %-12s %-4s %3s %-12s %10s %10s %8s\n", "orient", "kernel", "part", "sync", "mode",
                  "thr", "schedule", "median_s", "p90_s", "imbal");
      for (Config& c : configs) {
        std::vector<double> ts, im;
        for (auto& s : c.samples) { ts.push_back(s.seconds); im.push_back(s.imbalance()); }
        std::sort(ts.begin(), ts.end());
        const double p90 = ts.empty() ? 0 : ts[std::min(ts.size() - 1, (size_t)std::ceil(0.9 * ts.size()) - 1)];
        std::string sc = c.seq ? "-" : c.sched.name() + ":" + std::to_string(c.sched.chunk);
        std::printf("%-14s %-6s %-6s %-12s %-4s %3d %-12s %10.5f %10.5f %8.3f\n", to_string(opt.orients[c.orient_idx]),
                    to_string(c.kernel), to_string(c.partition), to_string(c.sync), c.seq ? "seq" : "par", c.threads,
                    sc.c_str(), median_of(ts), p90, median_of(im));
      }
    }

    if (std::FILE* f = open_csv(opt.csv,
            "dataset,orient,kernel,partition,sync,mode,threads,schedule,chunk,rep,time_s,triangles,"
            "busy_max_s,busy_mean_s,busy_min_s,imbalance,proc_bind,places,host,commit")) {
      for (Config& c : configs)
        for (size_t r = 0; r < c.samples.size(); ++r) {
          const CountResult& s = c.samples[r];
          std::fprintf(f, "%s,%s,%s,%s,%s,%s,%d,%s,%d,%zu,%.9f,%llu,%.9f,%.9f,%.9f,%.6f,%s,%s,%s,%s\n",
                       opt.label.c_str(), to_string(opt.orients[c.orient_idx]), to_string(c.kernel),
                       to_string(c.partition), to_string(c.sync), c.seq ? "seq" : "par", c.seq ? 1 : s.threads,
                       c.seq ? "none" : c.sched.name().c_str(), c.seq ? 0 : c.sched.chunk, r, s.seconds,
                       (unsigned long long)s.triangles, s.busy_max, s.busy_mean, s.busy_min, s.imbalance(),
                       bind.c_str(), places.c_str(), host.c_str(), TC_COMMIT);
        }
      std::fclose(f);
    }
    if (std::FILE* f = open_csv(opt.prep_csv, "dataset,phase,orient,rep,time_s,threads,host,commit")) {
      std::fprintf(f, "%s,read,none,0,%.9f,%d,%s,%s\n", opt.label.c_str(), t_read, max_threads, host.c_str(), TC_COMMIT);
      for (size_t r = 0; r < t_build.size(); ++r)
        std::fprintf(f, "%s,build_csr,none,%zu,%.9f,%d,%s,%s\n", opt.label.c_str(), r, t_build[r], max_threads, host.c_str(), TC_COMMIT);
      for (size_t i = 0; i < opt.orients.size(); ++i) {
        for (size_t r = 0; r < t_orient[i].size(); ++r)
          std::fprintf(f, "%s,orient,%s,%zu,%.9f,%d,%s,%s\n", opt.label.c_str(), to_string(opt.orients[i]), r,
                       t_orient[i][r], max_threads, host.c_str(), TC_COMMIT);
        for (size_t r = 0; r < t_esrc[i].size(); ++r)
          std::fprintf(f, "%s,edge_sources,%s,%zu,%.9f,%d,%s,%s\n", opt.label.c_str(), to_string(opt.orients[i]), r,
                       t_esrc[i][r], max_threads, host.c_str(), TC_COMMIT);
      }
      if (opt.verify)
        std::fprintf(f, "%s,reference_count,none,0,%.9f,1,%s,%s\n", opt.label.c_str(), t_ref, host.c_str(), TC_COMMIT);
      std::fclose(f);
    }
    if (std::FILE* f = open_csv(opt.stats_csv,
            "dataset,n,m,records,self_loops,duplicates,isolated,dmax,davg,dstd,d2_ratio,wedges,triangles,transitivity,"
            "orient,dplus_max,merge_iters,merge_calls,merge_work,merge_bound,merge_task_max,edge_task_max,hash_work,"
            "hash_task_max,host,commit")) {
      for (size_t i = 0; i < opt.orients.size(); ++i) {
        const ModelTotals& T = totals[i];
        std::fprintf(f, "%s,%u,%llu,%llu,%llu,%llu,%llu,%u,%.6f,%.6f,%.6f,%llu,%llu,%.8f,%s,%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%s,%s\n",
                     opt.label.c_str(), ds.n, (unsigned long long)ds.m, (unsigned long long)el.records,
                     (unsigned long long)info.self_loops, (unsigned long long)info.duplicates,
                     (unsigned long long)info.isolated, ds.dmax, ds.davg, ds.dstd, ds.d2_ratio,
                     (unsigned long long)ds.wedges, (unsigned long long)triangles,
                     ds.wedges ? 3.0 * triangles / ds.wedges : 0.0, to_string(opt.orients[i]), T.dplus_max,
                     (unsigned long long)T.merge_iters, (unsigned long long)T.merge_calls,
                     (unsigned long long)T.merge_work, (unsigned long long)T.merge_bound,
                     (unsigned long long)T.merge_task_max, (unsigned long long)T.edge_task_max,
                     (unsigned long long)T.hash_work, (unsigned long long)T.hash_task_max, host.c_str(), TC_COMMIT);
      }
      std::fclose(f);
    }
    if (std::FILE* f = open_csv(opt.model_csv,
            "dataset,orient,kernel,schedule,chunk,p,work,makespan,imbalance,speedup_bound,commit")) {
      for (const ModelRow& r : model_rows)
        std::fprintf(f, "%s,%s,%s,%s,%d,%d,%llu,%.1f,%.6f,%.6f,%s\n", opt.label.c_str(), to_string(opt.orients[r.orient_idx]),
                     r.kernel.c_str(), r.sched.name().c_str(), r.sched.chunk, r.p, (unsigned long long)r.work,
                     r.pred.makespan, r.pred.imbalance, r.pred.speedup, TC_COMMIT);
      std::fclose(f);
    }
    if (opt.expect >= 0 && static_cast<long long>(triangles) != opt.expect) return 3;
  } catch (const std::exception& e) {
    std::fprintf(stderr, "error: %s\n", e.what());
    return 1;
  }
  return 0;
}
