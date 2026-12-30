#include "picture.hpp"

#include "linux/host.hpp"

#include <doctest/doctest.h>
#include <vise/game_ui.hpp>

#include <cstddef>
#include <format>
#include <string>

using namespace lastfm;

namespace {

vise_gameui_api_v1 api{};
std::string answer; // of VISE, or empty while it isn't ready
pengvin_event_fn listener = nullptr;
int subscriptions = 0;
std::string added; // the last picture
vise_status_t result = VISE_OK;

pengvin_utf8_t to_utf8(const std::string& text)
{
    return {reinterpret_cast<const uint8_t*>(text.data()), text.size()};
}

std::string to_string(pengvin_utf8_t text)
{
    return {reinterpret_cast<const char*>(text.data), text.len};
}

uint64_t subscribe(uintptr_t, pengvin_utf8_t name, pengvin_event_fn callback, uintptr_t)
{
    CHECK(to_string(name) == "vise.gameui.ready");
    listener = callback;
    return ++subscriptions;
}

bool emit(uintptr_t, pengvin_utf8_t name, pengvin_utf8_t, uint32_t)
{
    CHECK(to_string(name) == "vise.gameui.query");
    if (!answer.empty()) {
        listener(0, {}, to_utf8(answer));
    }
    return true;
}

vise_status_t take_picture(void*, const char* name, uint32_t width, uint32_t height, const uint8_t*, size_t size,
    uint64_t* key)
{
    added = std::format("{} {}x{} {}", name, width, height, size);
    *key = 0xAB;
    return result;
}

} // namespace

TEST_CASE("a picture goes to VISE once it says where it takes them")
{
    pengvin.events = {0, subscribe, nullptr, emit};
    const Image picture{2, 3, std::vector<uint8_t>(2 * 3 * 4)};
    const auto problem = [&] {
        const auto key = add_picture("photo", picture);
        REQUIRE_FALSE(key);
        return key.error();
    };
    CHECK(problem() == PictureProblem::not_ready);
    for (const char* const nonsense : {"[]", "{", "{}", "{\"api\": 5}", "{\"api\": \"\"}", "{\"api\": \"0xnone\"}"}) {
        answer = nonsense;
        CHECK(problem() == PictureProblem::not_ready);
    }

    answer = std::format("{{\"api\": \"{:#x}\", \"ticks\": \"0x0\"}}", reinterpret_cast<uintptr_t>(&api));
    api.picture_rgba = take_picture;
    api.size = offsetof(vise_gameui_api_v1, picture_rgba); // of a VISE without it
    CHECK(problem() == PictureProblem::refused);
    CHECK(added.empty());

    api.size = sizeof api;
    result = VISE_ERR_UNAVAILABLE;
    CHECK(problem() == PictureProblem::not_ready);
    result = VISE_ERR_INTERNAL;
    CHECK(problem() == PictureProblem::refused);
    result = VISE_OK;
    CHECK(add_picture("photo", picture) == "0x00000000000000AB");
    CHECK(added == "photo 2x3 24");
    CHECK(subscriptions == 1);
    pengvin.events = {};
}
