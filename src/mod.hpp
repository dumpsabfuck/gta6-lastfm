#pragma once

#include "cover_display.hpp"
#include "hud_letters.hpp"
#include "listener.hpp"
#include "money_hud.hpp"
#include "platform.hpp"
#include "worker.hpp"
#include "world_radio.hpp"

#include <vise.hpp>

#include <nlohmann/json.hpp>

#include <cstdint>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

namespace lastfm {

// Between the scripts and the worker: counts what the player hears, and tells the scripts what they may show.
class Mod {
public:
    Mod(const vise::Host& host, const Folders& folders);

    // The events, by their names in plugin.cpp.
    void on_sample(const nlohmann::json& message);
    void on_refresh(const nlohmann::json&);
    void on_press(const nlohmann::json& message);
    void on_artist_line(const nlohmann::json& message);
    void on_look_around(const nlohmann::json& message);
    void on_draw_letters(const nlohmann::json&);
    void on_line(const nlohmann::json& message);
    void on_tick();
    void stop();

    vise::Host host;

private:
    std::string text(uint32_t label, bool is_modded);
    void update_playing(double elapsed);
    void tell_script();
    void load_photo();
    void tell_money();
    void tell_letters();

    std::string icon_path_;
    Worker worker_;
    Listener listener_;
    WorldRadio world_radio_;
    MoneyHud money_hud_;
    std::optional<MoneyHud::View> last_money_;
    bool wants_letters_ = false; // the scripts asked for them, and `on_tick` hasn't read the font yet
    std::future<std::pair<LetterSheet, LetterSheet>> letters_; // the money's and the notices', while they are being drawn
    std::string letters_message_; // once they are, for when the scripts start again
    std::string notice_letters_message_;
    std::shared_ptr<const Photo> photo_;
    nlohmann::json photo_message_; // null until the game has the photo
    int photo_tries_ = 0;
    bool wants_photo_ = false;     // the game doesn't have it yet, and `on_tick` hasn't tried again
    CoverDisplay cover_display_;
    std::unordered_map<uint32_t, std::string> texts_;
    uint32_t title_label_ = 0;
    uint32_t artist_label_ = 0;
    std::optional<Song> playing_;
    double unsettled_ = 0; // seconds since the radio changed to something other than `playing_`
    std::string last_told_;
};

} // namespace lastfm
