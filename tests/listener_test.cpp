#include "listener.hpp"

#include <doctest/doctest.h>

#include <algorithm>

using namespace lastfm;

namespace {

constexpr int64_t kStart = 1'800'000'000;
const Sample kSilence;

Sample song(const std::string& title, double position = 0, double length = 200)
{
    return {.song = {"Artist", title}, .position = position, .length = length};
}

// Plays the radio one second at a time, and keeps the last version of each play.
struct Radio {
    Listener listener;
    int64_t now = kStart;
    std::vector<Play> plays;

    void play(int seconds, Sample sample)
    {
        for (int second = 0; second < seconds; ++second, ++now) {
            keep(listener.update(1, now, sample));
            if (sample.position >= 0) {
                ++sample.position;
            }
        }
    }

    void keep(const std::vector<Play>& changed)
    {
        for (const Play& play : changed) {
            std::erase_if(plays, [&](const Play& old) { return old.started == play.started && old.song == play.song; });
            plays.push_back(play);
        }
    }
};

} // namespace

TEST_CASE("leaving the car stops the count, and coming back goes on with it")
{
    Radio radio;
    radio.play(60, song("One"));
    radio.play(30, kSilence);
    CHECK(radio.listener.current() == nullptr);
    CHECK(radio.plays[0].listened == 60);
    CHECK_FALSE(radio.plays[0].ended);

    radio.play(50, song("One", 90));
    REQUIRE(radio.plays.size() == 1);
    CHECK(radio.plays[0].listened == 110);
    CHECK(radio.plays[0].started == kStart);
}

TEST_CASE("a paused song doesn't count")
{
    Radio radio;
    radio.play(50, song("One"));
    for (int second = 0; second < 300; ++second) {
        radio.play(1, song("One", 49));
    }
    CHECK(radio.listener.current()->listened == 50);
}

TEST_CASE("going through the stations and back is still one play")
{
    Radio radio;
    radio.play(60, song("One"));
    radio.play(3, song("Two", 100));
    radio.play(60, song("One", 63));
    const auto one = std::ranges::find(radio.plays, Song{"Artist", "One"}, &Play::song);
    CHECK(radio.plays.size() == 2);
    CHECK(one->listened == 120);
}

TEST_CASE("the same song from the start is another play")
{
    Radio radio;
    radio.play(150, song("One"));
    radio.play(150, song("One"));
    REQUIRE(radio.plays.size() == 2);
    CHECK(radio.plays[0].ended);
    CHECK_FALSE(radio.plays[1].ended);
}

TEST_CASE("in a show of many songs, the next one ends the last, and the length is unknown")
{
    Radio radio;
    radio.play(130, song("One", 2723, 7231));
    radio.play(20, song("Two", 2853, 7231));
    REQUIRE(radio.plays.size() == 2);
    CHECK(radio.plays[0].ended);
    CHECK(radio.plays[0].length == 0);
}

TEST_CASE("without a position, time counts")
{
    Radio radio;
    radio.play(100, song("One", -1, 0));
    CHECK(radio.plays[0].listened == 100);
}

TEST_CASE("time counted while the position is hidden waits to be confirmed")
{
    Radio radio;
    radio.play(50, song("One"));
    radio.play(100, song("One", -1, 0));
    CHECK(radio.listener.current()->listened == 150);
    CHECK(radio.plays[0].listened == 50);

    radio.play(1, song("One", 60)); // it only went on for 11 seconds
    CHECK(radio.plays[0].listened == 61);
}

TEST_CASE("a play ends after ten minutes away")
{
    Radio radio;
    radio.play(60, song("One"));
    radio.play(601, kSilence);
    CHECK(radio.plays[0].ended);
}

TEST_CASE("finishing ends every play")
{
    Radio radio;
    radio.play(20, song("One"));
    radio.keep(radio.listener.finish());
    CHECK(radio.plays[0].ended);
    CHECK(radio.listener.current() == nullptr);
}
