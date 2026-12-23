#include "guard.hpp"

#include <doctest/doctest.h>

using namespace lastfm;

TEST_CASE("memory that isn't there stops what was reading it, and nothing else")
{
    const volatile int* nowhere = reinterpret_cast<const int*>(16);
    int reached = 0;
    CHECK_FALSE(guarded([&] {
        reached = 1;
        reached = *nowhere;
        reached = 3;
    }));
    CHECK(reached == 1);
    CHECK(guarded([&] { reached = 4; }));
    CHECK(reached == 4);
}
