#include "line.hpp"

#include "host.hpp"
#include "picture.hpp"
#include "png.hpp"

#include <nlohmann/json.hpp>

#include <chrono>
#include <fstream>
#include <future>
#include <iterator>
#include <locale>
#include <mutex>
#include <sstream>
#include <string>
#include <utility>

namespace lastfm {

namespace {

using Clock = std::chrono::steady_clock;

constexpr float kHudHeight = 2160;
constexpr int kMostTries = 3;
constexpr auto kForgottenAfter = std::chrono::milliseconds(500); // the scripts may stop without hiding it

struct Piece {
    bool is_game_letter = false; // or from the mod's own picture
    float x = 0;                 // from the right end and the top of the line
    float y = 0;
    float width = 0;
    float height = 0;
    float left = 0; // in the picture
    float top = 0;
    float red = 0;
    float green = 0;
    float blue = 0;
};

struct Picture {
    Image image; // until PengVIn has it
    float width = 0;
    float height = 0;
    uint32_t canvas = 0;
    int tries = 0;
    bool is_loaded = false;
};

// PengVIn draws from another thread than the one the scripts run on.
std::mutex mutex;
float opacity = 0;
float right = 0;
float top = 0;
std::vector<Piece> pieces;
Clock::time_point told_at;
Picture own_picture;
Picture game_letters;
std::future<Image> own_image; // read on a thread of its own, or the game would stop for it
bool is_own_image_asked = false;

Piece read_piece(const std::string& text)
{
    std::istringstream stream(text);
    stream.imbue(std::locale::classic());
    Piece piece;
    stream >> piece.is_game_letter >> piece.x >> piece.y >> piece.width >> piece.height >> piece.left >> piece.top >>
        piece.red >> piece.green >> piece.blue;
    return piece;
}

Image read_own_picture()
{
    const std::string folder(reinterpret_cast<const char*>(pengvin.mod_dir.data), pengvin.mod_dir.len);
    std::ifstream stream(folder + "/scripts/lib/lastfm/hud.png", std::ios::binary);
    return read_png({std::istreambuf_iterator<char>(stream), {}});
}

void set_image(Picture& picture, Image image)
{
    picture.width = static_cast<float>(image.width);
    picture.height = static_cast<float>(image.height);
    picture.image = std::move(image);
}

// PengVIn only takes pictures while it draws.
void load(const pengvin_overlay_t& overlay, Picture& picture)
{
    const Image& image = picture.image;
    if (image.pixels.empty()) {
        return;
    }
    if (picture.canvas == 0) {
        picture.canvas = overlay.canvas_create(overlay.ctx, image.width, image.height);
    }
    picture.is_loaded = picture.canvas != 0 &&
        overlay.canvas_update(overlay.ctx, picture.canvas, image.pixels.data(), image.pixels.size(), image.width * 4);
    if (!picture.is_loaded && ++picture.tries < kMostTries) {
        return;
    }
    picture.image = {};
    if (!picture.is_loaded) {
        pengvin.log(pengvin.ctx, PENGVIN_LOG_WARN, PENGVIN_UTF8_LIT("can't load a picture for the HUD"));
    }
}

void draw_piece(const pengvin_overlay_t& overlay, const Piece& piece)
{
    const Picture& picture = piece.is_game_letter ? game_letters : own_picture;
    if (!picture.is_loaded) {
        return;
    }

    const float scale = overlay.height / kHudHeight;
    const auto corner = [&](float across, float down) {
        return pengvin_mesh_vertex_t{(right + piece.x + piece.width * across) * scale,
            (top + piece.y + piece.height * down) * scale, (piece.left + piece.width * across) / picture.width,
            (piece.top + piece.height * down) / picture.height, piece.red / 255, piece.green / 255, piece.blue / 255,
            opacity};
    };
    const pengvin_mesh_vertex_t corners[] = {corner(0, 0), corner(1, 0), corner(1, 1), corner(0, 1)};
    constexpr uint32_t kTriangles[] = {0, 1, 2, 0, 2, 3};
    overlay.draw_mesh(overlay.ctx, picture.canvas, corners, 4, kTriangles, 6);
}

} // namespace

// PengVIn doesn't run the scripts in every frame of the game, and what a script draws lasts one: the line would flicker.
bool plugin_draws_line()
{
    return true;
}

void show_line(const nlohmann::json& message)
{
    const float new_opacity = message.at("opacity");
    const float new_right = message.value("right", 0.0f);
    const float new_top = message.value("top", 0.0f);
    const bool has_pieces = message.contains("pieces");
    std::vector<Piece> new_pieces;
    if (has_pieces) {
        for (const std::string text : message.at("pieces")) {
            new_pieces.push_back(read_piece(text));
        }
    }

    const std::lock_guard lock(mutex);
    opacity = new_opacity;
    right = new_right;
    top = new_top;
    told_at = Clock::now();
    if (has_pieces) {
        pieces = std::move(new_pieces);
    }
    if (!std::exchange(is_own_image_asked, true)) {
        own_image = std::async(std::launch::async, read_own_picture);
    }
}

// The line is all that uses it, so VISE doesn't need to have it. The key only says that it worked.
std::optional<std::string> add_picture(const std::string& name, uint32_t width, uint32_t height,
    const std::vector<uint8_t>& pixels)
{
    Image image{width, height, pixels}; // copied before the lock, which the drawing waits for
    const std::lock_guard lock(mutex);
    set_image(game_letters, std::move(image));
    return name;
}

void draw_line(const pengvin_overlay_t& overlay)
{
    const std::lock_guard lock(mutex);
    if (opacity <= 0 || Clock::now() - told_at > kForgottenAfter) {
        return;
    }
    if (own_image.valid() && own_image.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        set_image(own_picture, own_image.get());
    }
    load(overlay, own_picture);
    load(overlay, game_letters);
    for (const Piece& piece : pieces) {
        draw_piece(overlay, piece);
    }
}

} // namespace lastfm
