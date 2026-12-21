#pragma once

#include "catalog.hpp"
#include "lastfm_api.hpp"
#include "play_store.hpp"

#include <functional>
#include <map>
#include <optional>
#include <string>

namespace lastfm {

using Log = std::function<void(const std::string&)>;

// Sends one player's plays to Last.fm, a few requests at a time.
class Scrobbler {
public:
    Scrobbler(const LastfmApi& api, PlayStore& store, Session session, Log log);

    // `clock` is in seconds and only goes forward. `playing` is the song on the radio, which shows on the player's
    // profile while `is_scrobbling`.
    void step(double clock, const std::optional<Play>& playing, bool is_scrobbling);

    // Last.fm no longer takes this session.
    bool is_rejected() const { return is_rejected_; }

    const Catalog& catalog() const { return catalog_; }
    int sent() const { return sent_; }
    const std::optional<Track>& last_sent() const { return last_sent_; }

private:
    const Track* find(const Song& song, double clock);
    void announce(const std::optional<Play>& play, double clock);
    void send_next(double clock);
    void scrobble(const Play& play, const Track& track, double clock);
    bool is_refused(const Response& response, double clock);
    void wait_longer(double clock);

    const LastfmApi& api_;
    PlayStore& store_;
    Session session_;
    Log log_;
    Catalog catalog_;
    std::map<Song, double> retry_at_; // songs Last.fm had trouble with, so one of them never holds the others
    std::optional<Song> announced_;
    std::optional<Track> last_sent_;
    double resume_at_ = 0;
    double delay_ = 0;
    int sent_ = 0;
    bool is_rejected_ = false;
};

} // namespace lastfm
