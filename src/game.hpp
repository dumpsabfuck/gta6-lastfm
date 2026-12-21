#pragma once

#include <vise.hpp>

#include <cstdint>
#include <string>

// The game's own functions, for build 1.0.2.1. A label is the hash the game keeps a text under.
namespace lastfm::game {

// Finds the functions, or returns false in a build the mod doesn't know.
bool connect(const vise::Host& host);

// Where the game is in memory, for the parts of the mod that read its memory.
uint64_t image_base();

// The text behind a label, in UTF-8. Empty when the game hasn't loaded its texts yet.
std::string read_text(uint32_t label);

// While the radio plays the song under these labels, the game shows the text `shown` in place of the artist.
struct ArtistLine {
    uint32_t artist = 0;
    uint32_t title = 0;
    uint32_t shown = 0;
};
void show_artist_line(const ArtistLine& line);
void clear_artist_line();

// The artist's own label, when `label` is one we put in its place.
uint32_t original_artist(uint32_t label);

} // namespace lastfm::game
