#include "CacheSimulator.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
uint64_t parseNumber(const char* value) {
    return std::stoull(value, nullptr, 0);
}

void printUsage(const char* program) {
    std::cerr
        << "Usage: " << program
        << " <trace-file> [L1-size] [L1-block] [L1-assoc]"
        << " [L2-size] [L2-block] [L2-assoc] [LRU|FIFO] [WB|WT]\n\n"
        << "Sizes are in bytes. Defaults: L1=32768,64,8"
        << " L2=262144,64,8 LRU WB\n";
}
}

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 10) {
        printUsage(argv[0]);
        return 1;
    }

    try {
        CacheConfig l1{32768, 64, 8, ReplacementPolicy::LRU};
        CacheConfig l2{262144, 64, 8, ReplacementPolicy::LRU};
        WritePolicy writePolicy = WritePolicy::WriteBack;

        if (argc > 2) l1.sizeBytes = parseNumber(argv[2]);
        if (argc > 3) l1.blockSize = parseNumber(argv[3]);
        if (argc > 4) l1.associativity = parseNumber(argv[4]);
        if (argc > 5) l2.sizeBytes = parseNumber(argv[5]);
        if (argc > 6) l2.blockSize = parseNumber(argv[6]);
        if (argc > 7) l2.associativity = parseNumber(argv[7]);

        if (argc > 8) {
            const std::string policy = argv[8];
            if (policy == "LRU") {
                l1.replacement = l2.replacement = ReplacementPolicy::LRU;
            } else if (policy == "FIFO") {
                l1.replacement = l2.replacement = ReplacementPolicy::FIFO;
            } else {
                throw std::invalid_argument("Replacement policy must be LRU or FIFO");
            }
        }

        if (argc > 9) {
            const std::string policy = argv[9];
            if (policy == "WB") {
                writePolicy = WritePolicy::WriteBack;
            } else if (policy == "WT") {
                writePolicy = WritePolicy::WriteThrough;
            } else {
                throw std::invalid_argument("Write policy must be WB or WT");
            }
        }

        CacheSimulator simulator(l1, l2, writePolicy);

        std::ifstream trace(argv[1]);
        if (!trace) {
            throw std::runtime_error("Could not open trace file: " +
                                     std::string(argv[1]));
        }

        std::string line;
        uint64_t lineNumber = 0;

        while (std::getline(trace, line)) {
            ++lineNumber;

            const size_t first = line.find_first_not_of(" \t\r");
            if (first == std::string::npos || line[first] == '#') {
                continue;
            }

            char operation;
            std::string addressText;
            std::istringstream input(line);

            if (!(input >> operation >> addressText)) {
                throw std::runtime_error("Invalid trace at line " +
                                         std::to_string(lineNumber));
            }

            try {
                const uint64_t address = std::stoull(addressText, nullptr, 0);
                simulator.process(operation, address);
            } catch (const std::exception&) {
                throw std::runtime_error("Invalid trace entry at line " +
                                         std::to_string(lineNumber));
            }
        }

        simulator.printStats();
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
