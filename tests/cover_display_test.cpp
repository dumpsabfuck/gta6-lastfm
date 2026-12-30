#include "cover_display.hpp"

#include <doctest/doctest.h>

#include <map>
#include <optional>

using namespace lastfm;
using nlohmann::json;

namespace {

// Keeps the pictures as VISE does, where one takes the place of another with the same name.
struct Game {
    std::map<std::string, uint8_t> pictures; // the first byte of each
    std::optional<PictureProblem> problem;
    int tries = 0;
    CoverDisplay display{[this](const std::string& name, uint32_t width, uint32_t height,
                             const std::vector<uint8_t>& pixels) -> std::expected<std::string, PictureProblem> {
        ++tries;
        CHECK(pixels.size() == size_t{width} * height * 4);
        if (problem) {
            return std::unexpected(*problem);
        }
        pictures[name] = pixels[0];
        return "key of " + name;
    }};

    // A second of the game, and what the scripts have to draw in it.
    json play(const std::string& hash, const std::shared_ptr<const Cover>& found = nullptr)
    {
        json shown = display.show(hash, found);
        display.step();
        return shown;
    }
    int drawn(const json& cover) const { return pictures.at(cover.at("name")); }
};

std::shared_ptr<const Cover> make_cover(const std::string& hash, uint8_t color)
{
    return std::make_shared<const Cover>(Cover{hash, {1, 1, {color, color, color, 255}}});
}

} // namespace

TEST_CASE("a cover is worth downloading only once the game has taken a picture")
{
    Game game;
    CHECK(game.play("").is_null());
    CHECK(game.tries == 0);
    CHECK_FALSE(game.display.is_useful());

    game.problem = PictureProblem::not_ready;
    for (int second = 0; second < 50; ++second) {
        CHECK(game.play("a").is_null());
    }
    CHECK(game.tries == 50);
    CHECK_FALSE(game.display.is_useful());
    game.problem.reset();
    CHECK(game.play("a").is_null());
    CHECK(game.display.is_useful());
    CHECK(game.play("a").is_null()); // nothing to show until it is downloaded
    CHECK(game.tries == 51);
}

TEST_CASE("a game that refuses pictures is left alone")
{
    Game game;
    game.problem = PictureProblem::refused;
    int warnings = 0;
    for (int second = 0; second < 50; ++second) {
        CHECK(game.display.show("a", nullptr).is_null());
        for (int frame = 0; frame < 3; ++frame) {
            warnings += !game.display.step();
        }
    }
    CHECK(game.tries == 10);
    CHECK(warnings == 1);
    CHECK_FALSE(game.display.is_useful());
}

TEST_CASE("a refusal now and then doesn't turn the covers off")
{
    Game game;
    for (int song = 0; song < 20; ++song) {
        const auto cover = make_cover(std::to_string(song), 1);
        game.problem = PictureProblem::refused;
        CHECK(game.play(cover->hash, cover).is_null());
        game.problem.reset();
        CHECK(game.play(cover->hash, cover).is_null());
        CHECK_FALSE(game.play(cover->hash, cover).is_null());
    }
}

TEST_CASE("the cover of a song never shows with another")
{
    Game game;
    const auto a = make_cover("a", 1);
    const auto b = make_cover("b", 2);
    const auto c = make_cover("c", 3);
    CHECK(game.play("a", a).is_null());
    const json first = game.play("a", a);
    CHECK(game.drawn(first) == 1);

    const int before = game.tries;
    CHECK(game.play("b", a).is_null()); // the worker hasn't noticed the new song
    CHECK(game.tries == before);
    CHECK(game.play("").is_null());
    CHECK(game.play("b", b).is_null());
    CHECK(game.drawn(first) == 1); // the scripts may still have the song before
    const json second = game.play("b", b);
    CHECK(game.drawn(second) == 2);

    CHECK(game.play("c", c).is_null());
    CHECK(game.drawn(second) == 2);
    CHECK(game.drawn(game.play("c", c)) == 3);
    CHECK(game.pictures.size() == 2); // however many songs play

    const int tries = game.tries;
    CHECK(game.drawn(game.play("b")) == 2); // still there
    CHECK(game.tries == tries);
}

TEST_CASE("a cover the game refuses doesn't take the name of another")
{
    Game game;
    const auto a = make_cover("a", 1);
    const auto b = make_cover("b", 2);
    game.play("a", a);
    game.play("a", a);
    game.problem = PictureProblem::refused;
    CHECK(game.play("b", b).is_null());
    CHECK(game.play("b", b).is_null());
    game.problem.reset();
    CHECK(game.play("b", b).is_null());
    CHECK(game.drawn(game.play("b", b)) == 2);
    CHECK(game.drawn(game.play("a")) == 1);
}
