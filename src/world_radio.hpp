#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// The radios of the world: speakers, boomboxes, phones and other people's cars. The game's own search leaves most of the
// objects out, so this goes through its lists.
namespace lastfm {

struct Position {
    float x = 0;
    float y = 0;
    float z = 0;
};

class WorldRadio {
public:
    // Only for a build the mod knows, because it reads the game's memory.
    explicit WorldRadio(uint64_t image_base) : image_base_(image_base) {}

    // Starts a search around a position, if there isn't one going on.
    void look_around(const Position& position);

    // Goes on with the search. A few entities at a time, because they are too many for a single frame. When it ends,
    // returns the ones tuned to a station, the closest first, on or off, each as the 32 hex digits of its handle.
    std::optional<std::vector<std::string>> step();

private:
    struct Radio {
        uint32_t list = 0;
        uint32_t index = 0;
        float distance = 0;
    };
    struct Found {
        Radio radios[16];
        uint32_t count = 0;
    };
    struct alignas(16) Handle {
        uint64_t low = 0;
        uint64_t high = 0;
    };

    void search() noexcept;
    bool search_list();
    void add(const Radio& radio) noexcept;
    std::optional<float> radio_distance(uint64_t entity) const;
    std::optional<Handle> find_handle(const Radio& radio) const noexcept;
    bool has_station(uint64_t entity) const;

    uint64_t image_base_;
    std::optional<Position> center_;
    uint32_t list_ = 0;
    uint32_t next_ = 0;
    Found found_;
};

} // namespace lastfm
