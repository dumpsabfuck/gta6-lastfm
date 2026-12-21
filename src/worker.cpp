#include "worker.hpp"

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

Worker::Worker(LastfmApi api, const std::filesystem::path& data_folder, Account::OpenBrowser open_browser, Log log)
    : api_(std::move(api)), store_(data_folder / "plays.json"),
      account_(api_, data_folder / "session.dat", std::move(open_browser)), log_(std::move(log))
{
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

void Worker::set_scrobbling(bool is_scrobbling)
{
    const std::lock_guard lock(mutex_);
    is_scrobbling_ = is_scrobbling;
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

Status Worker::status() const
{
    const std::lock_guard lock(mutex_);
    return status_;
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
    bool is_scrobbling;
    {
        const std::lock_guard lock(mutex_);
        request = std::exchange(request_, Request::none);
        playing = playing_;
        is_scrobbling = is_scrobbling_;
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
        scrobbler_->step(clock, playing, is_scrobbling);
        if (scrobbler_->is_rejected()) {
            account_.reject();
            scrobbler_.reset();
        }
    }

    Status status{.account = account_.state()};
    if (scrobbler_) {
        status.user = session->user;
        status.plays = scrobbler_->catalog().plays();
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
