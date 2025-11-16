#pragma once
#include <limits>
#include <numeric>
#include <random>
#include <vector>

inline void fill_random(std::vector<int> &v, uint64_t seed) {
    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<int> dist(std::numeric_limits<int>::min(),
                                            std::numeric_limits<int>::max());
    for (auto &x: v) {
        x = dist(rng);
    }
}

inline uint64_t splitmix64(uint64_t x) {
    x += 0x2392392392392392ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    x = x ^ (x >> 31);
    return x;
}

template<class T>
size_t median3_index(const T *base, size_t i1, size_t i2, size_t i3) {
    const T &a = base[i1];
    const T &b = base[i2];
    const T &c = base[i3];
    if (a < b) {
        if (b < c) return i2;
        else if (a < c)
            return i3;
        else
            return i1;
    } else {
        if (a < c) return i1;
        else if (b < c)
            return i3;
        else
            return i2;
    }
}
