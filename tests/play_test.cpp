#include "play.hpp"

#include <doctest/doctest.h>

using namespace lastfm;

namespace {

Play heard(double listened, double length, bool ended = false)
{
    return {.song = {"Artist", "Title"}, .started = 1, .listened = listened, .length = length, .ended = ended};
}

} // namespace

TEST_CASE("a song counts after half of it")
{
    CHECK(judge(heard(99, 200), 0) == Verdict::wait);
    CHECK(judge(heard(100, 200), 0) == Verdict::scrobble);
    CHECK(judge(heard(99, 200, true), 0) == Verdict::discard);
}

TEST_CASE("a long song counts after four minutes")
{
    CHECK(judge(heard(240, 900), 0) == Verdict::scrobble);
}

TEST_CASE("a song of 30 seconds or less never counts")
{
    CHECK(judge(heard(30, 30), 0) == Verdict::discard);
}

TEST_CASE("the game's length comes before the one Last.fm knows")
{
    CHECK(judge(heard(100, 200), 420) == Verdict::scrobble);
    CHECK(judge(heard(70, 0), 133) == Verdict::scrobble);
}

TEST_CASE("the progress goes up to where the song counts")
{
    CHECK(progress(heard(50, 200), 0) == 0.5);
    CHECK(progress(heard(60, 0), 0) == 0.25);
    CHECK(progress(heard(45, 0), 180) == 0.5);
    CHECK(progress(heard(10, 30), 0) == std::nullopt);
}

TEST_CASE("without any length, it takes four minutes")
{
    CHECK(judge(heard(239, 0), 0) == Verdict::wait);
    CHECK(judge(heard(240, 0), 0) == Verdict::scrobble);
}
