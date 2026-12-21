#include "scrobbler.hpp"

#include <algorithm>
#include <exception>
#include <format>
#include <utility>

namespace lastfm {

namespace {

constexpr double kFirstDelay = 15;
constexpr double kLongestDelay = 10 * 60;
constexpr double kSongRetry = 10 * 60;

Params describe(const Play& play, const Track& track)
{
    Params params{{"artist", track.artist}, {"track", track.title}};
    if (const double length = length_of(play, track.length); length > 0) {
        params["duration"] = std::to_string(static_cast<int64_t>(length));
    }
    return params;
}

std::string name_of(const Track& track)
{
    return track.artist + " - " + track.title;
}

} // namespace

Scrobbler::Scrobbler(const LastfmApi& api, PlayStore& store, Session session, Log log)
    : api_(api), store_(store), session_(std::move(session)), log_(std::move(log)), catalog_(api, session_.user)
{
}

void Scrobbler::step(double clock, const std::optional<Play>& playing, bool is_scrobbling)
{
    // Any request may push `resume_at_` forward. The song is looked up even when not scrobbling, to show its plays.
    if (clock >= resume_at_ && playing) {
        find(playing->song, clock);
    }
    if (clock >= resume_at_) {
        announce(is_scrobbling ? playing : std::nullopt, clock);
    }
    if (clock >= resume_at_ && !is_rejected_) {
        send_next(clock);
    }
}

const Track* Scrobbler::find(const Song& song, double clock)
{
    if (const Track* track = catalog_.known(song)) {
        return track;
    }
    if (clock < retry_at_[song]) {
        return nullptr;
    }

    try {
        if (const Track* track = catalog_.look_up(song)) {
            delay_ = 0;
            return track;
        }
    } catch (const std::exception& error) { // an answer without what the API documents
        log_(error.what());
    }
    log_("could not look up " + song.title);
    retry_at_[song] = clock + kSongRetry;
    wait_longer(clock);
    return nullptr;
}

void Scrobbler::announce(const std::optional<Play>& play, double clock)
{
    if (!play) {
        if (announced_) { // only a courtesy, Last.fm forgets the song by itself after a while
            const Track& track = *catalog_.known(*announced_);
            api_.post("track.removeNowPlaying", {{"artist", track.artist}, {"track", track.title}}, &session_);
            announced_.reset();
        }
        return;
    }

    const Track* track = catalog_.known(play->song);
    if (!track || announced_ == play->song) {
        return;
    }

    const Response response = api_.post("track.updateNowPlaying", describe(*play, *track), &session_);
    const bool is_shown = !is_refused(response, clock);
    if (is_shown) {
        log_("now playing " + name_of(*track));
    }
    if (is_shown || !response.is_temporary()) { // trying a refused song again would only hold the scrobbles
        announced_ = play->song;
    }
}

void Scrobbler::send_next(double clock)
{
    for (const Play& play : store_.plays()) {
        if (play.listened < kShortestSong / 2) { // too little for any song
            if (play.ended) {
                store_.forget(play);
            }
            continue;
        }

        const Track* track = find(play.song, clock);
        if (clock < resume_at_) {
            return;
        }
        if (!track) {
            continue;
        }

        switch (judge(play, track->length)) {
        case Verdict::wait:
            break;
        case Verdict::discard:
            store_.forget(play);
            break;
        case Verdict::scrobble:
            return scrobble(play, *track, clock);
        }
    }
}

void Scrobbler::scrobble(const Play& play, const Track& track, double clock)
{
    Params params = describe(play, track);
    params["timestamp"] = std::to_string(play.started);
    params["chosenByUser"] = "0"; // the radio chose it

    const Response response = api_.post("track.scrobble", std::move(params), &session_);
    if (response.error == ApiError::invalid_parameters) {
        log_("Last.fm can't take " + name_of(track));
        store_.forget(play);
        return;
    }
    if (is_refused(response, clock)) {
        return;
    }

    const nlohmann::json::json_pointer ignored_code("/scrobbles/scrobble/ignoredMessage/code");
    if (!response.body.contains(ignored_code)) {
        log_("Last.fm didn't say whether it took " + name_of(track));
        wait_longer(clock);
        return;
    }

    store_.forget(play);
    store_.save(); // or it would go again if the game closed now
    const std::string ignored = response.body.at(ignored_code);
    if (ignored != "0") {
        log_(std::format("Last.fm ignored {} (code {})", name_of(track), ignored));
        return;
    }

    delay_ = 0;
    ++sent_;
    last_sent_ = track;
    catalog_.add_play(play.song);
    log_("scrobbled " + name_of(track));
}

bool Scrobbler::is_refused(const Response& response, double clock)
{
    if (response.error == ApiError::none) {
        return false;
    }

    log_(std::format("Last.fm answered with error {}", static_cast<int>(response.error)));
    if (response.error == ApiError::invalid_session || response.error == ApiError::authentication_failed) {
        is_rejected_ = true;
    } else {
        wait_longer(clock);
    }
    return true;
}

void Scrobbler::wait_longer(double clock)
{
    delay_ = std::clamp(delay_ * 2, kFirstDelay, kLongestDelay);
    resume_at_ = clock + delay_;
}

} // namespace lastfm
