#include "hud_letters.hpp"

#include <windows.h>

#include <cstring>

namespace lastfm {

namespace {

constexpr size_t kSmallestLibrary = 500'000;
constexpr size_t kLongestHeader = 64; // what may come before the file in its block of memory

// A Scaleform file starts with "GFX", a version and its size.
uint32_t library_size(const uint8_t* start)
{
    uint32_t size = 0;
    if (std::memcmp(start, "GFX", 3) == 0) {
        std::memcpy(&size, start + 4, sizeof size);
    }
    return size;
}

} // namespace

std::vector<uint8_t> copy_font_library()
{
    const HANDLE heap = GetProcessHeap();
    if (!HeapLock(heap)) {
        return {};
    }

    const uint8_t* library = nullptr;
    size_t size = 0;
    PROCESS_HEAP_ENTRY block{};
    while (!library && HeapWalk(heap, &block)) {
        if (!(block.wFlags & PROCESS_HEAP_ENTRY_BUSY) || block.cbData < kSmallestLibrary) {
            continue;
        }
        const auto* data = static_cast<const uint8_t*>(block.lpData);
        for (size_t offset = 0; offset < kLongestHeader; offset += 8) {
            size = library_size(data + offset);
            if (size >= kSmallestLibrary && offset + size <= block.cbData) {
                library = data + offset;
                break;
            }
        }
    }

    std::vector<uint8_t> copy;
    if (library) {
        copy.assign(library, library + size);
    }
    HeapUnlock(heap);
    return copy;
}

} // namespace lastfm
