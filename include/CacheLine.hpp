#pragma once

#include <cstdint>

struct CacheLine {
    bool valid = false;
    bool dirty = false;
    uint64_t tag = 0;
    uint64_t lastUsed = 0;
    uint64_t insertedAt = 0;
};

struct EvictedLine {
    bool valid = false;
    bool dirty = false;
    uint64_t blockNumber = 0;
};
