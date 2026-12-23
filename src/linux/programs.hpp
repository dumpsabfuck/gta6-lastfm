#pragma once

#include "file_descriptor.hpp"

#include <chrono>
#include <optional>
#include <span>
#include <string>

// The game has no network, so other programs reach it for the mod, and PengVIn starts them outside of the game.
namespace lastfm {

struct Program {
    FileDescriptor output;
    FileDescriptor errors;
};

// Any user of the PC can read a command, so what is secret goes in the input. Nothing when it can't start.
std::optional<Program> start_program(std::span<const char* const> command, const std::string& input);

// Everything it writes until it ends, or nothing when that is more than `limit` bytes or takes longer than `patience`.
std::optional<std::string> read_output(const Program& program, std::size_t limit, std::chrono::milliseconds patience);

} // namespace lastfm
