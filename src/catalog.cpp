#include "catalog.hpp"

#include "image_server.hpp"
#include "song_names.hpp"

#include <set>
#include <utility>

namespace lastfm {

namespace {

using nlohmann::json;

// Last.fm quotes most of its numbers.
int64_t to_number(const json& value)
{
    return value.is_string() ? std::stoll(value.get<std::string>()) : value.get<int64_t>();
}

// Whatever comes instead of a cover, the song still scrobbles.
std::string find_cover(const json& track)
{
    try {
        return find_image_hash(track.at("album").at("image"));
    } catch (const json::exception&) { // most often, a song without an album
        return "";
    }
}

} // namespace

Catalog::Catalog(const LastfmApi& api, std::string user) : api_(api), user_(std::move(user))
{
}

const Track* Catalog::known(const Song& song) const
{
    const auto found = tracks_.find(song);
    return found == tracks_.end() ? nullptr : &found->second;
}

const Track* Catalog::look_up(const Song& song)
{
    const Song written{with_straight_apostrophes(song.artist), with_straight_apostrophes(song.title)};
    const auto lead_artist = find_lead_artist(written.artist);
    if (!lead_artist) {
        return nullptr;
    }

    // The same song may be there under several titles. The one most people use wins, and the plays add up.
    Track track{.artist = *lead_artist, .title = written.title};
    std::set<std::string> seen;
    int64_t most_listeners = -1;
    int64_t most_listeners_with_cover = -1;
    for (const std::string& title : possible_titles(written, *lead_artist)) {
        const Response response = api_.get("track.getInfo",
            {{"artist", *lead_artist}, {"track", title}, {"username", user_}, {"autocorrect", "1"}});
        if (response.is_temporary()) {
            return nullptr;
        }
        if (response.error != ApiError::none) {
            continue;
        }

        const json& found = response.body.at("track");
        if (!seen.insert(found.at("name")).second) {
            continue;
        }

        if (found.contains("userplaycount")) {
            track.plays = track.plays.value_or(0) + to_number(found["userplaycount"]);
        }
        if (track.length == 0) {
            track.length = static_cast<double>(to_number(found.at("duration"))) / 1000;
        }
        const int64_t listeners = to_number(found.at("listeners"));
        if (listeners > most_listeners) {
            most_listeners = listeners;
            track.artist = found.at("artist").at("name");
            track.title = found.at("name");
        }
        if (const std::string cover = find_cover(found); !cover.empty() && listeners > most_listeners_with_cover) {
            most_listeners_with_cover = listeners;
            track.cover = cover;
        }
    }
    return &(tracks_[song] = std::move(track));
}

void Catalog::add_play(const Song& song)
{
    if (auto& plays = tracks_.at(song).plays) {
        ++*plays;
    }
}

// A duo has more listeners than its first name alone; two artists who only share a song don't.
std::optional<std::string> Catalog::find_lead_artist(const std::string& credit) const
{
    const auto artists = possible_artists(credit);
    std::string lead = artists.front();
    if (artists.size() == 1) {
        return lead;
    }

    int64_t most_listeners = -1;
    for (const std::string& artist : artists) {
        const Response response = api_.get("artist.getInfo", {{"artist", artist}, {"autocorrect", "1"}});
        if (response.is_temporary()) {
            return std::nullopt;
        }
        if (response.error != ApiError::none) {
            continue;
        }

        const int64_t listeners = to_number(response.body.at("artist").at("stats").at("listeners"));
        if (listeners > most_listeners) {
            most_listeners = listeners;
            lead = artist;
        }
    }
    return lead;
}

} // namespace lastfm
