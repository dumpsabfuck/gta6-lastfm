#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <string>

namespace lastfm {

// A song the way the game writes it.
struct Song {
    std::string artist;
    std::string title;

    auto operator<=>(const Song&) const = default;
};

// One time the player heard a song.
struct Play {
    Song song;
    int64_t started = 0; // Unix time
    double listened = 0; // seconds the player actually heard
    double length = 0;   // of the song, 0 when the game doesn't say
    bool ended = false;
};

// `known_length` is what Last.fm says. The radio often plays an edit, so the game's own length comes first.
double length_of(const Play& play, double known_length);

constexpr double kShortestSong = 30;
constexpr double kLongestWait = 4 * 60;

// How much of what it takes to count was heard, where 1 is enough. Last.fm's rule: half of the song or four minutes.
// Nothing for a song of 30 seconds or less, because it never counts.
std::optional<double> progress(const Play& play, double known_length);

enum class Verdict { wait, scrobble, discard };

Verdict judge(const Play& play, double known_length);

} // namespace lastfm
