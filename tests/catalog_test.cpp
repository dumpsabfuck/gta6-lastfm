#include "catalog.hpp"

#include "fake_lastfm.hpp"

#include <doctest/doctest.h>

using namespace lastfm;
using nlohmann::json;

namespace {

const std::string kHash = "0123456789abcdef0123456789abcdef";
const std::string kOtherHash = "00112233445566778899aabbccddeeff";
const std::string kStar = "2a96cbd8b46e442fc41c2b86b821562f";

json album(const std::string& hash)
{
    const std::string address = "https://lastfm-img.freetls.fastly.net/i/u/34s/" + hash + ".png";
    return {{"title", "Album"}, {"image", json::array({{{"size", "small"}, {"#text", address}}})}};
}

} // namespace

TEST_CASE("the cover comes in the answer about the song, without another request")
{
    FakeLastfm web;
    const LastfmApi api = web.api();
    web.tracks[{"VAN HALEN", "PANAMA"}] = {.artist = "Van Halen", .title = "Panama", .album = album(kHash)};
    Catalog catalog(api, "player");
    const Track* track = catalog.look_up({"VAN HALEN", "PANAMA"});
    REQUIRE(track);
    CHECK(track->cover == kHash);
    CHECK(web.requests.size() == 1);
}

TEST_CASE("a song without a cover is still known")
{
    const json empty{{"image", json::array({{{"size", "small"}, {"#text", ""}}})}};
    for (const json& without : {json(), empty, album(kStar), json("text"), json{{"image", nullptr}}, json{{"image", 5}},
             json{{"image", json::array({{{"#text", nullptr}}})}}, json{{"title", "Album"}}}) {
        CAPTURE(without.dump());
        FakeLastfm web;
        const LastfmApi api = web.api();
        web.tracks[{"VAN HALEN", "PANAMA"}] = {.artist = "Van Halen", .title = "Panama", .plays = 7, .album = without};
        Catalog catalog(api, "player");
        const Track* track = catalog.look_up({"VAN HALEN", "PANAMA"});
        REQUIRE(track);
        CHECK(track->cover.empty());
        CHECK(track->title == "Panama");
        CHECK(track->plays == 7);
    }
}

TEST_CASE("the cover is of the title most people use, or of the next one that has it")
{
    const Song song{"TRAVIS SCOTT FT. PLAYBOI CARTI", "FE!N"};
    const auto cover_of = [&](const json& few, const json& many) {
        FakeLastfm web;
        const LastfmApi api = web.api();
        web.tracks[{"TRAVIS SCOTT", "FE!N"}] = {"Travis Scott", "FE!N", 318106, 2, 200, few};
        web.tracks[{"TRAVIS SCOTT", "FE!N (feat. PLAYBOI CARTI)"}] =
            {"Travis Scott", "FE!N (feat. Playboi Carti)", 1511202, 51, 200, many};
        Catalog catalog(api, "player");
        const Track* track = catalog.look_up(song);
        REQUIRE(track);
        CHECK(track->title == "FE!N (feat. Playboi Carti)");
        return track->cover;
    };
    CHECK(cover_of(album(kHash), album(kOtherHash)) == kOtherHash);
    CHECK(cover_of(album(kOtherHash), album(kHash)) == kHash);
    CHECK(cover_of(album(kHash), nullptr) == kHash);
    CHECK(cover_of(album(kHash), album(kStar)) == kHash);
    CHECK(cover_of(album(kStar), nullptr) == "");
}
