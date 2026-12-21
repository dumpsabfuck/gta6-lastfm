#include "picture.hpp"

#include <vise/game_ui.hpp>

#include <windows.h>

#include <format>

namespace lastfm {

std::optional<std::string> add_picture(const std::string& name, uint32_t width, uint32_t height,
    const std::vector<uint8_t>& pixels)
{
    using GetApi = int VISE_CALL(void* api, uint32_t size);
    const auto get_api = reinterpret_cast<GetApi*>(
        GetProcAddress(GetModuleHandleW(L"vise_core.dll"), "vise_core_get_gameui_api"));

    vise_gameui_api_v1 api{};
    uint64_t key = 0;
    if (!get_api(&api, sizeof api) ||
        api.picture_rgba(api.ctx, name.c_str(), width, height, pixels.data(), pixels.size(), &key) != VISE_OK) {
        return std::nullopt;
    }
    return std::format("0x{:016X}", key);
}

} // namespace lastfm
