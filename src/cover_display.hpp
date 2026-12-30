#pragma once

#include "cover.hpp"
#include "picture.hpp"

#include <nlohmann/json.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace lastfm {

// Gives the game the cover of each song. It goes in the place of the one before the last, because the scripts may still
// be drawing the last one with the name of its own song.
class CoverDisplay {
public:
    // `add_picture` in picture.hpp.
    using AddPicture = std::function<std::expected<std::string, PictureProblem>(
        const std::string& name, uint32_t width, uint32_t height, const std::vector<uint8_t>& pixels)>;

    explicit CoverDisplay(AddPicture add_picture);

    // What the scripts draw the cover of the song that is playing with, or null while the game doesn't have it.
    // `found` may be null, or still the cover of another song.
    nlohmann::json show(const std::string& hash, std::shared_ptr<const Cover> found);

    // Tries once for each `show`, on the thread where the game takes pictures. False when it has just given up.
    bool step();

    // Until the game has taken a picture, a cover isn't worth downloading.
    bool is_useful() const;

private:
    struct Place {
        std::string name;
        std::string hash; // empty while it has no cover
        std::string key;
    };

    AddPicture add_picture_;
    std::array<Place, 2> places_{Place{"lastfm_cover_1"}, Place{"lastfm_cover_2"}};
    std::size_t last_shown_ = 0;
    std::shared_ptr<const Cover> waiting_;
    bool is_due_ = false;
    bool has_worked_ = false;
    int refusals_ = 0; // in a row
};

} // namespace lastfm
