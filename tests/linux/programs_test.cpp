#include "linux/programs.hpp"

#include <doctest/doctest.h>

using namespace lastfm;

TEST_CASE("a program that never ends isn't waited for")
{
    const char* const command[] = {"sh", "-c", "echo start; exec sleep 5"};
    const auto program = start_program(command, "");
    REQUIRE(program);
    CHECK_FALSE(read_output(*program, 100, std::chrono::milliseconds(200)));
}

TEST_CASE("a program that has a lot to say about its errors doesn't get stuck")
{
    const char* const command[] = {"sh", "-c", "head -c 300000 /dev/zero >&2; printf done"};
    const auto program = start_program(command, "");
    REQUIRE(program);
    CHECK(read_output(*program, 100, std::chrono::seconds(20)) == "done");
}
