#pragma once

#include <vise.hpp>

#include <filesystem>
#include <string>

// What the plugin does in its own way on each system, in src/windows and src/linux.
namespace lastfm {

struct Folders {
    std::string icon;           // the picture, the way VISE takes it for map icons
    std::filesystem::path data; // the account, the plays that wait and the covers
};
Folders prepare_folders();

// Keeps the plugin in memory until the process ends, because the hook and the worker run its code.
void keep_loaded();

vise_status_t call_every_frame(const vise::Host& host, vise_tick_fn tick);

void open_browser(const std::string& url);

} // namespace lastfm
