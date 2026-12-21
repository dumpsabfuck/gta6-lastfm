#include "song_names.hpp"

#include <doctest/doctest.h>

using namespace lastfm;
using Names = std::vector<std::string>;

TEST_CASE("the artists a credit may be filed under")
{
    CHECK(possible_artists("LANA DEL REY") == Names{"LANA DEL REY"});
    CHECK(possible_artists("DENZEL CURRY FT. 454") == Names{"DENZEL CURRY"});
    CHECK(possible_artists("EARTH, WIND & FIRE") == Names{"EARTH, WIND & FIRE", "EARTH"});
    CHECK(possible_artists("CA7RIEL & PACO, PINK FT. E") == Names{"CA7RIEL & PACO, PINK", "CA7RIEL & PACO", "CA7RIEL"});
}

TEST_CASE("a song without guests has one title")
{
    CHECK(possible_titles({"LANA DEL REY", "Crazy For You"}, "LANA DEL REY") == Names{"Crazy For You"});
}

TEST_CASE("guests may be in the title")
{
    CHECK(possible_titles({"TRAVIS SCOTT FT. PLAYBOI CARTI", "FE!N"}, "TRAVIS SCOTT") ==
        Names{"FE!N", "FE!N (feat. PLAYBOI CARTI)", "FE!N (with PLAYBOI CARTI)"});
}

TEST_CASE("many guests are written the way titles do")
{
    const auto titles = possible_titles({"A & B, C ft. D", "Song"}, "A");
    CHECK(titles[1] == "Song (feat. B, C & D)");
}

TEST_CASE("a comma may be part of a guest's name")
{
    const auto titles = possible_titles({"X FT. TYLER, THE CREATOR", "Song"}, "X");
    CHECK(titles[3] == "Song (feat. TYLER, THE CREATOR)");
}

TEST_CASE("apostrophes become straight")
{
    CHECK(with_straight_apostrophes("Hustlin\xE2\x80\x99") == "Hustlin'");
}
