#include "hud_letters.hpp"

#include "file_descriptor.hpp"
#include "host.hpp"

#include <vise/swf_raster.hpp>

#include <fcntl.h>

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <string_view>

namespace lastfm {

namespace {

constexpr uint32_t kSmallestLibrary = 500'000;
constexpr uint32_t kBiggestLibrary = 16'000'000;
constexpr size_t kAlignment = 16; // of what a program asks for
constexpr size_t kPage = 4096;
constexpr size_t kPagesAtOnce = 512;
constexpr uint64_t kUsed = 3ull << 62; // in the system's list of pages: in memory, or moved to the disk

struct Block {
    uintptr_t start = 0;
    uintptr_t end = 0;
};

// The memory of PengVIn and its mods. The game's is left out: there are gigabytes of it.
std::vector<Block> find_blocks()
{
    std::vector<Block> blocks;
    std::ifstream maps("/proc/self/maps");
    for (std::string line; std::getline(maps, line);) {
        Block block;
        std::array<char, 5> access{};
        int name_at = 0;
        if (std::sscanf(line.c_str(), "%" SCNxPTR "-%" SCNxPTR " %4s %*s %*s %*s %n", &block.start, &block.end,
                access.data(), &name_at) != 3) {
            continue;
        }
        const std::string_view name = std::string_view(line).substr(name_at);
        const auto fits = [&](uintptr_t end) { return end - block.start >= kSmallestLibrary; };
        if (!fits(block.end) || std::string_view(access.data()) != "rw-p" ||
            !(name.empty() || name == "[heap]" || name.starts_with("[anon:"))) {
            continue;
        }
        while (block.start < block.end) { // the system may join the game's memory to ours
            pengvin_memory_region_t region{};
            region.size = sizeof region;
            if (!pengvin.regions.query(pengvin.regions.ctx, block.start, &region)) {
                break;
            }
            const uintptr_t end = std::min<uintptr_t>(region.base + region.region_size, block.end);
            if (end <= block.start) {
                break;
            }
            if (region.owner == PENGVIN_REGION_OWNER_HOST && fits(end)) {
                blocks.push_back({block.start, end});
            }
            block.start = end;
        }
    }
    return blocks;
}

// Through PengVIn, because the memory may be given back at any moment.
bool read_memory(uintptr_t address, uint8_t* out, size_t size)
{
    return pengvin.memory.read(address, out, size);
}

// A Scaleform file starts with "GFX", a version and its size. What was freed may still look like one, so a letter of
// the font has to be there.
std::vector<uint8_t> copy_library(uintptr_t address, const uint8_t* start)
{
    uint32_t size = 0;
    std::memcpy(&size, start + 4, sizeof size);
    if (std::memcmp(start, "GFX", 3) != 0 || size < kSmallestLibrary || size > kBiggestLibrary) {
        return {};
    }

    std::vector<uint8_t> copy(size);
    constexpr std::array<uint32_t, 1> kLetter{'H'};
    vise::swf::FontRaster font;
    std::string problem;
    if (!read_memory(address, copy.data(), size) ||
        !vise::swf::rasterize_font(copy, "pricedown", 16, kLetter, font, problem) || font.glyphs.empty()) {
        return {};
    }
    return copy;
}

} // namespace

std::vector<uint8_t> copy_font_library()
{
    const FileDescriptor page_list(open("/proc/self/pagemap", O_RDONLY | O_CLOEXEC));
    if (!page_list) {
        return {};
    }

    std::array<uint64_t, kPagesAtOnce> states;
    std::array<uint8_t, kPage> page;
    for (const Block& block : find_blocks()) {
        for (uintptr_t part = block.start; part < block.end; part += kPagesAtOnce * kPage) {
            const size_t count = std::min(kPagesAtOnce, (block.end - part) / kPage);
            const size_t size = count * sizeof states[0];
            if (pread(page_list.get(), states.data(), size, part / kPage * sizeof states[0]) != ssize_t(size)) {
                break;
            }
            for (size_t i = 0; i < count; ++i) {
                const uintptr_t address = part + i * kPage;
                // Reading a page that was never used would make the system keep track of it, and some blocks are huge.
                if (!(states[i] & kUsed) || !read_memory(address, page.data(), page.size())) {
                    continue;
                }
                for (size_t offset = 0; offset < kPage; offset += kAlignment) {
                    if (page[offset] != 'G') {
                        continue;
                    }
                    if (std::vector<uint8_t> library = copy_library(address + offset, &page[offset]);
                        !library.empty()) {
                        return library;
                    }
                }
            }
        }
    }
    return {};
}

} // namespace lastfm
