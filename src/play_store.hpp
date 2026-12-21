#pragma once

#include "play.hpp"

#include <filesystem>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace lastfm {

// The plays Last.fm doesn't have yet, kept on disk so a crash or a lost connection doesn't lose them.
// The game's thread adds, the worker's sends.
class PlayStore {
public:
    explicit PlayStore(std::filesystem::path file);

    // Adds a play, or updates it when it is already here.
    void add(const Play& play);

    // Forgets a play for good: what the player still hears of it is ignored.
    void forget(const Play& play);

    // Plays go to the account that was signed in when they were heard, or to the first one that signs in.
    void set_owner(const std::string& user);

    std::vector<Play> plays() const;

    // Writes to disk if anything changed. Called from both threads.
    void save();

private:
    mutable std::mutex mutex_;
    std::mutex file_mutex_;
    std::filesystem::path file_;
    std::string owner_;
    std::vector<Play> plays_; // oldest first
    std::set<std::pair<int64_t, Song>> forgotten_;
    bool changed_ = false;
};

} // namespace lastfm
