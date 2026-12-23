#include "platform.hpp"

#include "host.hpp"
#include "programs.hpp"

#include <sys/stat.h>

#include <atomic>
#include <cerrno>
#include <system_error>

namespace lastfm {

namespace {

std::atomic<vise_tick_fn> frame_function = nullptr;

} // namespace

// Not in the package, which an update replaces. The settings are with VISE, which keeps them.
Folders prepare_folders()
{
    const std::string_view root(reinterpret_cast<const char*>(pengvin.data_dir.data), pengvin.data_dir.len);
    const std::filesystem::path data = std::filesystem::path(root) / "account";
    if ((mkdir(data.c_str(), 0700) != 0 && errno != EEXIST) || chmod(data.c_str(), 0700) != 0) {
        throw std::system_error(errno, std::generic_category(), "can't create the account's folder");
    }
    return {.icon = "lib/lastfm/icon.png", .data = data}; // from the folder VISE copies the scripts to
}

// PengVIn never takes a mod's library out of memory.
void keep_loaded() {}

// Not by VISE: it retires a plugin that touches memory that isn't there, before `run_guarded` can do anything about it.
// PengVIn calls the mod on the same thread, and its own protection works there.
vise_status_t call_every_frame(const vise::Host&, vise_tick_fn tick)
{
    frame_function = tick;
    return VISE_OK;
}

void run_frame(double elapsed) noexcept
{
    if (const vise_tick_fn tick = frame_function) {
        tick(nullptr, elapsed);
    }
}

// Through a shell, or the browser would lose its outputs as soon as we stop reading them, and could close.
void open_browser(const std::string& url)
{
    const char* const command[] = {"sh", "-c", "exec xdg-open \"$1\" >/dev/null 2>&1", "sh", url.c_str()};
    start_program(command, "");
}

} // namespace lastfm
