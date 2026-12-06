#pragma once

#include "Cache.hpp"
#include "CacheStats.hpp"

#include <cstdint>
#include <string>

class CacheSimulator {
public:
    CacheSimulator(const CacheConfig& l1Config,
                   const CacheConfig& l2Config,
                   WritePolicy writePolicy);

    void read(uint64_t address);
    void write(uint64_t address);
    void process(char operation, uint64_t address);
    void printStats() const;

private:
    Cache l1_;
    Cache l2_;
    WritePolicy writePolicy_;

    CacheStats l1Stats_;
    CacheStats l2Stats_;

    uint64_t memoryReads_ = 0;
    uint64_t memoryWrites_ = 0;

    uint64_t blockNumber(uint64_t address) const;
    void fetchIntoL2(uint64_t blockNumber);
    void insertIntoL1(uint64_t blockNumber, bool dirty);
    void writeBackToL2(uint64_t blockNumber);
    void writeThrough(uint64_t blockNumber);
    void handleL2Eviction(const EvictedLine& evicted);
};
