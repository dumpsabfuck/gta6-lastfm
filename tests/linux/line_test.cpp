#include "../temporary_folder.hpp"
#include "line.hpp"
#include "linux/host.hpp"
#include "picture.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <chrono>
#include <filesystem>
#include <map>
#include <string>
#include <thread>
#include <vector>

using namespace lastfm;
using nlohmann::json;

namespace {

struct Canvas {
    uint32_t width = 0;
    std::vector<uint8_t> pixels;
};
struct Drawn {
    uint32_t canvas = 0;
    std::vector<pengvin_mesh_vertex_t> corners;
};
std::map<uint32_t, Canvas> canvases;
std::vector<Drawn> drawn;
int failures = 0; // of the next updates

uint32_t create_canvas(uintptr_t, uint32_t width, uint32_t)
{
    const auto id = static_cast<uint32_t>(canvases.size() + 1);
    canvases[id].width = width;
    return id;
}

int32_t update_canvas(uintptr_t, uint32_t id, const uint8_t* pixels, size_t size, uint32_t)
{
    if (failures > 0) {
        --failures;
        return 0;
    }
    canvases[id].pixels.assign(pixels, pixels + size);
    return 1;
}

void draw_mesh(uintptr_t, uint32_t canvas, const pengvin_mesh_vertex_t* corners, size_t count, const uint32_t*, size_t)
{
    drawn.push_back({canvas, {corners, corners + count}});
}

const std::vector<Drawn>& draw()
{
    pengvin_overlay_t overlay{};
    overlay.width = 1920;
    overlay.height = 1080;
    overlay.canvas_create = create_canvas;
    overlay.canvas_update = update_canvas;
    overlay.draw_mesh = draw_mesh;
    drawn.clear();
    draw_line(overlay);
    return drawn;
}

} // namespace

TEST_CASE("the line stays on the screen between the frames of the scripts, and not for long without them")
{
    const TemporaryFolder folder;
    std::filesystem::create_directories(folder.path / "scripts/lib/lastfm");
    std::filesystem::copy_file(LASTFM_HUD_PICTURE, folder.path / "scripts/lib/lastfm/hud.png");
    const std::string mod_dir = folder.path.string();
    pengvin.mod_dir = {reinterpret_cast<const uint8_t*>(mod_dir.data()), mod_dir.size()};

    CHECK(plugin_draws_line());
    CHECK(draw().empty());

    const json line = {{"opacity", 1}, {"right", 3000}, {"top", 100},
        {"pieces", {"0 -70 -1.5 72 72 0 0 255 255 255", "1 -200 10 50 70 100 200 17 17 17"}}};
    show_line(line);
    for (int i = 0; i < 100 && draw().empty(); ++i) { // while the picture is read
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        show_line(line);
    }
    REQUIRE(draw().size() == 1); // the game's letters aren't there yet
    CHECK(canvases[drawn[0].canvas].width == 2048);

    CHECK(add_picture("letters", 200, 400, std::vector<uint8_t>(200 * 400 * 4)));
    failures = 1;
    CHECK(draw().size() == 1);
    REQUIRE(draw().size() == 2);
    CHECK(draw().size() == 2);
    CHECK(canvases.size() == 2);
    CHECK(canvases[drawn[1].canvas].width == 200);
    const pengvin_mesh_vertex_t& first = drawn[1].corners[0];
    const pengvin_mesh_vertex_t& last = drawn[1].corners[2];
    CHECK(first.x == 1400);
    CHECK(first.y == 55);
    CHECK(last.x == 1425);
    CHECK(last.y == 90);
    CHECK(first.u == 0.5f);
    CHECK(first.v == 0.5f);
    CHECK(last.u == 0.75f);
    CHECK(last.v == 0.675f);
    CHECK(first.r == 17.0f / 255);
    CHECK(first.a == 1);

    show_line({{"opacity", 0.5}, {"right", 2800}, {"top", 100}}); // the same pieces
    REQUIRE(draw().size() == 2);
    CHECK(drawn[1].corners[0].x == 1300);
    CHECK(drawn[1].corners[0].a == 0.5f);

    show_line({{"opacity", 0}});
    CHECK(draw().empty());

    show_line(line);
    CHECK(draw().size() == 2);
    std::this_thread::sleep_for(std::chrono::milliseconds(600));
    CHECK(draw().empty());
}
