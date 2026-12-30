#include "world_radio.hpp"

#include "game_call.hpp"
#include "guard.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <format>
#include <iterator>

namespace lastfm {

namespace {

constexpr float kRange = 25; // metres. A loud car with an open door is heard from about here
constexpr uint32_t kEntitiesPerStep = 2000;

constexpr struct {
    uint64_t offset;
    uint32_t entity_size;
} kLists[] = {
    {0x0ABBE2E8, 0x110}, // objects
    {0x0ABBE8C8, 0x100}, // vehicles
};
constexpr uint32_t kMaxCapacity = 65536;

struct EntityList {
    uint64_t entities;
    uint32_t entity_size;
    uint32_t capacity;
    uint32_t used;
    uint32_t reserved;
    uint64_t pages;
    uint64_t next_free;
    uint64_t slots; // one number for each entity, with the bits of `in_use` when there is one
    uint32_t in_use;
};

// What the game calls to answer _GET_ENTITY_RADIO_STATION, from an entity instead of a handle. Going by handles,
// everything nearby would need one, and the game keeps them.
constexpr uint64_t kEmitterOffset = 0x01977810;
constexpr uint64_t kEmitterStationOffset = 0x0245D1B0;
constexpr uint64_t kAudioOffset = 0x01BE5130;
constexpr uint64_t kHandleOffset = 0x002A6520;

struct alignas(16) Pair {
    uint64_t low = 0;
    uint64_t high = 0;
};
struct EmitterStation {
    uint64_t station = 0;
    uint64_t rest[2]{};
};
using EmitterFunction = bool(GAME_CALL*)(uint64_t entity, Pair* emitter);
using EmitterStationFunction = void(GAME_CALL*)(EmitterStation* station, const Pair* emitter);
using AudioFunction = uint64_t(GAME_CALL*)(uint64_t entity);
constexpr int kCreateHandle = 2;

template <typename T>
T read(uint64_t address) noexcept
{
    return *reinterpret_cast<const T*>(address);
}

// Empty when it isn't what we know.
EntityList read_list(uint64_t image_base, uint32_t index) noexcept
{
    const auto list = read<EntityList>(read<uint64_t>(image_base + kLists[index].offset));
    const bool is_known = list.entity_size == kLists[index].entity_size && list.capacity <= kMaxCapacity && list.in_use != 0;
    return is_known ? list : EntityList{};
}

// 0 when there is none in that place.
uint64_t entity_at(const EntityList& list, uint32_t index) noexcept
{
    if (index >= list.capacity || (read<uint32_t>(list.slots + 4ull * index) & list.in_use) != list.in_use) {
        return 0;
    }
    return list.entities + uint64_t{list.entity_size} * index;
}

float distance_to(uint64_t entity, const Position& center) noexcept
{
    // The position is inside a square of the map, 32 metres wide.
    const float x = read<float>(entity + 0x70) + 32.0f * read<int16_t>(entity + 0x7C) - center.x;
    const float y = read<float>(entity + 0x74) + 32.0f * read<int16_t>(entity + 0x7E) - center.y;
    const float z = read<float>(entity + 0x78) - center.z;
    return std::sqrt(x * x + y * y + z * z);
}

} // namespace

void WorldRadio::look_around(const Position& position)
{
    if (!center_) {
        center_ = position;
        list_ = 0;
        next_ = 0;
        found_ = {};
    }
}

std::optional<std::vector<std::string>> WorldRadio::step()
{
    if (!center_) {
        return std::nullopt;
    }
    if (list_ < std::size(kLists)) {
        search();
    }
    if (list_ < std::size(kLists)) {
        return std::nullopt;
    }

    const auto end = found_.radios + found_.count;
    std::sort(found_.radios, end, [](const Radio& a, const Radio& b) { return a.distance < b.distance; });

    std::vector<std::string> handles;
    for (auto radio = found_.radios; radio != end; ++radio) {
        if (const auto handle = find_handle(*radio)) {
            handles.push_back(std::format("{:016x}{:016x}", std::byteswap(handle->low), std::byteswap(handle->high)));
        }
    }
    center_.reset();
    return handles;
}

// The game may take an entity away while we look at it. Then the search goes on in the next list.
void WorldRadio::search() noexcept
{
    bool is_done = true;
    guarded([&] { is_done = search_list(); });
    if (is_done) {
        next_ = 0;
        ++list_;
    }
}

// Returns true at the end of the list.
bool WorldRadio::search_list()
{
    const EntityList list = read_list(image_base_, list_);
    const uint32_t end = std::min(next_ + kEntitiesPerStep, list.capacity);
    for (; next_ < end; ++next_) {
        if (const auto distance = radio_distance(entity_at(list, next_))) {
            add({list_, next_, *distance});
        }
    }
    return next_ >= list.capacity;
}

// With no room left, the farthest gives its place.
void WorldRadio::add(const Radio& radio) noexcept
{
    if (found_.count < std::size(found_.radios)) {
        found_.radios[found_.count++] = radio;
        return;
    }
    const auto farthest = std::ranges::max_element(found_.radios, {}, &Radio::distance);
    if (radio.distance < farthest->distance) {
        *farthest = radio;
    }
}

// Empty when there is no radio there, or it is out of range.
std::optional<float> WorldRadio::radio_distance(uint64_t entity) const
{
    if (entity == 0) {
        return std::nullopt;
    }
    const float distance = distance_to(entity, *center_);
    return distance <= kRange && has_station(entity) ? std::optional(distance) : std::nullopt;
}

// Looks again, because it was found some frames ago and something else may be in its place.
std::optional<WorldRadio::Handle> WorldRadio::find_handle(const Radio& radio) const noexcept
{
    using HandleFunction = void(GAME_CALL*)(uint64_t entity, Handle* handle, int mode);
    std::optional<Handle> found;
    const bool is_safe = guarded([&] {
        const uint64_t entity = entity_at(read_list(image_base_, radio.list), radio.index);
        if (!radio_distance(entity)) {
            return;
        }
        Handle handle;
        reinterpret_cast<HandleFunction>(image_base_ + kHandleOffset)(entity, &handle, kCreateHandle);
        found = handle;
    });
    return is_safe ? found : std::nullopt;
}

bool WorldRadio::has_station(uint64_t entity) const
{
    uint64_t station = 0;
    Pair emitter;
    if (reinterpret_cast<EmitterFunction>(image_base_ + kEmitterOffset)(entity, &emitter)) {
        EmitterStation found;
        reinterpret_cast<EmitterStationFunction>(image_base_ + kEmitterStationOffset)(&found, &emitter);
        station = found.station;
    } else if (const uint64_t audio = reinterpret_cast<AudioFunction>(image_base_ + kAudioOffset)(entity)) {
        station = read<uint64_t>(audio + 0x1C0);
    }

    const uint64_t settings = station != 0 ? read<uint64_t>(station + 0x360) : 0;
    return settings != 0 && read<uint32_t>(settings + 8) != 0;
}

} // namespace lastfm
