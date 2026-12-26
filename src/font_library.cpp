#include "hud_letters.hpp"

#include "game_call.hpp"
#include "guard.hpp"

#include <algorithm>

namespace lastfm {

namespace {

constexpr char kPath[] = "platform:/data/ui/scaleform/scaleform_fontlib.rpf";
constexpr uint32_t kLatinFonts = 2; // gfxfontlib_efigs.gfx, which the game doesn't find by name
constexpr int32_t kBiggestLibrary = 16'000'000;

// What the game keeps an archive open with, for as long as it needs it.
struct Archive {
    uint64_t source = 0;
    uint64_t files = 0; // 0 when it didn't open
};
constexpr uint64_t kOpenOffset = 0x00FC20B0;
constexpr uint64_t kCloseOffset = 0x056DD4B0;
using OpenFunction = Archive*(GAME_CALL*)(Archive* archive, const char* path, bool is_listed);
using CloseFunction = void(GAME_CALL*)(Archive* archive);

// What the game calls for one of its files, by its place in the archive.
constexpr uint64_t kOpenFileOffset = 0x015DBD90;
constexpr uint64_t kSizeOffset = 0x00049180;
constexpr uint64_t kReadOffset = 0x00314330;
constexpr uint64_t kCloseFileOffset = 0x009DF730;
using OpenFileFunction = uint64_t(GAME_CALL*)(uint64_t files, uint32_t place);
using SizeFunction = int32_t(GAME_CALL*)(uint64_t files, uint64_t file);
using ReadFunction = int32_t(GAME_CALL*)(uint64_t files, uint64_t file, uint8_t* out, int32_t size);
using CloseFileFunction = int32_t(GAME_CALL*)(uint64_t files, uint64_t file);

} // namespace

std::vector<uint8_t> read_font_library(uint64_t image_base)
{
    Archive archive;
    uint64_t file = 0;
    int32_t size = 0;
    bool is_safe = guarded([&] {
        reinterpret_cast<OpenFunction>(image_base + kOpenOffset)(&archive, kPath, true);
        if (archive.files != 0) {
            file = reinterpret_cast<OpenFileFunction>(image_base + kOpenFileOffset)(archive.files, kLatinFonts);
        }
        if (file != 0) {
            size = reinterpret_cast<SizeFunction>(image_base + kSizeOffset)(archive.files, file);
        }
    });

    std::vector<uint8_t> library(is_safe && size <= kBiggestLibrary ? std::max(size, 0) : 0);
    const auto wanted = static_cast<int32_t>(library.size());
    int32_t done = 0;
    is_safe = guarded([&] {
        int32_t got = 1;
        while (done < wanted && got > 0) {
            got = reinterpret_cast<ReadFunction>(image_base + kReadOffset)(
                archive.files, file, library.data() + done, wanted - done);
            done += std::max(got, 0);
        }
    });

    // Each on its own, so that the game failing above leaves nothing open.
    if (file != 0) {
        guarded([&] { reinterpret_cast<CloseFileFunction>(image_base + kCloseFileOffset)(archive.files, file); });
    }
    guarded([&] { reinterpret_cast<CloseFunction>(image_base + kCloseOffset)(&archive); });

    if (!is_safe || done != wanted) {
        library.clear();
    }
    return library;
}

} // namespace lastfm
