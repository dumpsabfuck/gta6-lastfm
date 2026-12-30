#include "mod.hpp"

#include "game.hpp"
#include "https.hpp"
#include "line.hpp"
#include "picture.hpp"
#include "platform.hpp"
#include "update.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <format>
#include <utility>

namespace lastfm {

namespace {

using nlohmann::json;

constexpr int kMostPhotoTries = 10; // one a second
constexpr double kSettleTime = 2;   // seconds on a song before it counts as playing, so tuning doesn't flood Last.fm

const char* name_of(AccountState state)
{
    switch (state) {
    case AccountState::signed_in: return "signed_in";
    case AccountState::waiting_for_approval: return "waiting_for_approval";
    case AccountState::failed: return "failed";
    default: return "signed_out";
    }
}

std::string describe(const LetterSheet& sheet, const std::string& key, const std::string& name)
{
    json letters = json::array(); // each in a text, because VISE drops an event with more than 512 values
    for (const Letter& letter : sheet.letters) {
        letters.push_back(std::format("{} {} {} {} {} {} {} {}", letter.code, letter.x, letter.y, letter.width,
            letter.height, letter.left, letter.top, letter.advance));
    }
    const json message = {
        {"picture", {{"key", key}, {"name", name}}},
        {"width", sheet.width},
        {"height", sheet.height},
        {"outline", sheet.outline},
        {"letters", letters},
    };
    return message.dump();
}

} // namespace

Mod::Mod(const vise::Host& vise_host, const Folders& folders)
    : host(vise_host), icon_path_(folders.icon),
      worker_(LastfmApi(LASTFM_API_KEY, LASTFM_API_SECRET, send_https), folders.data, open_browser,
          [this](const std::string& text) { host.log(VISE_LOG_INFO, "lastfm: " + text); },
          [] { return check_for_update(LASTFM_VERSION); }, download),
      world_radio_(game::image_base()), money_hud_(game::image_base()), cover_display_(add_picture)
{
}

void Mod::on_sample(const json& message)
{
    const double elapsed = message.at("elapsed");
    const bool is_modded = message.at("is_modded");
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

    worker_.add(listener_.update(elapsed, std::time(nullptr), sample));
    update_playing(elapsed);
    tell_script();
}

void Mod::on_press(const json& message)
{
    const std::string button = message.at("button");
    if (button == "sign_in") {
        worker_.sign_in();
    } else if (button == "sign_out") {
        worker_.sign_out();
    } else {
        worker_.open_download_page();
    }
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
    tell_money();
    if (wants_letters_ && !letters_.valid()) {
        wants_letters_ = false;
        if (letters_message_.empty()) {
            letters_ = std::async(std::launch::async, [library = read_font_library(game::image_base())] {
                return std::pair(draw_letters(library, kMoneyLettering), draw_letters(library, kNoticeLettering));
            });
        }
    }
    tell_letters();
    if (std::exchange(wants_photo_, false)) {
        load_photo();
    }
    if (!cover_display_.step()) {
        host.log(VISE_LOG_WARN, "lastfm: can't show the covers of the albums");
    }
}

void Mod::on_refresh(const json&)
{
    last_told_.clear();
    last_money_.reset();
}

void Mod::on_draw_letters(const json&)
{
    if (!letters_message_.empty()) {
        host.emit_event("lastfm.letters", letters_message_, VISE_EVENT_EMIT_DEFERRED);
        if (!notice_letters_message_.empty()) {
            host.emit_event("lastfm.notice_letters", notice_letters_message_, VISE_EVENT_EMIT_DEFERRED);
        }
    } else {
        wants_letters_ = true;
    }
}

void Mod::on_line(const json& message)
{
    show_line(message);
}

void Mod::stop()
{
    game::clear_artist_line();
    worker_.add(listener_.finish());
    worker_.stop();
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
    if (status.photo != photo_) {
        photo_ = status.photo;
        photo_message_ = nullptr;
        photo_tries_ = 0;
    }
    wants_photo_ = photo_ && photo_message_.is_null() && photo_tries_ < kMostPhotoTries;

    json state = {
        {"account", name_of(status.account)},
        {"user", status.user},
        {"sent", status.sent},
        {"icon_path", icon_path_},
        {"has_update", status.has_update},
    };
    if (!photo_message_.is_null()) {
        state["photo"] = photo_message_;
    }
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
        const auto known = status.tracks.find(play->song);
        const Track track = known == status.tracks.end() ? Track{} : known->second;
        if (track.plays) {
            state["song"]["plays"] = *track.plays;
        }
        if (const auto heard = progress(*play, track.length)) {
            state["song"]["heard"] = static_cast<int>(std::min(*heard, 1.0) * 100);
        }
        if (const json cover = cover_display_.show(track.cover, status.cover); !cover.is_null()) {
            state["song"]["cover"] = cover;
        }
        worker_.set_wants_covers(cover_display_.is_useful());
    }

    std::string told = state.dump(-1, ' ', false, json::error_handler_t::replace);
    if (told != last_told_ && host.emit_event("lastfm.state", told, VISE_EVENT_EMIT_DEFERRED) == VISE_OK) {
        last_told_ = std::move(told);
    }
}

void Mod::load_photo()
{
    const auto load = [](const std::string& name, const Image& image) { // takes the place of the last account's
        return add_picture(name, image.width, image.height, image.pixels);
    };
    const std::string large = "lastfm_photo";
    const std::string small = "lastfm_photo_small";
    const auto large_key = load(large, photo_->large);
    const auto small_key = large_key ? load(small, photo_->small) : large_key;
    if (!small_key) {
        if (small_key.error() == PictureProblem::refused && ++photo_tries_ == kMostPhotoTries) {
            host.log(VISE_LOG_WARN, "lastfm: can't show the player's photo");
        }
        return;
    }

    json message = {
        {"large", {{"key", *large_key}, {"name", large}}},
        {"small", {{"key", *small_key}, {"name", small}}},
    };
    if (photo_->frames > 1) {
        const auto margin = [&](const Image& image) { // of the width of a frame
            return static_cast<double>(kPhotoMargin * photo_->columns) / image.width;
        };
        message["large"]["margin"] = margin(photo_->large);
        message["small"]["margin"] = margin(photo_->small);
        message["frames"] = photo_->frames;
        message["columns"] = photo_->columns;
        message["rows"] = photo_->rows;
        message["every"] = photo_->every;
    }
    photo_message_ = std::move(message);
}

void Mod::tell_money()
{
    const MoneyHud::View view = money_hud_.look();
    if (view == last_money_) {
        return;
    }
    const json money = {
        {"opacity", view.opacity},
        {"right", view.right},
        {"top", view.top},
        {"is_choosing", view.is_choosing},
        {"home_right", view.home_right},
        {"home_top", view.home_top},
        {"plugin_draws", plugin_draws_line()},
    };
    if (host.emit_event("lastfm.money", money.dump(), VISE_EVENT_EMIT_DEFERRED) == VISE_OK) {
        last_money_ = view;
    }
}

void Mod::tell_letters()
{
    if (!letters_.valid() || letters_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
        return;
    }

    const auto [money, notice] = letters_.get();
    constexpr const char* kName = "lastfm_hud_letters";
    const auto key = money.letters.empty() ? std::nullopt : add_letters(kName, money.width, money.height, money.pixels);
    if (!key) {
        host.log(VISE_LOG_WARN, "lastfm: can't use the game's letters on the HUD");
        return;
    }
    letters_message_ = describe(money, *key, kName);
    host.emit_event("lastfm.letters", letters_message_, VISE_EVENT_EMIT_DEFERRED);

    // The game writes the notices itself, so these are only for the app, which has ours without them.
    if (notice.letters.empty()) {
        return;
    }
    constexpr const char* kNoticeName = "lastfm_notice_letters";
    if (const auto notice_key = add_picture(kNoticeName, notice.width, notice.height, notice.pixels)) {
        notice_letters_message_ = describe(notice, *notice_key, kNoticeName);
        host.emit_event("lastfm.notice_letters", notice_letters_message_, VISE_EVENT_EMIT_DEFERRED);
    }
}

} // namespace lastfm
