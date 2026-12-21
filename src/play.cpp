#include "play.hpp"

#include <algorithm>

namespace lastfm {

double length_of(const Play& play, double known_length)
{
    return play.length > 0 ? play.length : known_length;
}

std::optional<double> progress(const Play& play, double known_length)
{
    const double length = length_of(play, known_length);
    if (length > 0 && length <= kShortestSong) {
        return std::nullopt;
    }
    return play.listened / (length > 0 ? std::min(length / 2, kLongestWait) : kLongestWait);
}

Verdict judge(const Play& play, double known_length)
{
    const auto heard = progress(play, known_length);
    if (!heard) {
        return Verdict::discard;
    }
    if (*heard >= 1) {
        return Verdict::scrobble;
    }
    return play.ended ? Verdict::discard : Verdict::wait;
}

} // namespace lastfm
