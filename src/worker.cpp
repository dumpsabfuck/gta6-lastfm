#include "worker.hpp"

#include "update.hpp"

#include <chrono>
#include <exception>
#include <thread>
#include <utility>

namespace lastfm {

namespace {

constexpr auto kStepEvery = std::chrono::milliseconds(500);
constexpr double kSaveEvery = 30;
constexpr auto kPauseAfterError = std::chrono::seconds(15);

double steady_seconds()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

} // namespace

Worker::Worker(LastfmApi api, const std::filesystem::path& data_folder, Account::OpenBrowser open_browser, Log log,
    CheckForUpdate check_for_update, GetPublic get)
    : api_(std::move(api)), store_(data_folder / "plays.json"),
      open_browser_(std::move(open_browser)), account_(api_, data_folder / "session.dat", open_browser_),
      photo_finder_([api = api_, get](const std::string& user) { return find_photo(api, get, user); }),
      cover_finder_([store = std::make_shared<CoverStore>(data_folder / "covers", std::move(get))](
                        const std::string& hash) { return store->find(hash); }),
      log_(std::move(log))
{
    // On its own, because GitHub may take a minute to not answer, and Last.fm doesn't have to wait for it.
    std::thread([has_update = has_update_, check = std::move(check_for_update)] {
        try {
            *has_update = check();
        } catch (const std::exception&) { // the same as no update
        }
    }).detach();
    std::thread([this] { run(); }).detach();
}

void Worker::add(const std::vector<Play>& plays)
{
    for (const Play& play : plays) {
        store_.add(play);
    }
}

void Worker::set_playing(const std::optional<Play>& play)
{
    const std::lock_guard lock(mutex_);
    playing_ = play;
}

void Worker::set_wants_covers(bool wants_covers)
{
    const std::lock_guard lock(mutex_);
    wants_covers_ = wants_covers;
}

void Worker::sign_in()
{
    const std::lock_guard lock(mutex_);
    request_ = Request::sign_in;
}

void Worker::sign_out()
{
    const std::lock_guard lock(mutex_);
    request_ = Request::sign_out;
}

void Worker::open_download_page()
{
    std::thread(open_browser_, std::string(kDownloadPage)).detach();
}

Status Worker::status() const
{
    const std::lock_guard lock(mutex_);
    Status status = status_;
    status.has_update = *has_update_;
    return status;
}

void Worker::stop()
{
    {
        const std::lock_guard lock(mutex_);
        is_stopped_ = true;
    }
    store_.save();
}

void Worker::run()
{
    double next_save = 0;
    for (;; std::this_thread::sleep_for(kStepEvery)) {
        {
            const std::lock_guard lock(mutex_);
            if (is_stopped_) {
                return;
            }
        }

        const double clock = steady_seconds();
        try {
            step(clock);
            if (clock >= next_save) {
                store_.save();
                next_save = clock + kSaveEvery;
            }
        } catch (const std::exception& error) { // an answer that isn't what Last.fm documents
            log(error.what());
            std::this_thread::sleep_for(kPauseAfterError);
        }
    }
}

void Worker::step(double clock)
{
    Request request;
    std::optional<Play> playing;
    bool wants_covers = false;
    {
        const std::lock_guard lock(mutex_);
        request = std::exchange(request_, Request::none);
        playing = playing_;
        wants_covers = wants_covers_;
    }

    if (request == Request::sign_in) {
        account_.sign_in(clock);
    } else if (request == Request::sign_out) {
        account_.sign_out();
    }
    account_.step(clock);

    const auto& session = account_.session();
    if (!session) {
        scrobbler_.reset();
    } else if (!scrobbler_) {
        store_.set_owner(session->user);
        scrobbler_.emplace(api_, store_, *session, [this](const std::string& text) { log(text); });
    }

    if (scrobbler_) {
        scrobbler_->step(clock, playing);
        if (scrobbler_->is_rejected()) {
            account_.reject();
            scrobbler_.reset();
        }
    }

    Status status{.account = account_.state()};
    if (scrobbler_) {
        status.user = session->user;
        status.photo = photo_finder_.step(clock, session->user);
        const Track* track = playing ? scrobbler_->catalog().known(playing->song) : nullptr;
        status.cover = cover_finder_.step(clock, track && wants_covers ? track->cover : "");
        status.tracks = scrobbler_->catalog().tracks();
        status.sent = scrobbler_->sent();
        status.last_sent = scrobbler_->last_sent();
    }
    const std::lock_guard lock(mutex_);
    status_ = std::move(status);
}

void Worker::log(const std::string& text)
{
    const std::lock_guard lock(mutex_);
    if (!is_stopped_) { // or whoever takes the log may be gone
        log_(text);
    }
}

} // namespace lastfm
