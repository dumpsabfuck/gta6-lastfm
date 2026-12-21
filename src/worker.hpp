#pragma once

#include "account.hpp"
#include "play_store.hpp"
#include "scrobbler.hpp"

#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace lastfm {

// What the phone and the radio may show.
struct Status {
    AccountState account = AccountState::signed_out;
    std::string user;
    std::map<Song, int64_t> plays; // of every song Last.fm was asked about
    int sent = 0;                  // since the game opened
    std::optional<Track> last_sent;
};

// Runs everything that touches the disk or the network on a thread of its own, away from the game's.
class Worker {
public:
    Worker(LastfmApi api, const std::filesystem::path& data_folder, Account::OpenBrowser open_browser, Log log);

    void add(const std::vector<Play>& plays);
    void set_playing(const std::optional<Play>& play);
    void set_scrobbling(bool is_scrobbling);
    void sign_in();
    void sign_out();
    Status status() const;

    // Saves what is left. A request that is still going is not waited for.
    void stop();

private:
    enum class Request { none, sign_in, sign_out };

    void run();
    void step(double clock);
    void log(const std::string& text);

    LastfmApi api_;
    PlayStore store_;
    Account account_;
    std::optional<Scrobbler> scrobbler_;
    Log log_;

    mutable std::mutex mutex_; // for what is below
    std::optional<Play> playing_;
    Status status_;
    Request request_ = Request::none;
    bool is_scrobbling_ = true;
    bool is_stopped_ = false;
};

} // namespace lastfm
