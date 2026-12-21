// Where VISE meets the mod. The scripts read the radio once a second and send it here, and get back what they may show:
//
//   lastfm.sample       script -> plugin   {elapsed, title, artist, position, length, is_modded}
//   lastfm.refresh      script -> plugin   the script has just started and knows nothing
//   lastfm.sign_in      script -> plugin
//   lastfm.sign_out     script -> plugin
//   lastfm.artist_line  script -> plugin   {artist, title, shown}, or {} for none
//   lastfm.look_around  script -> plugin   {x, y, z}: where to look for radios of the world
//   lastfm.world_radios plugin -> script   {handles}, the answer, in hex
//   lastfm.draw_letters script -> plugin   the script wants the game's letters
//   lastfm.letters      plugin -> script   see `Mod::tell_letters`. There may be no answer
//   lastfm.money        plugin -> script   {opacity, right, top, is_choosing, is_full, home_right, home_top}, see `MoneyHud::View`
//   lastfm.state        plugin -> script   see `Mod::tell_script`

#include "game.hpp"
#include "mod.hpp"

#include <vise.hpp>

#include <windows.h>

#include <exception>
#include <filesystem>
#include <iterator>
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

// Keeps the plugin in memory until the process ends, because the hook and the worker run its code.
HMODULE pin_module()
{
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<const wchar_t*>(&pin_module), &module);
    return module;
}

// The plugin is in <package>/plugins/lastfm.asi.
std::filesystem::path find_package(HMODULE module)
{
    wchar_t path[1024]{};
    GetModuleFileNameW(module, path, static_cast<DWORD>(std::size(path)));
    return std::filesystem::path(path).parent_path().parent_path();
}

vise_status_t start(const vise::Host& host)
{
    const HMODULE module = pin_module();
    if (!game::connect(host)) {
        host.log(VISE_LOG_WARN, "lastfm: this version of the game isn't supported");
        return VISE_ERR_NOT_SUPPORTED;
    }

    // Next to the settings, which VISE keeps. In the package, every save would make VISE read all of its scripts again.
    const std::filesystem::path package = find_package(module);
    const std::filesystem::path data = package.parent_path().parent_path() / "scripts" / ".data" / "lastfm";
    std::filesystem::create_directories(data);

    mod = new Mod(host, package, data);
    constexpr std::pair<std::string_view, vise_event_fn> kEvents[] = {
        {"lastfm.sample", on_event<&Mod::on_sample>},
        {"lastfm.refresh", on_event<&Mod::on_refresh>},
        {"lastfm.sign_in", on_event<&Mod::on_sign_in>},
        {"lastfm.sign_out", on_event<&Mod::on_sign_out>},
        {"lastfm.artist_line", on_event<&Mod::on_artist_line>},
        {"lastfm.look_around", on_event<&Mod::on_look_around>},
        {"lastfm.draw_letters", on_event<&Mod::on_draw_letters>},
    };
    for (const auto& [name, handler] : kEvents) {
        vise_handle_t handle{};
        if (const auto status = host.subscribe_event(name, handler, nullptr, &handle); status != VISE_OK) {
            return status;
        }
    }
    vise_handle_t tick{};
    return host.register_tick(on_tick, nullptr, &tick);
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
    if (mod) {
        mod->stop();
    }
}
