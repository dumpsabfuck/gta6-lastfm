#include "cover_display.hpp"

#include <utility>

namespace lastfm {

namespace {

constexpr int kMostRefusals = 10; // one a second

} // namespace

CoverDisplay::CoverDisplay(AddPicture add_picture) : add_picture_(std::move(add_picture)) {}

nlohmann::json CoverDisplay::show(const std::string& hash, std::shared_ptr<const Cover> found)
{
    waiting_.reset();
    is_due_ = false;
    if (hash.empty()) {
        return nullptr;
    }
    for (std::size_t i = 0; i < places_.size(); ++i) {
        if (places_[i].hash == hash) {
            last_shown_ = i;
            return {{"key", places_[i].key}, {"name", places_[i].name}};
        }
    }
    if (found && found->hash == hash) {
        waiting_ = std::move(found);
    }
    is_due_ = (waiting_ || !has_worked_) && refusals_ < kMostRefusals;
    return nullptr;
}

bool CoverDisplay::step()
{
    if (!std::exchange(is_due_, false)) {
        return true;
    }

    static const Image kTrial{1, 1, {0, 0, 0, 0}};
    const Image& image = waiting_ ? waiting_->image : kTrial;
    Place& place = places_[1 - last_shown_];
    const auto key = add_picture_(place.name, image.width, image.height, image.pixels);
    if (!key) {
        return key.error() != PictureProblem::refused || ++refusals_ < kMostRefusals;
    }
    has_worked_ = true;
    refusals_ = 0;
    place.hash = waiting_ ? waiting_->hash : "";
    place.key = *key;
    return true;
}

bool CoverDisplay::is_useful() const
{
    return has_worked_ && refusals_ < kMostRefusals;
}

} // namespace lastfm
