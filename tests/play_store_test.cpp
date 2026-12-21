#include "play_store.hpp"

#include "temporary_folder.hpp"

#include <doctest/doctest.h>

#include <ctime>

using namespace lastfm;

namespace {

Play heard(const std::string& title, double listened, int64_t started = std::time(nullptr))
{
    return {.song = {"Artist", title}, .started = started, .listened = listened, .length = 200};
}

} // namespace

TEST_CASE("plays survive closing the game, and are over")
{
    const TemporaryFolder folder;
    {
        PlayStore store(folder.path / "plays.json");
        store.add(heard("One", 10));
        store.add(heard("One", 50));
        store.save();
    }

    const PlayStore store(folder.path / "plays.json");
    REQUIRE(store.plays().size() == 1);
    CHECK(store.plays()[0].listened == 50);
    CHECK(store.plays()[0].ended);
}

TEST_CASE("plays too old for Last.fm are left behind")
{
    const TemporaryFolder folder;
    PlayStore store(folder.path / "plays.json");
    store.add(heard("Old", 200, std::time(nullptr) - 20 * 24 * 60 * 60));
    store.save();
    CHECK(PlayStore(folder.path / "plays.json").plays().empty());
}

TEST_CASE("a forgotten play doesn't come back while the song goes on")
{
    const TemporaryFolder folder;
    PlayStore store(folder.path / "plays.json");
    store.add(heard("One", 100, 1));
    store.forget(heard("One", 100, 1));
    store.add(heard("One", 150, 1));
    CHECK(store.plays().empty());
}

TEST_CASE("plays go to the first account, and never to another one")
{
    const TemporaryFolder folder;
    PlayStore store(folder.path / "plays.json");
    store.add(heard("One", 100));
    store.set_owner("player");
    CHECK(store.plays().size() == 1);
    store.set_owner("someone else");
    CHECK(store.plays().empty());
}
