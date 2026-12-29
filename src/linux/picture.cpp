#include "picture.hpp"

#include "host.hpp"

#include <nlohmann/json.hpp>
#include <vise/game_ui.hpp>

#include <atomic>
#include <charconv>
#include <cstddef>
#include <format>

namespace lastfm {

namespace {

std::atomic<const vise_gameui_api_v1*> game_ui = nullptr; // in VISE, which never takes it away

// {"api": "0x..."}
void on_game_ui(uintptr_t, pengvin_utf8_t, pengvin_utf8_t payload)
{
    const auto message = nlohmann::json::parse(payload.data, payload.data + payload.len, nullptr, false);
    const auto api = message.find("api"); // the end when it isn't an object
    if (api == message.end() || !api->is_string()) {
        return;
    }
    const std::string text = *api;
    uintptr_t address = 0;
    if (text.starts_with("0x")) {
        std::from_chars(text.data() + 2, text.data() + text.size(), address, 16);
    }
    game_ui = reinterpret_cast<const vise_gameui_api_v1*>(address);
}

// VISE tells the other mods with an event, and only once it is ready: whoever gets nothing has to ask again.
const vise_gameui_api_v1* find_game_ui()
{
    static uint64_t subscription = 0;
    const auto& events = pengvin.events;
    if (!game_ui) {
        if (subscription == 0) {
            subscription = events.subscribe(events.ctx, PENGVIN_UTF8_LIT("vise.gameui.ready"), on_game_ui, 0);
        }
        events.emit(events.ctx, PENGVIN_UTF8_LIT("vise.gameui.query"), PENGVIN_UTF8_LIT("{}"),
            PENGVIN_EVENT_EXCLUDE_SELF);
    }
    return game_ui;
}

} // namespace

std::expected<std::string, PictureProblem> add_picture(const std::string& name, uint32_t width, uint32_t height,
    const std::vector<uint8_t>& pixels)
{
    constexpr size_t kNeeded = offsetof(vise_gameui_api_v1, picture_rgba) + sizeof(vise_gameui_api_v1::picture_rgba);
    const vise_gameui_api_v1* const api = find_game_ui();
    if (!api) {
        return std::unexpected(PictureProblem::not_ready);
    }
    if (api->size < kNeeded) { // an older VISE
        return std::unexpected(PictureProblem::refused);
    }
    uint64_t key = 0;
    const vise_status_t status =
        api->picture_rgba(api->ctx, name.c_str(), width, height, pixels.data(), pixels.size(), &key);
    if (status != VISE_OK) {
        return std::unexpected(status == VISE_ERR_UNAVAILABLE ? PictureProblem::not_ready : PictureProblem::refused);
    }
    return std::format("0x{:016X}", key);
}

} // namespace lastfm
