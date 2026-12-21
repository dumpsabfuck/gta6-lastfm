#include "scrobbler.hpp"

#include "fake_lastfm.hpp"
#include "temporary_folder.hpp"

#include <doctest/doctest.h>

#include <ctime>

using namespace lastfm;

namespace {

struct Sending {
    TemporaryFolder folder;
    FakeLastfm web;
    LastfmApi api = web.api();
    PlayStore store{folder.path / "plays.json"};
    Scrobbler scrobbler{api, store, {"player", "SESSION"}, [](const std::string&) {}};

    Play hear(const Song& song, double listened = 150)
    {
        const Play play{.song = song, .started = std::time(nullptr), .listened = listened, .length = 200};
        store.add(play);
        return play;
    }

    void run(double from, double to)
    {
        for (double clock = from; clock < to; ++clock) {
            scrobbler.step(clock, std::nullopt, true);
        }
    }
};

const Song kPanama{"VAN HALEN", "PANAMA"};
const FakeLastfm::Track kPanamaTrack{.artist = "Van Halen", .title = "Panama", .plays = 7};

} // namespace

TEST_CASE("a song is sent once, by the names Last.fm uses")
{
    Sending test;
    test.web.tracks[{"VAN HALEN", "PANAMA"}] = kPanamaTrack;
    test.hear(kPanama, 90);
    test.run(0, 1);
    CHECK(test.web.sent("track.scrobble").empty());

    test.hear(kPanama, 100);
    test.run(1, 5);
    test.hear(kPanama, 200);
    test.run(5, 10);
    const auto sent = test.web.sent("track.scrobble");
    REQUIRE(sent.size() == 1);
    CHECK(sent[0].at("artist") == "Van Halen");
    CHECK(sent[0].at("track") == "Panama");
    CHECK(sent[0].at("chosenByUser") == "0");
    CHECK(test.scrobbler.sent() == 1);
    CHECK(test.scrobbler.catalog().plays().at(kPanama) == 8);
}

TEST_CASE("a song Last.fm doesn't know goes by the game's names")
{
    Sending test;
    test.hear({"NEW ARTIST FT. FRIEND", "NEW SONG"});
    test.run(0, 1);
    const auto sent = test.web.sent("track.scrobble");
    REQUIRE(sent.size() == 1);
    CHECK(sent[0].at("artist") == "NEW ARTIST");
    CHECK(sent[0].at("track") == "NEW SONG");
}

TEST_CASE("the artist with the most listeners leads the song")
{
    struct Case {
        std::string credit;
        std::map<std::string, int> artists;
        std::string want;
    };
    const Case cases[] = { // what Last.fm had in December 2026
        {"EARTH, WIND & FIRE", {{"EARTH, WIND & FIRE", 3125551}, {"EARTH", 338590}}, "EARTH, WIND & FIRE"},
        {"LIL BABY & MONEYBAGG YO", {{"LIL BABY & MONEYBAGG YO", 7722}, {"LIL BABY", 1747593}}, "LIL BABY"},
        {"JOSSIE & LA PATRULLA", {{"JOSSIE & LA PATRULLA", 9165}, {"JOSSIE", 9165}}, "JOSSIE & LA PATRULLA"},
    };
    for (const auto& [credit, artists, want] : cases) {
        Sending test;
        test.web.artists = artists;
        test.hear({credit, "SONG"});
        test.run(0, 1);
        CHECK(test.web.sent("track.scrobble").at(0).at("artist") == want);
    }
}

TEST_CASE("the title most people use wins, and the plays of all of them add up")
{
    Sending test;
    test.web.tracks[{"TRAVIS SCOTT", "FE!N"}] = {"Travis Scott", "FE!N", 318106, 2};
    test.web.tracks[{"TRAVIS SCOTT", "FE!N (feat. PLAYBOI CARTI)"}] =
        {"Travis Scott", "FE!N (feat. Playboi Carti)", 1511202, 51};
    const Song song{"TRAVIS SCOTT FT. PLAYBOI CARTI", "FE!N"};
    test.hear(song);
    test.run(0, 1);
    CHECK(test.web.sent("track.scrobble").at(0).at("track") == "FE!N (feat. Playboi Carti)");
    CHECK(test.scrobbler.catalog().plays().at(song) == 54);
}

TEST_CASE("without a connection, plays wait for it")
{
    Sending test;
    test.web.is_offline = true;
    test.hear(kPanama);
    test.run(0, 10);
    CHECK(test.web.requests.size() == 1);
    CHECK(test.store.plays().size() == 1);

    test.web.is_offline = false;
    test.run(10, 1000);
    CHECK(test.scrobbler.sent() == 1);
}

TEST_CASE("one song Last.fm has trouble with doesn't hold the others")
{
    Sending test;
    test.web.broken_artist = "BAD";
    test.hear({"BAD", "SONG"});
    test.hear(kPanama);
    test.run(0, 100);
    CHECK(test.scrobbler.sent() == 1);
    CHECK(test.store.plays().size() == 1);
}

TEST_CASE("an answer that makes no sense is trouble too")
{
    Sending test;
    test.web.nonsense_method = "track.getInfo";
    test.hear(kPanama);
    test.run(0, 100);
    CHECK(test.web.requests.size() == 1);

    test.web.nonsense_method = "track.scrobble";
    test.run(100, 1000);
    CHECK(test.scrobbler.sent() == 0);
    CHECK(test.store.plays().size() == 1);

    test.web.nonsense_method.clear();
    test.run(1000, 2000);
    CHECK(test.scrobbler.sent() == 1);
}

TEST_CASE("a song that can't show on the profile is still scrobbled")
{
    Sending test;
    test.web.errors["track.updateNowPlaying"] = ApiError::invalid_parameters;
    const Play play = test.hear(kPanama);
    for (double clock = 0; clock < 60; ++clock) {
        test.scrobbler.step(clock, play, true);
    }
    CHECK(test.web.sent("track.updateNowPlaying").size() == 1);
    CHECK(test.scrobbler.sent() == 1);
}

TEST_CASE("trouble at Last.fm doesn't mean many requests")
{
    Sending test;
    test.web.errors["track.getInfo"] = ApiError::rate_limited;
    for (int i = 0; i < 20; ++i) {
        test.hear({"ARTIST", "SONG " + std::to_string(i)});
    }
    test.run(0, 3 * 60 * 60);
    CHECK(test.web.requests.size() < 60);
    CHECK(test.store.plays().size() == 20);
}

TEST_CASE("a session Last.fm no longer takes stops everything and loses nothing")
{
    Sending test;
    test.web.errors["track.scrobble"] = ApiError::invalid_session;
    test.hear(kPanama);
    test.run(0, 100);
    CHECK(test.scrobbler.is_rejected());
    CHECK(test.web.sent("track.scrobble").size() == 1);
    CHECK(test.store.plays().size() == 1);
}

TEST_CASE("a scrobble Last.fm ignores isn't counted nor sent again")
{
    Sending test;
    test.web.ignored_code = "3";
    test.hear(kPanama);
    test.run(0, 10);
    CHECK(test.scrobbler.sent() == 0);
    CHECK(test.web.sent("track.scrobble").size() == 1);
}

TEST_CASE("the profile shows the song on the radio, and only while scrobbling")
{
    Sending test;
    test.web.tracks[{"VAN HALEN", "PANAMA"}] = kPanamaTrack;
    const Play play = test.hear(kPanama, 10);
    test.scrobbler.step(0, play, true);
    test.scrobbler.step(1, play, true);
    CHECK(test.web.sent("track.updateNowPlaying").size() == 1);
    test.scrobbler.step(2, play, false);
    CHECK(test.web.sent("track.removeNowPlaying").size() == 1);
}
