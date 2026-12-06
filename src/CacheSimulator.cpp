#include "CacheSimulator.hpp"

#include <iomanip>
#include <iostream>
#include <stdexcept>

CacheSimulator::CacheSimulator(const CacheConfig& l1Config,
                               const CacheConfig& l2Config,
                               WritePolicy writePolicy)
    : l1_(l1Config), l2_(l2Config), writePolicy_(writePolicy) {
    if (l1Config.blockSize != l2Config.blockSize) {
        throw std::invalid_argument(
            "L1 and L2 must use the same block size in this version");
    }
}

uint64_t CacheSimulator::blockNumber(uint64_t address) const {
    return address / l1_.getBlockSize();
}

void CacheSimulator::handleL2Eviction(const EvictedLine& evicted) {
    if (!evicted.valid) {
        return;
    }

    const bool l1WasDirty = l1_.invalidate(evicted.blockNumber);
    if (evicted.dirty || l1WasDirty) {
        ++memoryWrites_;
    }
}

void CacheSimulator::fetchIntoL2(uint64_t block) {
    ++l2Stats_.accesses;

    if (l2_.access(block)) {
        ++l2Stats_.hits;
        return;
    }

    ++l2Stats_.misses;
    ++memoryReads_;

    const EvictedLine evicted = l2_.insert(block, false);
    if (evicted.valid) {
        ++l2Stats_.evictions;
        handleL2Eviction(evicted);
    }
}

void CacheSimulator::writeBackToL2(uint64_t block) {
    ++l2Stats_.accesses;

    if (l2_.access(block)) {
        ++l2Stats_.hits;
        l2_.markDirty(block);
        return;
    }

    ++l2Stats_.misses;
    const EvictedLine evicted = l2_.insert(block, true);
    if (evicted.valid) {
        ++l2Stats_.evictions;
        handleL2Eviction(evicted);
    }
}

void CacheSimulator::writeThrough(uint64_t block) {
    ++l2Stats_.accesses;

    if (l2_.access(block)) {
        ++l2Stats_.hits;
    } else {
        ++l2Stats_.misses;
        const EvictedLine evicted = l2_.insert(block, false);
        if (evicted.valid) {
            ++l2Stats_.evictions;
            handleL2Eviction(evicted);
        }
    }

    ++memoryWrites_;
}

void CacheSimulator::insertIntoL1(uint64_t block, bool dirty) {
    const EvictedLine evicted = l1_.insert(block, dirty);
    if (!evicted.valid) {
        return;
    }

    ++l1Stats_.evictions;
    if (evicted.dirty && writePolicy_ == WritePolicy::WriteBack) {
        writeBackToL2(evicted.blockNumber);
    }
}

void CacheSimulator::read(uint64_t address) {
    process('R', address);
}

void CacheSimulator::write(uint64_t address) {
    process('W', address);
}

void CacheSimulator::process(char operation, uint64_t address) {
    if (operation != 'R' && operation != 'W' &&
        operation != 'r' && operation != 'w') {
        throw std::invalid_argument("Trace operation must be R or W");
    }

    const bool isWrite = operation == 'W' || operation == 'w';
    const uint64_t block = blockNumber(address);

    ++l1Stats_.accesses;

    if (l1_.access(block)) {
        ++l1Stats_.hits;

        if (isWrite) {
            if (writePolicy_ == WritePolicy::WriteBack) {
                l1_.markDirty(block);
            } else {
                writeThrough(block);
            }
        }
        return;
    }

    ++l1Stats_.misses;
    fetchIntoL2(block);

    const bool dirty = isWrite && writePolicy_ == WritePolicy::WriteBack;
    insertIntoL1(block, dirty);

    if (isWrite && writePolicy_ == WritePolicy::WriteThrough) {
        writeThrough(block);
    }
}

void CacheSimulator::printStats() const {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n========== CACHE SIMULATION ==========\n";

    std::cout << "\nL1 Cache\n"
              << "Accesses:  " << l1Stats_.accesses << '\n'
              << "Hits:      " << l1Stats_.hits << '\n'
              << "Misses:    " << l1Stats_.misses << '\n'
              << "Evictions: " << l1Stats_.evictions << '\n'
              << "Hit rate:  " << l1Stats_.hitRate() << "%\n";

    std::cout << "\nL2 Cache\n"
              << "Accesses:  " << l2Stats_.accesses << '\n'
              << "Hits:      " << l2Stats_.hits << '\n'
              << "Misses:    " << l2Stats_.misses << '\n'
              << "Evictions: " << l2Stats_.evictions << '\n'
              << "Hit rate:  " << l2Stats_.hitRate() << "%\n";

    std::cout << "\nMain Memory\n"
              << "Reads:     " << memoryReads_ << '\n'
              << "Writes:    " << memoryWrites_ << '\n';

    std::cout << "\n======================================\n";
}
