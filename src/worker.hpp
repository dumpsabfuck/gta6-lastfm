#pragma once

#include "account.hpp"
#include "cover.hpp"
#include "finder.hpp"
#include "photo.hpp"
#include "play_store.hpp"
#include "scrobbler.hpp"

#include <atomic>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

namespace lastfm {

// What the phone and the radio may show.
struct Status {
    AccountState account = AccountState::signed_out;
    std::string user;
    std::shared_ptr<const Photo> photo; // null while there is none to show
    std::shared_ptr<const Cover> cover; // of the song in `set_playing`, or null while there is none to show
    std::map<Song, Track> tracks;       // every song Last.fm was asked about
    int sent = 0;                       // since the game opened
    std::optional<Track> last_sent;
    bool has_update = false; // there is a newer version of the mod
};

// Runs everything that touches the disk or the network on a thread of its own, away from the game's.
class Worker {
public:
    using CheckForUpdate = std::function<bool()>;

    Worker(LastfmApi api, const std::filesystem::path& data_folder, Account::OpenBrowser open_browser, Log log,
        CheckForUpdate check_for_update, GetPublic get);

    void add(const std::vector<Play>& plays);
    void set_playing(const std::optional<Play>& play);
    void set_wants_covers(bool wants_covers); // no cover is downloaded before this
    void sign_in();
    void sign_out();
    void open_download_page(); // right away, because the player may close the game to update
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
    Account::OpenBrowser open_browser_;
    Account account_;
    std::optional<Scrobbler> scrobbler_;
    Finder<Photo> photo_finder_; // by the name of who is signed in
    Finder<Cover> cover_finder_; // by its hash
    Log log_;
    // Shared with the thread that looks for the update, which goes on if the worker can't start.
    const std::shared_ptr<std::atomic<bool>> has_update_ = std::make_shared<std::atomic<bool>>(false);

    mutable std::mutex mutex_; // for what is below
    std::optional<Play> playing_;
    bool wants_covers_ = false;
    Status status_;
    Request request_ = Request::none;
    bool is_stopped_ = false;
};

} // namespace lastfm
