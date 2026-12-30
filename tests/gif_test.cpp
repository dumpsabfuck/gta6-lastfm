#include "gif.hpp"

#include "gif_file.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <numeric>
#include <random>
#include <string>

using namespace lastfm;

namespace {

const GifFile::Palette kPalette = {255, 0, 0, /**/ 0, 255, 0, /**/ 0, 0, 255, /**/ 255, 255, 255};

// A letter for each pixel, from the color it has more of. A dot is transparent.
std::string draw(const Image& image)
{
    std::string text;
    for (size_t at = 0; at < image.pixels.size(); at += 4) {
        const uint8_t* pixel = &image.pixels[at];
        const bool is_white = pixel[0] == 255 && pixel[1] == 255 && pixel[2] == 255;
        text += pixel[3] == 0 ? '.' : is_white ? 'w' : pixel[0] == 255 ? 'r' : pixel[1] == 255 ? 'g' : 'b';
        if ((at / 4 + 1) % image.width == 0 && at + 4 < image.pixels.size()) {
            text += ' ';
        }
    }
    return text;
}

std::vector<std::string> draw(const Animation& animation)
{
    std::vector<std::string> frames;
    for (const Image& frame : animation.frames) {
        frames.push_back(draw(frame));
    }
    return frames;
}

Animation read(const GifFile& file, size_t most_frames = 100)
{
    return read_gif(file.bytes, 500, most_frames);
}

using Frames = std::vector<std::string>;

} // namespace

TEST_CASE("each frame is painted over the ones before")
{
    GifFile file(3, 2, kPalette);
    file.add({.width = 3, .height = 2, .colors = {0, 0, 0, 1, 1, 1}});
    file.add({.left = 1, .top = 0, .width = 2, .height = 1, .colors = {2, 3}});
    file.add({.left = 0, .top = 1, .width = 3, .height = 1, .colors = {3, 0, 3}, .transparent = uint8_t{0}});
    file.end();
    const Animation animation = read(file);
    CHECK(draw(animation) == Frames{"rrr ggg", "rbw ggg", "rbw wgw"});
    CHECK(animation.every == doctest::Approx(0.1));
    CHECK(animation.frames.at(0).width == 3);
    CHECK(animation.frames.at(0).height == 2);
}

TEST_CASE("a frame goes, stays or gives the picture back when its time is over")
{
    const auto after = [](int disposal) {
        GifFile file(3, 1, kPalette);
        file.add({.width = 3, .height = 1, .colors = {0, 0, 0}});
        file.add({.left = 1, .width = 2, .height = 1, .colors = {1, 1}, .disposal = disposal});
        file.add({.left = 2, .width = 1, .height = 1, .colors = {2}});
        const Frames frames = draw(read(file));
        REQUIRE(frames.size() == 3);
        CHECK(frames[0] == "rrr");
        CHECK(frames[1] == "rgg");
        return frames[2];
    };
    CHECK(after(0) == "rgb");
    CHECK(after(1) == "rgb");
    CHECK(after(2) == "r.b");
    CHECK(after(3) == "rrb");
    CHECK(after(7) == "rgb");
}

TEST_CASE("a frame may have its own colors, and be the only one without a control")
{
    GifFile file(2, 1, kPalette, "87a");
    file.add_picture({.width = 2, .height = 1, .colors = {0, 1}});
    CHECK(draw(read(file)) == Frames{"rg"});
    file.add_picture({.width = 2, .height = 1, .colors = {0, 1}, .palette = {0, 0, 255, 255, 255, 255}});
    file.add_picture({.width = 2, .height = 1, .colors = {0, 1}});
    CHECK(draw(read(file)) == Frames{"rg", "bw", "rg"});

    GifFile bare(2, 1, {});
    bare.add({.width = 2, .height = 1, .colors = {0, 1}});
    bare.add({.width = 2, .height = 1, .colors = {1, 3}, .palette = {0, 0, 255, 255, 255, 255}});
    CHECK(draw(read(bare)) == Frames{"..", "w."}); // a color that isn't in the palette is none
}

TEST_CASE("the rows of an interlaced frame go to their places")
{
    std::vector<uint8_t> colors;
    for (const int row : {0, 8, 4, 2, 6, 1, 3, 5, 7, 9}) {
        colors.push_back(static_cast<uint8_t>(row % 4));
    }
    GifFile file(1, 10, kPalette);
    file.add({.width = 1, .height = 10, .colors = colors, .is_interlaced = true});
    CHECK(draw(read(file)) == Frames{"r g b w r g b w r g"});
}

TEST_CASE("what is outside of the picture is left out")
{
    GifFile file(2, 2, kPalette);
    file.add({.left = 1, .top = 1, .width = 3, .height = 2, .colors = {0, 1, 2, 3, 3, 3}, .disposal = 2});
    file.add({.left = 60'000, .top = 60'000, .width = 1, .height = 1, .colors = {0}, .disposal = 2});
    file.add({.width = 1, .height = 1, .colors = {1}});
    CHECK(draw(read(file)) == Frames{".. .r", ".. ..", "g. .."});
}

TEST_CASE("the frames come out at equal times, and none is lost while there is room")
{
    const auto show = [](const std::vector<int>& delays, size_t most_frames) {
        GifFile file(1, 1, kPalette);
        for (size_t i = 0; i < delays.size(); ++i) {
            file.add({.width = 1, .height = 1, .colors = {static_cast<uint8_t>(i % 4)}, .delay = delays[i]});
        }
        const Animation animation = read(file, most_frames);
        std::string all;
        for (const std::string& frame : draw(animation)) {
            all += frame;
        }
        const int duration = std::accumulate(delays.begin(), delays.end(), 0, [](int sum, int delay) {
            return sum + (delay < 2 ? 10 : delay);
        });
        CHECK(animation.every * static_cast<double>(all.size()) == doctest::Approx(duration / 100.0));
        return all;
    };
    CHECK(show({5, 5, 5}, 100) == "rgb");
    CHECK(show({10, 30, 20}, 100) == "rgggbb");
    CHECK(show({0, 1, 20}, 100) == "rgbb"); // too fast is a tenth of a second, like in the browsers
    CHECK(show({3, 4, 3, 4}, 100) == "rrgbw");
    CHECK(show({10, 30, 20}, 3) == "rgb");
    CHECK(show({2, 2, 2, 65'535}, 4) == "rwww");
    CHECK(show({5, 5, 5}, 1) == "r");
    CHECK(show({5}, 100) == "r");
    CHECK(show(std::vector<int>(4000, 2), 100).size() == 100);
}

TEST_CASE("long texts of colors come out whole, with every size of code")
{
    std::mt19937 random(1);
    for (const int smallest : {1, 2, 5, 8}) {
        for (const bool clears : {true, false}) {
            for (const uint32_t run : {1u, 7u, 100'000u}) { // from noise to a single color
                CAPTURE(smallest);
                CAPTURE(run);
                std::vector<uint8_t> colors;
                while (colors.size() < 150 * 150) {
                    colors.insert(colors.end(), 1 + random() % run, static_cast<uint8_t>(random() % (1 << smallest)));
                }
                colors.resize(150 * 150);

                GifFile::Palette greys;
                for (int color = 0; color < 256; ++color) {
                    greys.insert(greys.end(), 3, static_cast<uint8_t>(color));
                }
                GifFile file(150, 150, greys);
                file.start_picture({.width = 150, .height = 150}, smallest);
                file.add_blocks(GifFile::pack(colors, smallest, clears));

                const Animation animation = read(file);
                REQUIRE(animation.frames.size() == 1);
                std::vector<uint8_t> found;
                for (size_t at = 0; at < animation.frames[0].pixels.size(); at += 4) {
                    found.push_back(animation.frames[0].pixels[at]);
                }
                CHECK(found == colors);
            }
        }
    }
}

TEST_CASE("a file that is cut shows the frames that are whole")
{
    GifFile file(2, 2, kPalette);
    std::vector<size_t> ends;
    for (int i = 0; i < 4; ++i) {
        const auto color = static_cast<uint8_t>(i);
        file.add({.width = 2, .height = 2, .colors = {color, color, color, color}, .disposal = i});
        ends.push_back(file.bytes.size());
    }
    file.end();
    const Frames whole = draw(read(file));
    REQUIRE(whole == Frames{"rr rr", "gg gg", "bb bb", "ww ww"});
    for (size_t size = 0; size <= file.bytes.size(); ++size) {
        CAPTURE(size);
        const std::vector<uint8_t> cut(file.bytes.begin(), file.bytes.begin() + static_cast<ptrdiff_t>(size));
        const auto count = std::ranges::count_if(ends, [&](size_t end) { return end <= size; });
        CHECK(draw(read_gif(cut, 500, 100)) == Frames(whole.begin(), whole.begin() + count));
    }
}

TEST_CASE("a size that isn't true, or is too big, has no frames")
{
    const auto with_size = [](int width, int height) {
        GifFile file(width, height, kPalette);
        file.add({.width = 1, .height = 1, .colors = {0}});
        return read_gif(file.bytes, 8, 100).frames.size();
    };
    CHECK(with_size(8, 8) == 1);
    CHECK(with_size(9, 8) == 0);
    CHECK(with_size(8, 9) == 0);
    CHECK(with_size(0, 8) == 0);
    CHECK(with_size(8, 0) == 0);
    CHECK(with_size(65'535, 65'535) == 0);

    GifFile file(8, 8, kPalette);
    file.add({.width = 1, .height = 1, .colors = {0}});
    file.add({.width = 0, .height = 0});
    file.add({.width = 8, .height = 8, .colors = {1}}); // most of it isn't there
    file.add({.width = 65'535, .height = 65'535, .colors = {0}});
    file.add({.width = 1, .height = 1, .colors = {0}});
    CHECK(read_gif(file.bytes, 8, 100).frames.size() == 3);
}

TEST_CASE("anything at all inside is only not shown")
{
    CHECK(read_gif({}, 500, 100).frames.empty());
    GifFile good(8, 4, kPalette);
    for (int i = 0; i < 3; ++i) {
        std::vector<uint8_t> colors(8 * 4);
        std::iota(colors.begin(), colors.end(), uint8_t{0});
        for (uint8_t& color : colors) {
            color = static_cast<uint8_t>(color / 3 % 4);
        }
        good.add({.width = 8, .height = 4, .colors = colors, .disposal = i + 1, .transparent = uint8_t{3}});
    }
    good.end();

    const auto check = [](const std::vector<uint8_t>& file) {
        const Animation animation = read_gif(file, 64, 10);
        CHECK(animation.frames.size() <= 10);
        for (const Image& frame : animation.frames) {
            CHECK(frame.width <= 64);
            CHECK(frame.pixels.size() == size_t{frame.width} * frame.height * 4);
        }
        CHECK((animation.frames.empty() || animation.every > 0));
    };
    std::mt19937 random(1);
    for (int i = 0; i < 20'000; ++i) {
        std::vector<uint8_t> changed = good.bytes;
        for (uint32_t change = 0; change <= random() % 4; ++change) {
            changed[random() % changed.size()] = static_cast<uint8_t>(random());
        }
        check(changed);

        GifFile noise(8, 4, kPalette);
        noise.start_picture({.width = 8, .height = 4}, static_cast<int>(random() % 12));
        std::vector<uint8_t> data(random() % 300);
        std::ranges::generate(data, [&] { return static_cast<uint8_t>(random()); });
        noise.add_blocks(data);
        check(noise.bytes);
    }
}
