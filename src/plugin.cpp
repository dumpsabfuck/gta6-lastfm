// Where VISE meets the mod. The scripts read the radio once a second and send it here, and get back what they may show:
//
//   lastfm.sample       script -> plugin   {elapsed, title, artist, position, length, is_modded}
//   lastfm.refresh      script -> plugin   the script has just started and knows nothing
//   lastfm.press        script -> plugin   {button}: "sign_in", "sign_out" or "download", for the page with the latest version
//   lastfm.artist_line  script -> plugin   {artist, title, shown}, or {} for none
//   lastfm.look_around  script -> plugin   {x, y, z}: where to look for radios of the world
//   lastfm.world_radios plugin -> script   {handles}, the answer, in hex
//   lastfm.draw_letters script -> plugin   the script wants the game's letters
//   lastfm.letters      plugin -> script   the money's, see `Mod::tell_letters`. There may be no answer
//   lastfm.notice_letters  plugin -> script   the notices', which there may not be either
//   lastfm.money        plugin -> script   {opacity, right, top, is_choosing, home_right, home_top}, see `MoneyHud::View`,
//                                          and plugin_draws: whether it wants lastfm.line
//   lastfm.line         script -> plugin   see `tell_plugin` in hud_line.luau
//   lastfm.state        plugin -> script   see `Mod::tell_script`

#include "game.hpp"
#include "line.hpp"
#include "mod.hpp"
#include "platform.hpp"

#include <vise.hpp>

#include <exception>
#include <string>
#include <string_view>
#include <utility>

namespace {

using namespace lastfm;
using nlohmann::json;

Mod* mod = nullptr; // lives until the process ends, because its worker does

template <void (Mod::*handle)(const json&)>
void VISE_CALL on_event(void*, vise_str_view_t, vise_str_view_t payload)
{
    try {
        (mod->*handle)(json::parse(vise::view(payload)));
    } catch (const std::exception& error) {
        mod->host.log(VISE_LOG_WARN, std::string("lastfm: ") + error.what());
    }
}

void VISE_CALL on_tick(void*, double)
{
    try {
        mod->on_tick();
    } catch (const std::exception& error) {
        mod->host.log(VISE_LOG_WARN, std::string("lastfm: ") + error.what());
    }
}

vise_status_t start(const vise::Host& host)
{
    keep_loaded();
    if (!game::connect(host)) {
        host.log(VISE_LOG_WARN, "lastfm: this version of the game isn't supported");
        return VISE_ERR_NOT_SUPPORTED;
    }

    mod = new Mod(host, prepare_folders());
    constexpr std::pair<std::string_view, vise_event_fn> kEvents[] = {
        {"lastfm.sample", on_event<&Mod::on_sample>},
        {"lastfm.refresh", on_event<&Mod::on_refresh>},
        {"lastfm.press", on_event<&Mod::on_press>},
        {"lastfm.artist_line", on_event<&Mod::on_artist_line>},
        {"lastfm.look_around", on_event<&Mod::on_look_around>},
        {"lastfm.draw_letters", on_event<&Mod::on_draw_letters>},
        {"lastfm.line", on_event<&Mod::on_line>},
    };
    for (const auto& [name, handler] : kEvents) {
        if (name == "lastfm.line" && !plugin_draws_line()) { // VISE only takes so many, from all the mods
            continue;
        }
        vise_handle_t handle{};
        if (const auto status = host.subscribe_event(name, handler, nullptr, &handle); status != VISE_OK) {
            return status;
        }
    }
    return call_every_frame(host, on_tick);
}

} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* api, vise_plugin_info_v1* info)
{
    const vise::Host host(api);
    if (const auto status = host.check(); status != VISE_OK) {
        return status;
    }

    try {
        vise::fill_info(info, "lastfm", LASTFM_VERSION, "Yan");
        return start(host);
    } catch (const std::exception& error) {
        host.log(VISE_LOG_WARN, std::string("lastfm: ") + error.what());
        return VISE_ERR_INTERNAL;
    }
}

// Only when VISE unloads the plugin: closing the game ends the process without asking.
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*)
{
    if (!mod) {
        return;
    }
    try {
        mod->stop();
    } catch (const std::exception& error) {
        mod->host.log(VISE_LOG_WARN, std::string("lastfm: ") + error.what());
    }
}
