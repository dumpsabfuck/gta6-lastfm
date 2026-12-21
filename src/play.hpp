#pragma once

#include <compare>
#include <cstdint>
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

enum class Verdict { wait, scrobble, discard };

constexpr double kShortestSong = 30;
constexpr double kLongestWait = 4 * 60;

// Last.fm's rule: the song is longer than 30 seconds, and the player heard half of it or four minutes.
Verdict judge(const Play& play, double known_length);

} // namespace lastfm
