#include "play.hpp"

#include <algorithm>

namespace lastfm {

double length_of(const Play& play, double known_length)
{
    return play.length > 0 ? play.length : known_length;
}

Verdict judge(const Play& play, double known_length)
{
    const double length = length_of(play, known_length);
    if (length > 0 && length <= kShortestSong) {
        return Verdict::discard;
    }

    const double needed = length > 0 ? std::min(length / 2, kLongestWait) : kLongestWait;
    if (play.listened >= needed) {
        return Verdict::scrobble;
    }

    return play.ended ? Verdict::discard : Verdict::wait;
}

} // namespace lastfm
