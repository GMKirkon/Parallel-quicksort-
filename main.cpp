#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <oneapi/tbb/global_control.h>
#include <oneapi/tbb/parallel_for.h>
#include <oneapi/tbb/parallel_invoke.h>
#include <oneapi/tbb/task_group.h>

#include "util.h"


template<class T>
struct partition_result {
    T *mid_lo;
    T *mid_hi;
};

enum class partition_policy {
    seq_partition,
    std_partition,
    parallel
};

enum class pivot_policy {
    random,
    median_3_random
};

enum class recursion_policy {
    sequential,
    parallel_two,
    parallel_one
};

enum class scan_policy {
    sequential,
    parallel
};


//dest[i] = init + sum_{k < i} in[k]
template<class InputIt, class OutputIt, class T>
void exclusive_scan_parallel(InputIt first, InputIt last, OutputIt dest, T init) {
    auto n = static_cast<size_t>(last - first);

    const size_t SMALL_THRESHOLD = 256;
    if (n <= SMALL_THRESHOLD) {
        std::exclusive_scan(first, last, dest, init);
        return;
    }

    const size_t BLOCK = 256;
    const size_t num_blocks = (n + BLOCK - 1) / BLOCK;

    std::vector<T> block_sums(num_blocks);

    // per-block exclusive scan with local init = 0
    tbb::parallel_for(size_t(0), num_blocks, [&](size_t b) {
        size_t start = b * BLOCK;
        size_t end = std::min(start + BLOCK, n);

        auto in_it = first + start;
        auto out_it = dest + start;

        T sum{};
        for (size_t i = start; i < end; ++i, ++in_it, ++out_it) {
            *out_it = sum;
            sum += *in_it;
        }
        block_sums[b] = sum;
    });

    // prefix over block_sums to get per-block offsets (include init)
    std::vector<T> block_offsets(num_blocks);
    T carry = init;
    for (size_t b = 0; b < num_blocks; ++b) {
        block_offsets[b] = carry;
        carry += block_sums[b];
    }

    // add block offset to each element in dest
    tbb::parallel_for(size_t(0), num_blocks, [&](size_t b) {
        size_t start = b * BLOCK;
        size_t end = std::min(start + BLOCK, n);

        auto out_it = dest + start;
        T add = block_offsets[b];
        for (size_t i = start; i < end; ++i, ++out_it) {
            *out_it += add;
        }
    });
}

template<scan_policy SP, class InputIt, class OutputIt, class T>
void exclusive_scan_custom(InputIt first, InputIt last, OutputIt dest, T init) {
    if constexpr (SP == scan_policy::sequential) {
        std::exclusive_scan(first, last, dest, init);
    } else {
        exclusive_scan_parallel(first, last, dest, init);
    }
}


template<pivot_policy PP, class T>
size_t choose_pivot_index(T *lo, T *hi, uint64_t global_seed) {
    auto n = static_cast<size_t>(hi - lo);

    uint64_t state = global_seed;
    state ^= reinterpret_cast<std::uintptr_t>(lo);
    state ^= (static_cast<uint64_t>(n) << 32);

    auto next = [&]() {
        state = splitmix64(state);
        return state;
    };

    if constexpr (PP == pivot_policy::random) {
        return static_cast<size_t>(next() % n);
    } else {
        auto i1 = static_cast<size_t>(next() % n);
        auto i2 = static_cast<size_t>(next() % n);
        auto i3 = static_cast<size_t>(next() % n);
        return median3_index(lo, i1, i2, i3);
    }
}


template<class T>
static size_t seq_partition_impl(T *lo, T *hi) {
    T pivot = *(hi - 1);
    T *i = lo;
    std::vector<T> copy_helper(hi - lo);
    int cnt_less_equal = 0;
    for (T *j = lo; j < hi - 1; ++j) {
        if (*j <= pivot) {
            ++cnt_less_equal;
        }
    }
    int lptr = 0;
    int rptr = cnt_less_equal + 1;
    for (T* j = lo; j < hi - 1; ++j) {
        if (*j <= pivot) {
            copy_helper[lptr++] = *j;
        } else {
            copy_helper[rptr++] = *j;
        }
    }
    copy_helper[lptr] = pivot;
    std::copy(copy_helper.begin(), copy_helper.end(), lo);

    //impl above is significantly better than below:
    //btw, current naive impl is 5s vs 7s for std::sort.
    //this naive partition is significantly better than std::partition.
    /*
    T pivot = *(hi - 1);
    T *i = lo;
    for (T *j = lo; j < hi - 1; ++j) {
        if (*j <= pivot) {
            std::swap(*i, *j);
            ++i;
        }
    }
    std::swap(*i, *(hi - 1));
    return static_cast<size_t>(i - lo);
    */
    return lptr;
}

template<class T, pivot_policy PV>
partition_result<T> partition_seq_partition(T *lo, T *hi, uint64_t seed) {
    auto n = static_cast<size_t>(hi - lo);
    if (n <= 1) {
        return {hi, hi};
    }

    size_t p_index = choose_pivot_index<PV>(lo, hi, seed);
    std::swap(lo[p_index], *(hi - 1));
    size_t p = seq_partition_impl(lo, hi);
    T *pivot_pos = lo + p;

    return {pivot_pos, pivot_pos + 1};
}

template<class T, pivot_policy PV>
partition_result<T> partition_std_partition(T *lo, T *hi, uint64_t seed) {
    auto n = static_cast<size_t>(hi - lo);
    if (n <= 1) {
        return {hi, hi};
    }

    size_t p_index = choose_pivot_index<PV>(lo, hi, seed);
    const T pivot = lo[p_index];

    T *mid = std::partition(lo, hi, [&](const T &v) {
        return v <= pivot;
    });

    return {mid, mid};
}

template<class T, pivot_policy PV, scan_policy SP>
partition_result<T> partition_parallel(T *lo, T *hi, uint64_t seed) {
    auto n = static_cast<size_t>(hi - lo);
    if (n <= 1) {
        return {hi, hi};
    }

    size_t p_index = choose_pivot_index<PV>(lo, hi, seed);
    std::swap(lo[p_index], *(hi - 1));
    T pivot = *(hi - 1);

    const size_t n0 = n - 1;
    static constexpr size_t BLOCK = 1u << 16;
    const size_t num_blocks = (n0 + BLOCK - 1) / BLOCK;

    std::vector<size_t> left_counts(num_blocks);
    std::vector<size_t> block_sizes(num_blocks);

    tbb::parallel_for(size_t(0), num_blocks, [&](size_t b) {
        const size_t start = b * BLOCK;
        const size_t end = std::min(start + BLOCK, n0);
        block_sizes[b] = end - start;
        left_counts[b] = std::count_if(lo + start, lo + end,
                                       [&](const T &x) { return x <= pivot; });
    });

    // left_offsets = exclusive scan of left_counts
    std::vector<size_t> left_offsets(num_blocks);
    exclusive_scan_custom<SP>(
            left_counts.begin(), left_counts.end(),
            left_offsets.begin(), size_t{0});

    size_t left_total = 0;
    if (!left_counts.empty()) {
        left_total = left_offsets.back() + left_counts.back();
    }
    size_t right_start = left_total + 1;

    // right_sizes per block
    std::vector<size_t> right_sizes(num_blocks);
    tbb::parallel_for(size_t(0), num_blocks, [&](size_t b) {
        right_sizes[b] = block_sizes[b] - left_counts[b];
    });

    // right_offsets = exclusive scan of right_sizes with init = right_start
    std::vector<size_t> right_offsets(num_blocks);
    exclusive_scan_custom<SP>(
            right_sizes.begin(), right_sizes.end(),
            right_offsets.begin(), right_start);

    std::vector<T> tmp(n);

    tbb::parallel_for(size_t(0), num_blocks, [&](size_t b) {
        const size_t start = b * BLOCK;
        const size_t end = std::min(start + BLOCK, n0);

        size_t lp = left_offsets[b];
        size_t rp = right_offsets[b];

        for (size_t i = start; i < end; ++i) {
            T v = lo[i];
            if (v <= pivot) {
                tmp[lp++] = v;
            } else {
                tmp[rp++] = v;
            }
        }
    });

    tmp[left_total] = pivot;

    static constexpr size_t COPY_BLOCK = (size_t(1) << 16);

    if (n <= COPY_BLOCK) {
        std::copy(tmp.begin(), tmp.begin() + n, lo);
    } else {
        const size_t copy_blocks = (n + COPY_BLOCK - 1) / COPY_BLOCK;
        tbb::parallel_for(size_t(0), copy_blocks, [&](size_t b) {
            const size_t start = b * COPY_BLOCK;
            const size_t end = std::min(start + COPY_BLOCK, n);
            std::copy(tmp.begin() + start, tmp.begin() + end, lo + start);
        });
    }

    T *mid = lo + left_total;
    return {mid, mid + 1};
}


template<partition_policy PP, pivot_policy PV, scan_policy SP, class T>
partition_result<T> partition_dispatch(T *lo, T *hi, uint64_t seed) {
    if constexpr (PP == partition_policy::seq_partition) {
        return partition_seq_partition<T, PV>(lo, hi, seed);
    } else if constexpr (PP == partition_policy::std_partition) {
        return partition_std_partition<T, PV>(lo, hi, seed);
    } else {
        return partition_parallel<T, PV, SP>(lo, hi, seed);
    }
}


template<partition_policy PP, pivot_policy PV, recursion_policy RP, scan_policy SP, class T>
void quicksort_impl(T *lo, T *hi, uint64_t seed) {
    std::ptrdiff_t n = hi - lo;

    static constexpr size_t SEQ_CUTOFF = 128;
    if (static_cast<size_t>(n) <= SEQ_CUTOFF) {
        std::sort(lo, hi);
        return;
    }

    partition_result<T> part = partition_dispatch<PP, PV, SP>(lo, hi, seed);
    T *left_lo = lo;
    T *left_hi = part.mid_lo;
    T *right_lo = part.mid_hi;
    T *right_hi = hi;

    if constexpr (RP == recursion_policy::sequential) {
        quicksort_impl<PP, PV, RP, SP>(left_lo, left_hi, seed + 1);
        quicksort_impl<PP, PV, RP, SP>(right_lo, right_hi, seed + 2);
    } else if constexpr (RP == recursion_policy::parallel_two) {
        tbb::parallel_invoke(
                [=] { quicksort_impl<PP, PV, RP, SP>(left_lo, left_hi, seed + 1); },
                [=] { quicksort_impl<PP, PV, RP, SP>(right_lo, right_hi, seed + 2); });
    } else {
        std::ptrdiff_t left_n = left_hi - left_lo;
        std::ptrdiff_t right_n = right_hi - right_lo;
        tbb::task_group tg;
        if (left_n < right_n) {
            tg.run([=] { quicksort_impl<PP, PV, RP, SP>(left_lo, left_hi, seed + 1); });
            quicksort_impl<PP, PV, RP, SP>(right_lo, right_hi, seed + 2);
        } else {
            tg.run([=] { quicksort_impl<PP, PV, RP, SP>(right_lo, right_hi, seed + 1); });
            quicksort_impl<PP, PV, RP, SP>(left_lo, left_hi, seed + 2);
        }
        tg.wait();
    }
}


template<partition_policy PP, pivot_policy PV, recursion_policy RP, scan_policy SP>
bool check_variant_once(const std::vector<int> &in) {
    std::vector<int> a = in;
    std::vector<int> ref = in;
    std::sort(ref.begin(), ref.end());

    quicksort_impl<PP, PV, RP, SP>(a.data(), a.data() + a.size(), 123456789ULL);
    return a == ref;
}

static bool run_correctness_tests() {
    auto test_all = [](const std::vector<int> &v) {
        bool ok = true;
        ok &= check_variant_once<partition_policy::seq_partition, pivot_policy::random, recursion_policy::sequential, scan_policy::sequential>(v);
        ok &= check_variant_once<partition_policy::seq_partition, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::sequential>(v);
        ok &= check_variant_once<partition_policy::std_partition, pivot_policy::random, recursion_policy::sequential, scan_policy::sequential>(v);
        ok &= check_variant_once<partition_policy::std_partition, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::sequential>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::sequential, scan_policy::sequential>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::sequential, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::sequential>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::parallel_two, scan_policy::sequential>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::parallel_one, scan_policy::sequential>(v);
        ok &= check_variant_once<partition_policy::seq_partition, pivot_policy::random, recursion_policy::sequential, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::seq_partition, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::std_partition, pivot_policy::random, recursion_policy::sequential, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::std_partition, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::sequential, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::sequential, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::parallel_two, scan_policy::parallel>(v);
        ok &= check_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::parallel_one, scan_policy::parallel>(v);
        return ok;
    };

    if (!test_all({})) return false;
    if (!test_all({1})) return false;
    if (!test_all({5, 4, 3, 2, 1})) return false;
    if (!test_all({1, 2, 3, 4, 5})) return false;
    if (!test_all({239, 239, 239, 239, 239, 239})) return false;
    if (!test_all({0, -239, 239, -239, 0, 239, -239, 0, 239})) return false;
    if (!test_all({std::numeric_limits<int>::min(), 0,
                   std::numeric_limits<int>::max(), -179, 179})) return false;

    std::mt19937_64 rng(239);
    std::uniform_int_distribution<int> dist(-1000, 1000);
    for (int t = 0; t < 100; ++t) {
        int n = 50 + t * 239;
        std::vector<int> v(n);
        for (auto &x: v) {
            x = dist(rng);
        }
        if (!test_all(v)) {
            return false;
        }
    }
    return true;
}


struct Stats {
    std::vector<double> times;
    [[nodiscard]] double avg() const {
        if (times.empty()) return 0.0;
        double s = 0.0;
        for (double x: times) s += x;
        return s / times.size();
    }
};

struct config {
    size_t n = 100'000'000;
    int runs = 5;
    int threads = 4;
    uint64_t seed0 = 239ULL;
};

template<partition_policy PP, pivot_policy PV, recursion_policy RP, scan_policy SP>
void run_variant_once(const std::vector<int> &base,
                      const std::vector<int> &ref,
                      uint64_t seed,
                      int threads,
                      Stats &stats) {
    std::vector<int> v = base;

    constexpr auto pp_name = (PP == partition_policy::parallel ? "ParallelPart" : (PP == partition_policy::std_partition ? "StdPart" : "SeqPart"));
    constexpr auto pv_name = (PV == pivot_policy::random ? "random" : "Med3");
    constexpr auto rp_name = (RP == recursion_policy::sequential ? "Seq" : (RP == recursion_policy::parallel_two ? "ParTwo" : "ParOne"));
    constexpr auto sp_name = (SP == scan_policy::sequential ? "ScanSeq" : "ScanPar");

    std::cout << "Starting run variant " << pp_name << ' ' << pv_name << ' ' << rp_name << ' ' << sp_name << "\n";

    constexpr bool uses_tbb = (PP == partition_policy::parallel) || (RP != recursion_policy::sequential);

    auto start = std::chrono::steady_clock::now();
    if constexpr (uses_tbb) {
        tbb::global_control ctrl(tbb::global_control::max_allowed_parallelism, threads);
        quicksort_impl<PP, PV, RP, SP>(v.data(), v.data() + v.size(), seed);
    } else {
        quicksort_impl<PP, PV, RP, SP>(v.data(), v.data() + v.size(), seed);
    }
    auto finish = std::chrono::steady_clock::now();

    double dt = std::chrono::duration<double>(finish - start).count();
    stats.times.push_back(dt);
    std::cout << "  time: " << dt << " s\n";

    if (v != ref) {
        std::cerr << "ERROR: variant produced incorrect result\n";
        std::exit(1);
    }
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (!run_correctness_tests()) {
        std::cerr << "CORRECTNESS TESTS FAILED\n";
        return 2;
    }
    std::cout << "CORRECTNESS Tests: OK\n";

    config cfg{};
    std::cout << "Benchmark settings:\n" << "  N=" << cfg.n << ", runs=" << cfg.runs << ", threads=" << cfg.threads << "\n";

    Stats std_sort_stats;

    Stats seq_rand_seq_scanseq, seq_rand_seq_scanpar;
    Stats seq_rand_par2_scanseq, seq_rand_par2_scanpar;
    Stats seq_rand_par1_scanseq, seq_rand_par1_scanpar;

    Stats seq_med3_seq_scanseq, seq_med3_seq_scanpar;
    Stats seq_med3_par2_scanseq, seq_med3_par2_scanpar;
    Stats seq_med3_par1_scanseq, seq_med3_par1_scanpar;

    Stats stdp_rand_seq_scanseq, stdp_rand_seq_scanpar;
    Stats stdp_rand_par2_scanseq, stdp_rand_par2_scanpar;
    Stats stdp_rand_par1_scanseq, stdp_rand_par1_scanpar;

    Stats stdp_med3_seq_scanseq, stdp_med3_seq_scanpar;
    Stats stdp_med3_par2_scanseq, stdp_med3_par2_scanpar;
    Stats stdp_med3_par1_scanseq, stdp_med3_par1_scanpar;

    Stats par_rand_seq_scanseq, par_rand_seq_scanpar;
    Stats par_rand_par2_scanseq, par_rand_par2_scanpar;
    Stats par_rand_par1_scanseq, par_rand_par1_scanpar;

    Stats par_med3_seq_scanseq, par_med3_seq_scanpar;
    Stats par_med3_par2_scanseq, par_med3_par2_scanpar;
    Stats par_med3_par1_scanseq, par_med3_par1_scanpar;

    std::vector<int> base(cfg.n), ref(cfg.n);

    for (int run = 0; run < cfg.runs; ++run) {
        uint64_t run_seed = cfg.seed0 +
                                 static_cast<uint64_t>(run) * 239ULL + 3439ULL;
        fill_random(base, run_seed);

        ref = base;
        auto s0 = std::chrono::steady_clock::now();
        std::sort(ref.begin(), ref.end());
        auto s1 = std::chrono::steady_clock::now();
        double t_std = std::chrono::duration<double>(s1 - s0).count();
        std_sort_stats.times.push_back(t_std);

        std::cout << "\nRun " << (run + 1) << "/" << cfg.runs
                  << " : std::sort = " << t_std << " s\n";

        run_variant_once<partition_policy::seq_partition, pivot_policy::random, recursion_policy::sequential, scan_policy::sequential>(base, ref, run_seed, cfg.threads, seq_rand_seq_scanseq);
        run_variant_once<partition_policy::seq_partition, pivot_policy::random, recursion_policy::sequential, scan_policy::parallel>(base, ref, run_seed, cfg.threads, seq_rand_seq_scanpar);
        run_variant_once<partition_policy::seq_partition, pivot_policy::random, recursion_policy::parallel_two, scan_policy::sequential>(base, ref, run_seed, cfg.threads, seq_rand_par2_scanseq);
        run_variant_once<partition_policy::seq_partition, pivot_policy::random, recursion_policy::parallel_two, scan_policy::parallel>(base, ref, run_seed, cfg.threads, seq_rand_par2_scanpar);
        run_variant_once<partition_policy::seq_partition, pivot_policy::random, recursion_policy::parallel_one, scan_policy::sequential>(base, ref, run_seed, cfg.threads, seq_rand_par1_scanseq);
        run_variant_once<partition_policy::seq_partition, pivot_policy::random, recursion_policy::parallel_one, scan_policy::parallel>(base, ref, run_seed, cfg.threads, seq_rand_par1_scanpar);
        run_variant_once<partition_policy::seq_partition, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::sequential>(base, ref, run_seed, cfg.threads, seq_med3_seq_scanseq);
        run_variant_once<partition_policy::seq_partition, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::parallel>(base, ref, run_seed, cfg.threads, seq_med3_seq_scanpar);
        run_variant_once<partition_policy::seq_partition, pivot_policy::median_3_random, recursion_policy::parallel_two, scan_policy::sequential>(base, ref, run_seed, cfg.threads, seq_med3_par2_scanseq);
        run_variant_once<partition_policy::seq_partition, pivot_policy::median_3_random, recursion_policy::parallel_two, scan_policy::parallel>(base, ref, run_seed, cfg.threads, seq_med3_par2_scanpar);
        run_variant_once<partition_policy::seq_partition, pivot_policy::median_3_random, recursion_policy::parallel_one, scan_policy::sequential>(base, ref, run_seed, cfg.threads, seq_med3_par1_scanseq);
        run_variant_once<partition_policy::seq_partition, pivot_policy::median_3_random, recursion_policy::parallel_one, scan_policy::parallel>(base, ref, run_seed, cfg.threads, seq_med3_par1_scanpar);
        run_variant_once<partition_policy::std_partition, pivot_policy::random, recursion_policy::sequential, scan_policy::sequential>(base, ref, run_seed, cfg.threads, stdp_rand_seq_scanseq);
        run_variant_once<partition_policy::std_partition, pivot_policy::random, recursion_policy::sequential, scan_policy::parallel>(base, ref, run_seed, cfg.threads, stdp_rand_seq_scanpar);
        run_variant_once<partition_policy::std_partition, pivot_policy::random, recursion_policy::parallel_two, scan_policy::sequential>(base, ref, run_seed, cfg.threads, stdp_rand_par2_scanseq);
        run_variant_once<partition_policy::std_partition, pivot_policy::random, recursion_policy::parallel_two, scan_policy::parallel>(base, ref, run_seed, cfg.threads, stdp_rand_par2_scanpar);
        run_variant_once<partition_policy::std_partition, pivot_policy::random, recursion_policy::parallel_one, scan_policy::sequential>(base, ref, run_seed, cfg.threads, stdp_rand_par1_scanseq);
        run_variant_once<partition_policy::std_partition, pivot_policy::random, recursion_policy::parallel_one, scan_policy::parallel>(base, ref, run_seed, cfg.threads, stdp_rand_par1_scanpar);
        run_variant_once<partition_policy::std_partition, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::sequential>(base, ref, run_seed, cfg.threads, stdp_med3_seq_scanseq);
        run_variant_once<partition_policy::std_partition, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::parallel>(base, ref, run_seed, cfg.threads, stdp_med3_seq_scanpar);
        run_variant_once<partition_policy::std_partition, pivot_policy::median_3_random, recursion_policy::parallel_two, scan_policy::sequential>(base, ref, run_seed, cfg.threads, stdp_med3_par2_scanseq);
        run_variant_once<partition_policy::std_partition, pivot_policy::median_3_random, recursion_policy::parallel_two, scan_policy::parallel>(base, ref, run_seed, cfg.threads, stdp_med3_par2_scanpar);
        run_variant_once<partition_policy::std_partition, pivot_policy::median_3_random, recursion_policy::parallel_one, scan_policy::sequential>(base, ref, run_seed, cfg.threads, stdp_med3_par1_scanseq);
        run_variant_once<partition_policy::std_partition, pivot_policy::median_3_random, recursion_policy::parallel_one, scan_policy::parallel>(base, ref, run_seed, cfg.threads, stdp_med3_par1_scanpar);
        run_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::sequential, scan_policy::sequential>(base, ref, run_seed, cfg.threads, par_rand_seq_scanseq);
        run_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::sequential, scan_policy::parallel>(base, ref, run_seed, cfg.threads, par_rand_seq_scanpar);
        run_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::parallel_two, scan_policy::sequential>(base, ref, run_seed, cfg.threads, par_rand_par2_scanseq);
        run_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::parallel_two, scan_policy::parallel>(base, ref, run_seed, cfg.threads, par_rand_par2_scanpar);
        run_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::parallel_one, scan_policy::sequential>(base, ref, run_seed, cfg.threads, par_rand_par1_scanseq);
        run_variant_once<partition_policy::parallel, pivot_policy::random, recursion_policy::parallel_one, scan_policy::parallel>(base, ref, run_seed, cfg.threads, par_rand_par1_scanpar);
        run_variant_once<partition_policy::parallel, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::sequential>(base, ref, run_seed, cfg.threads, par_med3_seq_scanseq);
        run_variant_once<partition_policy::parallel, pivot_policy::median_3_random, recursion_policy::sequential, scan_policy::parallel>(base, ref, run_seed, cfg.threads, par_med3_seq_scanpar);
        run_variant_once<partition_policy::parallel, pivot_policy::median_3_random, recursion_policy::parallel_two, scan_policy::sequential>(base, ref, run_seed, cfg.threads, par_med3_par2_scanseq);
        run_variant_once<partition_policy::parallel, pivot_policy::median_3_random, recursion_policy::parallel_two, scan_policy::parallel>(base, ref, run_seed, cfg.threads, par_med3_par2_scanpar);
        run_variant_once<partition_policy::parallel, pivot_policy::median_3_random, recursion_policy::parallel_one, scan_policy::sequential>(base, ref, run_seed, cfg.threads, par_med3_par1_scanseq);
        run_variant_once<partition_policy::parallel, pivot_policy::median_3_random, recursion_policy::parallel_one, scan_policy::parallel>(base, ref, run_seed, cfg.threads, par_med3_par1_scanpar);
    }

    double baseline = seq_rand_seq_scanseq.avg();
    double std_avg = std_sort_stats.avg();

    std::cout << "\nAverage over " << cfg.runs << " runs:\n";
    std::cout << "  std::sort: " << std_avg << " s\n";
    std::cout << "  baseline (seq_partition + random + Seq + ScanSeq): " << baseline << " s\n\n";

    auto print_variant = [&](const char *name, const Stats &st) {
        double t = st.avg();
        if (t <= 0.0) {
            std::cout << "  " << name << " : n/a\n";
            return;
        }
        double speedup_vs_baseline = baseline / t;
        double speedup_vs_std = std_avg / t;
        std::cout << "  " << name << " : " << t << " s" << "   (x" << speedup_vs_baseline << " vs baseline, x" << speedup_vs_std << " vs std::sort)\n";
    };

    print_variant("seq_partition + random + Seq + ScanSeq", seq_rand_seq_scanseq);
    print_variant("seq_partition + random + Seq + ScanPar", seq_rand_seq_scanpar);
    print_variant("seq_partition + random + ParTwo + ScanSeq", seq_rand_par2_scanseq);
    print_variant("seq_partition + random + ParTwo + ScanPar", seq_rand_par2_scanpar);
    print_variant("seq_partition + random + ParOne + ScanSeq", seq_rand_par1_scanseq);
    print_variant("seq_partition + random + ParOne + ScanPar", seq_rand_par1_scanpar);

    print_variant("seq_partition + Med3 + Seq + ScanSeq", seq_med3_seq_scanseq);
    print_variant("seq_partition + Med3 + Seq + ScanPar", seq_med3_seq_scanpar);
    print_variant("seq_partition + Med3 + ParTwo + ScanSeq", seq_med3_par2_scanseq);
    print_variant("seq_partition + Med3 + ParTwo + ScanPar", seq_med3_par2_scanpar);
    print_variant("seq_partition + Med3 + ParOne + ScanSeq", seq_med3_par1_scanseq);
    print_variant("seq_partition + Med3 + ParOne + ScanPar", seq_med3_par1_scanpar);

    print_variant("std_partition + random + Seq + ScanSeq", stdp_rand_seq_scanseq);
    print_variant("std_partition + random + Seq + ScanPar", stdp_rand_seq_scanpar);
    print_variant("std_partition + random + ParTwo + ScanSeq", stdp_rand_par2_scanseq);
    print_variant("std_partition + random + ParTwo + ScanPar", stdp_rand_par2_scanpar);
    print_variant("std_partition + random + ParOne + ScanSeq", stdp_rand_par1_scanseq);
    print_variant("std_partition + random + ParOne + ScanPar", stdp_rand_par1_scanpar);

    print_variant("std_partition + Med3 + Seq + ScanSeq", stdp_med3_seq_scanseq);
    print_variant("std_partition + Med3 + Seq + ScanPar", stdp_med3_seq_scanpar);
    print_variant("std_partition + Med3 + ParTwo + ScanSeq", stdp_med3_par2_scanseq);
    print_variant("std_partition + Med3 + ParTwo + ScanPar", stdp_med3_par2_scanpar);
    print_variant("std_partition + Med3 + ParOne + ScanSeq", stdp_med3_par1_scanseq);
    print_variant("std_partition + Med3 + ParOne + ScanPar", stdp_med3_par1_scanpar);

    print_variant("ParallelPart + random + Seq + ScanSeq", par_rand_seq_scanseq);
    print_variant("ParallelPart + random + Seq + ScanPar", par_rand_seq_scanpar);
    print_variant("ParallelPart + random + ParTwo + ScanSeq", par_rand_par2_scanseq);
    print_variant("ParallelPart + random + ParTwo + ScanPar", par_rand_par2_scanpar);
    print_variant("ParallelPart + random + ParOne + ScanSeq", par_rand_par1_scanseq);
    print_variant("ParallelPart + random + ParOne + ScanPar", par_rand_par1_scanpar);

    print_variant("ParallelPart + Med3 + Seq + ScanSeq", par_med3_seq_scanseq);
    print_variant("ParallelPart + Med3 + Seq + ScanPar", par_med3_seq_scanpar);
    print_variant("ParallelPart + Med3 + ParTwo + ScanSeq", par_med3_par2_scanseq);
    print_variant("ParallelPart + Med3 + ParTwo + ScanPar", par_med3_par2_scanpar);
    print_variant("ParallelPart + Med3 + ParOne + ScanSeq", par_med3_par1_scanseq);
    print_variant("ParallelPart + Med3 + ParOne + ScanPar", par_med3_par1_scanpar);

    return 0;
}
