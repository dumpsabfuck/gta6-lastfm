#pragma once

#include "play.hpp"

#include <string>
#include <vector>

namespace lastfm {

// The game credits everyone in one line ("ANUEL AA & HAZE", "DENZEL CURRY FT. 454"), and Last.fm files a song under a
// single artist. These are the names it may be under, and only Last.fm knows which: "EARTH, WIND & FIRE" is one artist,
// "FUTURE & METRO BOOMIN" are two.
std::vector<std::string> possible_artists(const std::string& credit);

// The titles the song may have there, once it is known who leads it: "FE!N", "FE!N (feat. Playboi Carti)"...
std::vector<std::string> possible_titles(const Song& song, const std::string& lead_artist);

// Last.fm keeps "Hustlin'" and "Hustlin’" as two songs, and people use the straight one.
std::string with_straight_apostrophes(std::string text);

} // namespace lastfm
