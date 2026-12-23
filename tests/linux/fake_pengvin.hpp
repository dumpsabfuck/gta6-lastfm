#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Stands in for PengVIn: starts programs for real, and says what it was asked for.
struct FakePengvin {
    int network_problem = 0; // the errno for the ones that ask for the network
    std::vector<uint32_t> flags;
    std::vector<std::string> arguments; // of the last one
};
inline FakePengvin fake_pengvin;
