#include "game.hpp"

#include "game_call.hpp"

#include <algorithm>
#include <atomic>
#include <deque>

namespace lastfm::game {

namespace {

constexpr uint32_t kBuildTimestamp = 0x6AF783D4;

constexpr uint64_t kTextOffset = 0x010FBF80;
using TextFunction = const char*(GAME_CALL*)(uint32_t label, bool empty_if_missing);

// What the radio menu calls to get the song and the artist playing on an entity.
constexpr uint64_t kTitleOffset = 0x04C0BBD0;
constexpr uint64_t kArtistOffset = 0x04C0BD00;
// They end with an instruction: PengVIn refuses the hook otherwise.
constexpr uint8_t kArtistBytes[] = {0x56, 0x48, 0x83, 0xEC, 0x50, 0x48, 0x8B, 0x01, 0x48, 0x8B, 0x49, 0x08};
using RadioFunction = uint32_t(GAME_CALL*)(const void* entity);

uint64_t base = 0;
TextFunction text_function = nullptr;
RadioFunction title_function = nullptr;
RadioFunction artist_function = nullptr; // the original, behind our hook

std::deque<ArtistLine> lines; // the game may still be reading an old one, so they are never freed
std::atomic<const ArtistLine*> current_line = nullptr;

// Runs on the game's threads, without VISE's protection: it can't log, allocate or call natives.
uint32_t GAME_CALL artist_hook(const void* entity)
{
    const uint32_t artist = artist_function(entity);
    const ArtistLine* line = current_line.load(std::memory_order_acquire);
    if (artist != 0 && line && artist == line->artist && title_function(entity) == line->title) {
        return line->shown;
    }
    return artist;
}

} // namespace

bool connect(const vise::Host& host)
{
    vise_target_image_info_v1 image{};
    if (host.target_image(&image) != VISE_OK || image.coff_timestamp != kBuildTimestamp) {
        return false;
    }

    base = image.base_address;
    text_function = reinterpret_cast<TextFunction>(base + kTextOffset);
    title_function = reinterpret_cast<RadioFunction>(base + kTitleOffset);

    vise_handle_t hook{};
    if (host.register_hook(kArtistOffset, &artist_hook, &artist_function, &hook, kArtistBytes) != VISE_OK) {
        host.log(VISE_LOG_WARN, "lastfm: the radio won't show the scrobbles, another mod may be changing it");
    }
    return true;
}

uint64_t image_base()
{
    return base;
}

std::string read_text(uint32_t label)
{
    const char* text = label != 0 ? text_function(label, true) : nullptr;
    return text ? text : "";
}

void show_artist_line(const ArtistLine& line)
{
    current_line.store(&lines.emplace_back(line), std::memory_order_release);
}

void clear_artist_line()
{
    current_line.store(nullptr, std::memory_order_release);
}

uint32_t original_artist(uint32_t label)
{
    const auto is_shown = [label](const ArtistLine& line) { return line.shown == label; };
    const auto line = std::find_if(lines.rbegin(), lines.rend(), is_shown);
    return line == lines.rend() ? label : line->artist;
}

} // namespace lastfm::game
