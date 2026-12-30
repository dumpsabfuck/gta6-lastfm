#pragma once

#include "lastfm_api.hpp"
#include "play.hpp"

#include <map>
#include <optional>
#include <string>

namespace lastfm {

// What Last.fm calls a song, and what the player already has of it.
struct Track {
    std::string artist;
    std::string title;
    double length = 0;            // 0 when Last.fm doesn't know
    std::optional<int64_t> plays; // the player's own
    std::string cover;            // of the album, by its hash. Empty when there is none
};

// Finds the game's songs on Last.fm, asking only once for each.
class Catalog {
public:
    Catalog(const LastfmApi& api, std::string user);

    // The song as it was found before, or null.
    const Track* known(const Song& song) const;

    // Asks Last.fm, and returns null when it had trouble answering. A song it doesn't have keeps the game's words.
    const Track* look_up(const Song& song);

    void add_play(const Song& song);

    // Every known song.
    const std::map<Song, Track>& tracks() const { return tracks_; }

private:
    std::optional<std::string> find_lead_artist(const std::string& credit) const;

    const LastfmApi& api_;
    std::string user_;
    std::map<Song, Track> tracks_;
};

} // namespace lastfm
