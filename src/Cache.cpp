#include "Cache.hpp"

#include <limits>
#include <stdexcept>

Cache::Cache(const CacheConfig& config)
    : config_(config), numSets_(0) {
    if (config_.sizeBytes == 0 || config_.blockSize == 0 ||
        config_.associativity == 0) {
        throw std::invalid_argument("Cache dimensions must be non-zero");
    }

    const uint64_t bytesPerSet = config_.blockSize * config_.associativity;
    if (bytesPerSet == 0 || config_.sizeBytes % bytesPerSet != 0) {
        throw std::invalid_argument(
            "Cache size must be divisible by block size * associativity");
    }

    numSets_ = config_.sizeBytes / bytesPerSet;
    if (numSets_ == 0) {
        throw std::invalid_argument("Cache must contain at least one set");
    }

    if (numSets_ > std::numeric_limits<size_t>::max() ||
        config_.associativity > std::numeric_limits<size_t>::max()) {
        throw std::invalid_argument("Cache configuration is too large");
    }

    sets_.resize(static_cast<size_t>(numSets_));
    for (auto& set : sets_) {
        set.resize(static_cast<size_t>(config_.associativity));
    }
}

uint64_t Cache::setIndex(uint64_t blockNumber) const {
    return blockNumber % numSets_;
}

uint64_t Cache::tagOf(uint64_t blockNumber) const {
    return blockNumber / numSets_;
}

int Cache::findWay(uint64_t blockNumber) const {
    const auto& set = sets_[static_cast<size_t>(setIndex(blockNumber))];
    const uint64_t tag = tagOf(blockNumber);

    for (size_t way = 0; way < set.size(); ++way) {
        if (set[way].valid && set[way].tag == tag) {
            return static_cast<int>(way);
        }
    }

    return -1;
}

bool Cache::contains(uint64_t blockNumber) const {
    return findWay(blockNumber) != -1;
}

bool Cache::access(uint64_t blockNumber) {
    const int way = findWay(blockNumber);
    if (way == -1) {
        return false;
    }

    CacheLine& line =
        sets_[static_cast<size_t>(setIndex(blockNumber))]
             [static_cast<size_t>(way)];
    line.lastUsed = ++clock_;
    return true;
}

bool Cache::markDirty(uint64_t blockNumber) {
    const int way = findWay(blockNumber);
    if (way == -1) {
        return false;
    }

    sets_[static_cast<size_t>(setIndex(blockNumber))]
         [static_cast<size_t>(way)].dirty = true;
    return true;
}

bool Cache::invalidate(uint64_t blockNumber) {
    const int way = findWay(blockNumber);
    if (way == -1) {
        return false;
    }

    CacheLine& line =
        sets_[static_cast<size_t>(setIndex(blockNumber))]
             [static_cast<size_t>(way)];
    const bool wasDirty = line.dirty;
    line = CacheLine{};
    return wasDirty;
}

int Cache::chooseVictim(uint64_t index) const {
    const auto& set = sets_[static_cast<size_t>(index)];

    for (size_t way = 0; way < set.size(); ++way) {
        if (!set[way].valid) {
            return static_cast<int>(way);
        }
    }

    size_t victim = 0;
    uint64_t oldest = config_.replacement == ReplacementPolicy::LRU
                          ? set[0].lastUsed
                          : set[0].insertedAt;

    for (size_t way = 1; way < set.size(); ++way) {
        const uint64_t value =
            config_.replacement == ReplacementPolicy::LRU
                ? set[way].lastUsed
                : set[way].insertedAt;

        if (value < oldest) {
            oldest = value;
            victim = way;
        }
    }

    return static_cast<int>(victim);
}

EvictedLine Cache::insert(uint64_t blockNumber, bool dirty) {
    const int existingWay = findWay(blockNumber);
    if (existingWay != -1) {
        CacheLine& line =
            sets_[static_cast<size_t>(setIndex(blockNumber))]
                 [static_cast<size_t>(existingWay)];
        line.dirty = line.dirty || dirty;
        line.lastUsed = ++clock_;
        return {};
    }

    const uint64_t index = setIndex(blockNumber);
    const int victimWay = chooseVictim(index);
    CacheLine& line =
        sets_[static_cast<size_t>(index)][static_cast<size_t>(victimWay)];

    EvictedLine evicted;
    if (line.valid) {
        evicted.valid = true;
        evicted.dirty = line.dirty;
        evicted.blockNumber = line.tag * numSets_ + index;
    }

    const uint64_t now = ++clock_;
    line.valid = true;
    line.dirty = dirty;
    line.tag = tagOf(blockNumber);
    line.lastUsed = now;
    line.insertedAt = now;

    return evicted;
}

uint64_t Cache::getBlockSize() const {
    return config_.blockSize;
}

uint64_t Cache::getNumSets() const {
    return numSets_;
}
