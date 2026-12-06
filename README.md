# Multi-Level Cache Simulator

A single-core, inclusive L1/L2 cache simulator written in C++17.

## Features

- Configurable L1 and L2 sizes, block sizes, and associativity
- LRU and FIFO replacement
- Write-back and write-through policies
- Write-allocate on writes
- Dirty-bit tracking and eviction handling
- Text memory-trace input
- Hit, miss, eviction, and memory-traffic statistics

## Build

```bash
cmake -S . -B build
cmake --build build
```

Or compile directly:

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic \
    -Iinclude src/main.cpp src/Cache.cpp src/CacheSimulator.cpp \
    -o cache_sim
```

## Run

Using defaults (L1: 32 KiB, L2: 256 KiB, 64-byte blocks, 8-way, LRU, write-back):

```bash
./build/cache_sim traces/sample.trace
```

Full configuration:

```bash
./build/cache_sim <trace-file> \
    <L1-size> <L1-block> <L1-assoc> \
    <L2-size> <L2-block> <L2-assoc> \
    <LRU|FIFO> <WB|WT>
```

All sizes are in bytes. Example:

```bash
./build/cache_sim traces/sample.trace 4096 64 4 32768 64 8 FIFO WT
```

## Trace format

One access per line:

```text
R 0x7ffe1234
W 0x7ffe1238
R 0x7ffe1234
```

`R` means read and `W` means write. Blank lines and lines beginning with `#` are ignored.

## Model assumptions

- One CPU core.
- Inclusive L1/L2 hierarchy.
- L1 and L2 use the same block size.
- Both levels use the selected replacement policy.
- Writes use write-allocate.
- Under write-back, dirty L1 evictions update L2; dirty L2 evictions update memory.
- Under write-through, each CPU write is propagated to L2 and main memory.
- Accesses are block-granular; byte data and execution timing are not modeled.

This is a functional cache-behavior simulator, not a cycle-accurate CPU model.
