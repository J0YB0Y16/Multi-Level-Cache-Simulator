#pragma once

#include "CacheLine.hpp"

#include <cstdint>
#include <vector>

enum class ReplacementPolicy {
    LRU,
    FIFO
};

enum class WritePolicy {
    WriteBack,
    WriteThrough
};

struct CacheConfig {
    uint64_t sizeBytes = 0;
    uint64_t blockSize = 0;
    uint64_t associativity = 0;
    ReplacementPolicy replacement = ReplacementPolicy::LRU;
};

class Cache {
public:
    explicit Cache(const CacheConfig& config);

    bool access(uint64_t blockNumber);
    bool contains(uint64_t blockNumber) const;
    bool markDirty(uint64_t blockNumber);
    bool invalidate(uint64_t blockNumber);
    EvictedLine insert(uint64_t blockNumber, bool dirty);

    uint64_t getBlockSize() const;
    uint64_t getNumSets() const;

private:
    CacheConfig config_;
    uint64_t numSets_;
    uint64_t clock_ = 0;
    std::vector<std::vector<CacheLine>> sets_;

    uint64_t setIndex(uint64_t blockNumber) const;
    uint64_t tagOf(uint64_t blockNumber) const;
    int findWay(uint64_t blockNumber) const;
    int chooseVictim(uint64_t setIndex) const;
};
