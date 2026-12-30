#include "crop.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace lastfm {

namespace {

// The average color of a part of the picture, with what is transparent counting less.
std::array<double, 4> average(const Image& image, double left, double top, double right, double bottom)
{
    double red = 0;
    double green = 0;
    double blue = 0;
    double alpha = 0;
    for (auto y = static_cast<uint32_t>(top); y < bottom; ++y) {
        const double height = std::min(y + 1.0, bottom) - std::max<double>(y, top);
        for (auto x = static_cast<uint32_t>(left); x < right; ++x) {
            const double width = std::min(x + 1.0, right) - std::max<double>(x, left);
            const uint8_t* pixel = &image.pixels[(size_t{y} * image.width + x) * 4];
            const double weight = width * height * pixel[3];
            red += pixel[0] * weight;
            green += pixel[1] * weight;
            blue += pixel[2] * weight;
            alpha += weight;
        }
    }
    if (alpha == 0) {
        return {};
    }
    return {red / alpha, green / alpha, blue / alpha, alpha / ((right - left) * (bottom - top))};
}

} // namespace

Image cut_rounded(const Image& image, uint32_t side, double radius)
{
    const double scale = static_cast<double>(std::min(image.width, image.height)) / side;
    const double reach = std::max(scale, 1.0) / 2; // no less than a pixel, or a small photo would come out in squares
    const double middle = side / 2.0;
    Image cut{side, side, std::vector<uint8_t>(size_t{side} * side * 4)};
    for (uint32_t y = 0; y < side; ++y) {
        for (uint32_t x = 0; x < side; ++x) {
            const double across = x + 0.5 - middle;
            const double down = y + 0.5 - middle;
            const double from_x = image.width / 2.0 + across * scale;
            const double from_y = image.height / 2.0 + down * scale;
            const auto color = average(image, std::max(from_x - reach, 0.0), std::max(from_y - reach, 0.0),
                std::min<double>(from_x + reach, image.width), std::min<double>(from_y + reach, image.height));

            // Half a pixel inside the picture, so that the edge is as soft where it touches the sides.
            const double corner_x = std::max(std::abs(across) - (middle - radius), 0.0);
            const double corner_y = std::max(std::abs(down) - (middle - radius), 0.0);
            const double coverage = std::clamp(radius - std::hypot(corner_x, corner_y), 0.0, 1.0);
            uint8_t* pixel = &cut.pixels[(size_t{y} * side + x) * 4];
            for (size_t i = 0; i < 3; ++i) { // outside of it too, or the edge would get darker when scaled
                pixel[i] = static_cast<uint8_t>(std::lround(color[i]));
            }
            pixel[3] = static_cast<uint8_t>(std::lround(color[3] * coverage));
        }
    }
    return cut;
}

Image cut_circle(const Image& image, uint32_t side)
{
    return cut_rounded(image, side, side / 2.0);
}

} // namespace lastfm
