#pragma once

#include <cstdint>

struct CacheStats {
    uint64_t accesses = 0;
    uint64_t hits = 0;
    uint64_t misses = 0;
    uint64_t evictions = 0;

    double hitRate() const {
        return accesses == 0 ? 0.0
                             : 100.0 * static_cast<double>(hits) / accesses;
    }
};
