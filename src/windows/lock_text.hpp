#pragma once

#include <cstddef>
#include <string_view>

namespace lastfm {

// How the game's lock starts, as VISE has it, whole: with the end of the text before it and its own.
inline constexpr char kLockText[] = "\0" "41 57 41 56 56 57 55 53 48 83 EC 28 8B 69 1C";

// The same with any bytes where the engines write.
inline constexpr char kAnyLockText[] = "\0" "?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 8B 69 1C";
static_assert(sizeof kLockText == sizeof kAnyLockText);

// Where the text is, or `npos` unless it's there exactly once.
constexpr std::size_t find_lock_text(std::string_view data)
{
    constexpr std::string_view kText(kLockText, sizeof kLockText);
    const std::size_t place = data.find(kText);
    return place == data.rfind(kText) ? place : data.npos;
}

} // namespace lastfm
