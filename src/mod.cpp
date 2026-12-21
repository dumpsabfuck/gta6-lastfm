#include "mod.hpp"

#include "game.hpp"
#include "https.hpp"

#include <windows.h>

#include <shellapi.h>

#include <ctime>
#include <utility>

namespace lastfm {

namespace {

using nlohmann::json;

constexpr double kSettleTime = 2; // seconds on a song before it counts as playing, so tuning doesn't flood Last.fm

const char* name_of(AccountState state)
{
    switch (state) {
    case AccountState::signed_in: return "signed_in";
    case AccountState::waiting_for_approval: return "waiting_for_approval";
    case AccountState::failed: return "failed";
    default: return "signed_out";
    }
}

void open_browser(const std::string& url)
{
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

std::string to_utf8(const std::filesystem::path& path)
{
    const std::u8string text = path.generic_u8string();
    return {text.begin(), text.end()};
}

} // namespace

Mod::Mod(const vise::Host& vise_host, const std::filesystem::path& package, const std::filesystem::path& data)
    : host(vise_host), icon_path_(to_utf8(package / "assets" / "icon.png")),
      worker_(LastfmApi(LASTFM_API_KEY, LASTFM_API_SECRET, send_https), data, open_browser,
          [this](const std::string& text) { host.log(VISE_LOG_INFO, "lastfm: " + text); }),
      world_radio_(game::image_base())
{
}

void Mod::on_sample(const json& message)
{
    const double elapsed = message.at("elapsed");
    const bool is_modded = message.at("is_modded");
    set_scrobbling(message.at("is_scrobbling"));
    title_label_ = message.at("title");
    artist_label_ = game::original_artist(message.at("artist"));

    Sample sample{
        .song = {text(artist_label_, is_modded), text(title_label_, is_modded)},
        .position = message.at("position"),
        .length = message.at("length"),
    };
    if (sample.song.artist.empty()) { // Last.fm needs both
        sample.song.title.clear();
    }

    const auto plays = listener_.update(elapsed, std::time(nullptr), sample);
    if (is_scrobbling_) {
        worker_.add(plays);
    }
    update_playing(elapsed);
    tell_script();
}

void Mod::on_artist_line(const json& message)
{
    if (message.contains("shown")) {
        game::show_artist_line({message.at("artist"), message.at("title"), message.at("shown")});
    } else {
        game::clear_artist_line();
    }
}

void Mod::on_look_around(const json& message)
{
    world_radio_.look_around({message.at("x"), message.at("y"), message.at("z")});
}

void Mod::on_tick()
{
    if (const auto radios = world_radio_.step()) {
        host.emit_event("lastfm.world_radios", json{{"handles", *radios}}.dump(), VISE_EVENT_EMIT_DEFERRED);
    }
}

void Mod::stop()
{
    game::clear_artist_line();
    set_scrobbling(false); // ends the plays
    worker_.stop();
}

// What was heard so far stays as it was, and what comes next starts from zero.
void Mod::set_scrobbling(bool is_scrobbling)
{
    if (is_scrobbling == is_scrobbling_) {
        return;
    }

    const auto plays = listener_.finish();
    if (is_scrobbling_) {
        worker_.add(plays);
    }
    is_scrobbling_ = is_scrobbling;
    worker_.set_scrobbling(is_scrobbling);
}

std::string Mod::text(uint32_t label, bool is_modded)
{
    if (is_modded) { // these mods give the same label a new text for each song
        return game::read_text(label);
    }

    std::string& text = texts_[label];
    if (text.empty()) {
        text = game::read_text(label);
    }
    return text;
}

void Mod::update_playing(double elapsed)
{
    const Play* play = listener_.current();
    const auto song = play ? std::optional(play->song) : std::nullopt;
    unsettled_ = song == playing_ ? 0 : unsettled_ + elapsed;
    if (unsettled_ >= kSettleTime) {
        unsettled_ = 0;
        playing_ = song;
        worker_.set_playing(play ? std::optional(*play) : std::nullopt);
    }
}

void Mod::tell_script()
{
    const Status status = worker_.status();
    json state = {
        {"account", name_of(status.account)},
        {"user", status.user},
        {"sent", status.sent},
        {"icon_path", icon_path_}, // VISE only takes a full path for map icons
    };
    if (status.last_sent) {
        state["last_sent"] = {{"artist", status.last_sent->artist}, {"title", status.last_sent->title}};
    }
    if (const Play* play = listener_.current()) {
        state["song"] = {
            {"artist", play->song.artist},
            {"title", play->song.title},
            {"artist_label", artist_label_},
            {"title_label", title_label_},
        };
        if (const auto plays = status.plays.find(play->song); plays != status.plays.end()) {
            state["song"]["plays"] = plays->second;
        }
    }

    std::string told = state.dump(-1, ' ', false, json::error_handler_t::replace);
    if (told != last_told_ && host.emit_event("lastfm.state", told, VISE_EVENT_EMIT_DEFERRED) == VISE_OK) {
        last_told_ = std::move(told);
    }
}

} // namespace lastfm
