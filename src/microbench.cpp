// microbench.cpp - machine characterisation used to interpret the kernels.
//
//   1. STREAM-like triad a[i] = b[i] + s*c[i] (memory bandwidth, all threads)
//   2. merge-intersection loop on two sorted lists that fit in L1
//      (ns per loop iteration when no cache miss can occur)
//   3. bitmap probe loop on an L1/L2-resident bitmap (ns per probe)
//
// Usage: microbench [--threads LIST] [--mib N]
#include <omp.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

double triad(size_t n, int reps) {
  std::vector<double> a(n), b(n), c(n);
#pragma omp parallel for schedule(static)
  for (size_t i = 0; i < n; ++i) { a[i] = 0; b[i] = 1.0; c[i] = 2.0; }  // first touch by the owners
  double best = 1e300;
  for (int r = 0; r < reps; ++r) {
    const double t0 = omp_get_wtime();
#pragma omp parallel for schedule(static)
    for (size_t i = 0; i < n; ++i) a[i] = b[i] + 3.0 * c[i];
    best = std::min(best, omp_get_wtime() - t0);
  }
  volatile double sink = a[n / 2];
  (void)sink;
  return 3.0 * sizeof(double) * n / best / 1e9;  // GB/s
}

std::vector<uint32_t> sorted_sample(std::mt19937& rng, size_t k, uint32_t universe) {
  std::vector<uint32_t> v;
  std::uniform_int_distribution<uint32_t> d(0, universe - 1);
  while (v.size() < k) {
    v.push_back(d(rng));
    if (v.size() == k) {
      std::sort(v.begin(), v.end());
      v.erase(std::unique(v.begin(), v.end()), v.end());
    }
  }
  return v;
}

// Same loop as isect_merge() in count.cpp, returning iterations and matches.
inline uint64_t merge_loop(const uint32_t* a, const uint32_t* ae, const uint32_t* b, const uint32_t* be, uint64_t* iters) {
  uint64_t c = 0, it = 0;
  while (a < ae && b < be) {
    const uint32_t x = *a, y = *b;
    c += (x == y);
    a += (x <= y);
    b += (x >= y);
    ++it;
  }
  *iters += it;
  return c;
}

}  // namespace

int main(int argc, char** argv) {
  std::vector<int> threads{1, omp_get_max_threads()};
  size_t mib = 512;
  for (int i = 1; i < argc; ++i) {
    if (!std::strcmp(argv[i], "--threads") && i + 1 < argc) {
      threads.clear();
      std::stringstream ss(argv[++i]);
      std::string x;
      while (std::getline(ss, x, ',')) threads.push_back(std::stoi(x));
    } else if (!std::strcmp(argv[i], "--mib") && i + 1 < argc) {
      mib = std::stoul(argv[++i]);
    }
  }
  std::printf("kind,threads,value,unit\n");
  const size_t n = mib * 1024 * 1024 / sizeof(double);
  for (int t : threads) {
    omp_set_num_threads(t);
    std::printf("triad_bandwidth,%d,%.3f,GB/s\n", t, triad(n, 10));
  }

  // L1-resident merge: two lists of 512 elements (2 KiB each) over a universe
  // of 4096, i.e. dense overlap similar to neighbour lists of a community.
  std::mt19937 rng(7);
  const auto A = sorted_sample(rng, 512, 4096), B = sorted_sample(rng, 512, 4096);
  for (int t : threads) {
    omp_set_num_threads(t);
    uint64_t iters = 0, found = 0;
    const int reps = 200000;
    const double t0 = omp_get_wtime();
#pragma omp parallel for schedule(static) reduction(+ : iters, found)
    for (int r = 0; r < reps * t; ++r) {
      // perturb the start so the compiler cannot hoist the loop
      const size_t s = static_cast<size_t>(r) & 7;
      found += merge_loop(A.data() + s, A.data() + A.size(), B.data(), B.data() + B.size(), &iters);
    }
    const double dt = omp_get_wtime() - t0;
    std::printf("merge_ns_per_iter,%d,%.4f,ns\n", t, 1e9 * dt * t / static_cast<double>(iters));
    if (found == 42) std::printf("#\n");
  }

  // Bitmap probes: 1 Mi vertices (128 KiB bitmap), random probe lists.
  {
    const uint32_t nv = 1u << 20;
    std::vector<uint64_t> bits(nv / 64, 0);
    for (uint32_t i = 0; i < nv; i += 7) bits[i >> 6] |= uint64_t(1) << (i & 63);
    std::vector<uint32_t> probes(1 << 16);
    std::uniform_int_distribution<uint32_t> d(0, nv - 1);
    for (auto& x : probes) x = d(rng);
    std::sort(probes.begin(), probes.end());  // out-lists are sorted
    for (int t : threads) {
      omp_set_num_threads(t);
      uint64_t hits = 0, count = 0;
      const int reps = 2000;
      const double t0 = omp_get_wtime();
#pragma omp parallel for schedule(static) reduction(+ : hits, count)
      for (int r = 0; r < reps * t; ++r) {
        uint64_t h = 0;
        for (uint32_t w : probes) h += (bits[w >> 6] >> (w & 63)) & 1;
        hits += h + (static_cast<uint64_t>(r) & 1);
        count += probes.size();
      }
      const double dt = omp_get_wtime() - t0;
      std::printf("bitmap_ns_per_probe,%d,%.4f,ns\n", t, 1e9 * dt * t / static_cast<double>(count));
      if (hits == 42) std::printf("#\n");
    }
  }
  return 0;
}
