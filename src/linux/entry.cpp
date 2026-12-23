// The mod as PengVIn knows it. It tells VISE where the plugin and the scripts are, and VISE runs them as on Windows.

#include "host.hpp"

#include <nlohmann/json.hpp>
#include <vise.hpp>

#include <cstdint>
#include <exception>
#include <format>
#include <string>
#include <string_view>

VISE_PLUGIN_ENTRY(const vise_host_api_v1* api, vise_plugin_info_v1* info);
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* api);

namespace {

using lastfm::pengvin;
using nlohmann::json;

uint64_t ready_subscription = 0;

pengvin_utf8_t to_utf8(std::string_view text)
{
    return {reinterpret_cast<const uint8_t*>(text.data()), text.size()};
}

std::string to_string(pengvin_utf8_t text)
{
    return {reinterpret_cast<const char*>(text.data), text.len};
}

template <typename Function>
std::string address_of(Function* function)
{
    return std::format("{:#x}", reinterpret_cast<uintptr_t>(function));
}

void emit(std::string_view name, const json& message)
{
    const std::string text = message.dump();
    pengvin.events.emit(pengvin.events.ctx, to_utf8(name), to_utf8(text), PENGVIN_EVENT_EXCLUDE_SELF);
}

// VISE ignores what it already knows.
void register_mod() noexcept
{
    try {
        const std::string folder = to_string(pengvin.mod_dir);
        emit("vise:register_plugin", {
            {"name", "lastfm"},
            {"dir", folder},
            {"init", address_of(&vise_plugin_init)},
            {"shutdown", address_of(&vise_plugin_shutdown)},
        });
        emit("vise:register_scripts", {{"name", "lastfm"}, {"dir", folder + "/scripts"}});
    } catch (const std::exception& error) {
        pengvin.log(pengvin.ctx, PENGVIN_LOG_ERROR, to_utf8(error.what()));
    }
}

void on_vise_ready(uintptr_t, pengvin_utf8_t, pengvin_utf8_t)
{
    register_mod();
}

void on_tick(uintptr_t, uint32_t, double elapsed, bool)
{
    lastfm::run_frame(elapsed);
}

void on_overlay(uintptr_t, const pengvin_overlay_t* overlay)
{
    try {
        lastfm::draw_line(*overlay);
    } catch (const std::exception& error) {
        pengvin.log(pengvin.ctx, PENGVIN_LOG_ERROR, to_utf8(error.what()));
    }
}

// VISE may also call the plugin's, and twice does no harm.
void on_shutdown(uintptr_t)
{
    if (ready_subscription != 0) {
        pengvin.events.unsubscribe(pengvin.events.ctx, ready_subscription);
    }
    vise_plugin_shutdown(nullptr);
}

} // namespace

extern "C" __attribute__((visibility("default"))) bool pengvin_mod_entry(
    const pengvin_host_api_t* host, pengvin_mod_callbacks_t* callbacks)
{
    if (host->abi_version != PENGVIN_MOD_ABI_VERSION || host->size < sizeof(pengvin_host_api_t)) {
        return false;
    }

    pengvin = *host;
    callbacks->size = sizeof *callbacks;
    callbacks->tick = on_tick;
    callbacks->overlay = on_overlay;
    callbacks->shutdown = on_shutdown;
    ready_subscription = pengvin.events.subscribe(pengvin.events.ctx, to_utf8("vise:ready"), on_vise_ready, 0);
    register_mod();
    return true;
}
