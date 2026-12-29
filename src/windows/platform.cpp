#include "platform.hpp"

#include "line.hpp"
#include "picture.hpp"

#include <windows.h>

#include <shellapi.h>

#include <filesystem>
#include <iterator>

namespace lastfm {

namespace {

HMODULE plugin_module(DWORD flags)
{
    HMODULE module = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | flags,
        reinterpret_cast<const wchar_t*>(&plugin_module), &module);
    return module;
}

// The plugin is in <package>/plugins/lastfm.asi.
std::filesystem::path find_package()
{
    wchar_t path[1024]{};
    GetModuleFileNameW(plugin_module(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT), path,
        static_cast<DWORD>(std::size(path)));
    return std::filesystem::path(path).parent_path().parent_path();
}

std::string to_utf8(const std::filesystem::path& path)
{
    const std::u8string text = path.generic_u8string();
    return {text.begin(), text.end()};
}

} // namespace

void keep_loaded()
{
    plugin_module(GET_MODULE_HANDLE_EX_FLAG_PIN);
}

Folders prepare_folders()
{
    // Next to the settings, which VISE keeps. In the package, every save would make VISE read all of its scripts again.
    const std::filesystem::path package = find_package();
    const std::filesystem::path data = package.parent_path().parent_path() / "scripts" / ".data" / "lastfm";
    std::filesystem::create_directories(data);
    return {.icon = to_utf8(package / "assets" / "icon.png"), .data = data}; // VISE only takes a full path for map icons
}

vise_status_t call_every_frame(const vise::Host& host, vise_tick_fn tick)
{
    vise_handle_t handle{};
    return host.register_tick(tick, nullptr, &handle);
}

bool plugin_draws_line()
{
    return false;
}

void show_line(const nlohmann::json&) {}

std::optional<std::string> add_letters(const std::string& name, uint32_t width, uint32_t height,
    const std::vector<uint8_t>& pixels)
{
    const auto key = add_picture(name, width, height, pixels);
    return key ? std::optional(*key) : std::nullopt;
}

void open_browser(const std::string& url)
{
    ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

} // namespace lastfm
