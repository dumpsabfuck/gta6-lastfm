// lastfm-lock.asi, for the engines (tequila, larp-more-better) that put their own function in place of the game's lock. It
// works the same, but VISE compares its first bytes with the game's and, as they differ, turns the phone, the notices and the
// pictures off. This makes VISE take any bytes where those engines write, for all the mods.
//
// The engine may do it before or after this runs, so it runs in all of them. In the others the game's bytes still match.
//
// VISE only starts early, before it compares, what is in its `plugins` folder, so this can't be in the package. It has
// nothing else to do, and VISE takes a plugin without `vise_plugin_init`.

#include "lock_text.hpp"

#include <windows.h>

#include <cstring>

struct vise_target_image_info_v1; // from VISE's SDK

// Since VISE 1.0.0. It runs on the thread that compares the bytes later, and no other reads the text.
extern "C" __declspec(dllexport) void vise_plugin_start_early(const vise_target_image_info_v1*)
{
    auto* const vise = reinterpret_cast<char*>(GetModuleHandleW(L"vise_core.dll"));
    if (!vise) {
        return;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(vise);
    const auto* headers = reinterpret_cast<const IMAGE_NT_HEADERS64*>(vise + dos->e_lfanew);
    const auto* section = IMAGE_FIRST_SECTION(headers);
    for (int left = headers->FileHeader.NumberOfSections; left > 0; --left, ++section) {
        if (std::strncmp(reinterpret_cast<const char*>(section->Name), ".rdata", sizeof section->Name) != 0) {
            continue;
        }
        char* const data = vise + section->VirtualAddress;
        const std::size_t place = lastfm::find_lock_text({data, section->Misc.VirtualSize});
        DWORD access = 0;
        if (place != std::string_view::npos &&
            VirtualProtect(data + place, sizeof lastfm::kAnyLockText, PAGE_READWRITE, &access)) {
            std::memcpy(data + place, lastfm::kAnyLockText, sizeof lastfm::kAnyLockText);
            VirtualProtect(data + place, sizeof lastfm::kAnyLockText, access, &access);
        }
        return;
    }
}
