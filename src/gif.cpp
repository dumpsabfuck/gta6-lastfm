#include "gif.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <optional>
#include <stdexcept>
#include <utility>

namespace lastfm {

namespace {

constexpr size_t kPixel = 4;
constexpr size_t kMostFrames = 4096; // of the file. It limits how long one from the internet can take
constexpr uint32_t kDefaultDelay = 10; // hundredths of a second

class Bytes {
public:
    explicit Bytes(std::span<const uint8_t> bytes) : bytes_(bytes) {}

    std::span<const uint8_t> take(size_t count)
    {
        if (count > bytes_.size()) {
            throw std::runtime_error("the picture is cut");
        }
        const auto taken = bytes_.first(count);
        bytes_ = bytes_.subspan(count);
        return taken;
    }
    uint8_t take_byte() { return take(1)[0]; }
    uint32_t take_number()
    {
        const auto bytes = take(2);
        return bytes[0] | uint32_t{bytes[1]} << 8;
    }
    std::span<const uint8_t> take_palette(uint8_t flags) // three bytes to a color
    {
        return flags & 0x80 ? take(size_t{3} << ((flags & 7) + 1)) : std::span<const uint8_t>();
    }
    std::vector<uint8_t> take_blocks()
    {
        std::vector<uint8_t> all;
        while (const uint8_t size = take_byte()) {
            const auto block = take(size);
            all.insert(all.end(), block.begin(), block.end());
        }
        return all;
    }

private:
    std::span<const uint8_t> bytes_;
};

enum class Disposal { keep = 1, clear = 2, restore = 3 }; // what happens to a frame when its time is over

struct Frame {
    uint32_t left = 0;
    uint32_t top = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    bool is_interlaced = false;
    std::span<const uint8_t> palette;
    int smallest = 0; // bits of a color in `packed`
    std::vector<uint8_t> packed;
    std::optional<uint8_t> transparent;
    Disposal disposal = Disposal::keep;
    uint32_t delay = kDefaultDelay;
};

struct File {
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<Frame> frames;
};

void read_control(const std::vector<uint8_t>& control, Frame& next)
{
    if (control.size() < 4) {
        return;
    }
    next.disposal = static_cast<Disposal>(control[0] >> 2 & 7);
    next.transparent = control[0] & 1 ? std::optional(control[3]) : std::nullopt;
    const uint32_t delay = control[1] | uint32_t{control[2]} << 8;
    next.delay = delay < 2 ? kDefaultDelay : delay; // like the browsers
}

// Stops at the end of the pictures, or at anything that isn't one.
void read_frames(Bytes& bytes, std::span<const uint8_t> palette, uint32_t longest_side, std::vector<Frame>& frames)
{
    constexpr uint8_t kExtension = 0x21;
    constexpr uint8_t kControl = 0xF9;
    constexpr uint8_t kPicture = 0x2C;
    Frame frame;
    while (frames.size() < kMostFrames) {
        const uint8_t block = bytes.take_byte();
        if (block == kExtension) {
            const uint8_t kind = bytes.take_byte();
            const std::vector<uint8_t> extension = bytes.take_blocks();
            if (kind == kControl) {
                read_control(extension, frame);
            }
            continue;
        }
        if (block != kPicture) {
            return;
        }

        frame.left = bytes.take_number();
        frame.top = bytes.take_number();
        frame.width = bytes.take_number();
        frame.height = bytes.take_number();
        const uint8_t flags = bytes.take_byte();
        const auto own_palette = bytes.take_palette(flags);
        frame.palette = own_palette.empty() ? palette : own_palette;
        frame.is_interlaced = (flags & 0x40) != 0;
        frame.smallest = bytes.take_byte();
        if (frame.width > longest_side || frame.height > longest_side || frame.smallest < 1 || frame.smallest > 8) {
            return;
        }
        frame.packed = bytes.take_blocks();
        frames.push_back(std::exchange(frame, {}));
    }
}

File read_file(std::span<const uint8_t> file, uint32_t longest_side)
{
    File gif;
    try {
        Bytes bytes(file);
        const auto start = bytes.take(6);
        if (std::memcmp(start.data(), "GIF87a", 6) != 0 && std::memcmp(start.data(), "GIF89a", 6) != 0) {
            return {};
        }
        gif.width = bytes.take_number();
        gif.height = bytes.take_number();
        if (gif.width == 0 || gif.height == 0 || gif.width > longest_side || gif.height > longest_side) {
            return {};
        }
        const uint8_t flags = bytes.take_byte();
        bytes.take(2); // the background, which no browser shows, and the shape of the pixels
        const auto palette = bytes.take_palette(flags);
        read_frames(bytes, palette, longest_side, gif.frames);
    } catch (const std::runtime_error&) { // what came before the cut is whole
    }
    return gif;
}

// GIF's LZW: each code is a text of colors, and each one makes a new code with the first color of the next.
// Writes over `colors`, from the start, until it is full or the data ends or makes no sense. Returns how many it wrote.
size_t unpack(std::span<const uint8_t> packed, int smallest, std::span<uint8_t> colors)
{
    constexpr uint32_t kMostCodes = 4096;
    constexpr int kMostBits = 12;
    std::array<uint16_t, kMostCodes> before{}; // the code of the text without its last color
    std::array<uint16_t, kMostCodes> lengths{};
    std::array<uint8_t, kMostCodes> firsts{};
    std::array<uint8_t, kMostCodes> lasts{};
    const uint32_t clear = 1u << smallest;
    for (uint32_t color = 0; color < clear; ++color) {
        lengths[color] = 1;
        firsts[color] = lasts[color] = static_cast<uint8_t>(color);
    }

    uint32_t next = clear + 2;
    int bits = smallest + 1;
    std::optional<uint32_t> previous;
    uint32_t waiting = 0; // bits already read
    int waiting_count = 0;
    size_t written = 0;
    for (auto byte = packed.begin(); written < colors.size();) {
        while (waiting_count < bits) {
            if (byte == packed.end()) {
                return written;
            }
            waiting |= uint32_t{*byte++} << waiting_count;
            waiting_count += 8;
        }
        uint32_t code = waiting & ((1u << bits) - 1);
        waiting >>= bits;
        waiting_count -= bits;

        if (code == clear) {
            next = clear + 2;
            bits = smallest + 1;
            previous.reset();
            continue;
        }
        if (code == clear + 1 || code > next || (code == next && !previous)) {
            return written;
        }
        if (previous && next < kMostCodes) {
            before[next] = static_cast<uint16_t>(*previous);
            lengths[next] = static_cast<uint16_t>(lengths[*previous] + 1);
            firsts[next] = firsts[*previous];
            lasts[next] = firsts[code == next ? *previous : code];
            ++next;
        }
        if (next == 1u << bits && bits < kMostBits) {
            ++bits;
        }
        previous = code;

        const size_t length = lengths[code];
        for (size_t at = written + length; at-- > written; code = before[code]) { // from its last color
            if (at < colors.size()) {
                colors[at] = lasts[code];
            }
        }
        written = std::min(written + length, colors.size());
    }
    return written;
}

// Where each row of an interlaced picture goes: every 8th, the ones in the middle of them, and so on.
std::vector<uint32_t> list_rows(uint32_t height, bool is_interlaced)
{
    struct Pass {
        uint32_t first;
        uint32_t step;
    };
    constexpr Pass kInterlaced[] = {{0, 8}, {4, 8}, {2, 4}, {1, 2}};
    constexpr Pass kPlain[] = {{0, 1}};
    std::vector<uint32_t> rows;
    for (const Pass& pass : is_interlaced ? std::span<const Pass>(kInterlaced) : std::span<const Pass>(kPlain)) {
        for (uint32_t row = pass.first; row < height; row += pass.step) {
            rows.push_back(row);
        }
    }
    return rows;
}

void paint(const Frame& frame, Image& canvas)
{
    std::vector<uint8_t> colors(size_t{frame.width} * frame.height);
    const size_t count = unpack(frame.packed, frame.smallest, colors);
    const std::vector<uint32_t> rows = list_rows(frame.height, frame.is_interlaced);
    for (size_t i = 0; i < count; ++i) {
        const size_t x = frame.left + i % frame.width;
        const size_t y = size_t{frame.top} + rows[i / frame.width];
        const uint8_t color = colors[i];
        if (x >= canvas.width || y >= canvas.height || color == frame.transparent ||
            size_t{color} * 3 >= frame.palette.size()) {
            continue;
        }
        uint8_t* pixel = &canvas.pixels[(y * canvas.width + x) * kPixel];
        std::ranges::copy(frame.palette.subspan(size_t{color} * 3, 3), pixel);
        pixel[3] = 255;
    }
}

void clear(const Frame& frame, Image& canvas)
{
    const size_t right = std::min(frame.left + frame.width, canvas.width);
    const size_t bottom = std::min(frame.top + frame.height, canvas.height);
    for (size_t y = frame.top; y < bottom; ++y) {
        for (size_t x = frame.left; x < right; ++x) {
            std::fill_n(&canvas.pixels[(y * canvas.width + x) * kPixel], kPixel, uint8_t{0});
        }
    }
}

} // namespace

Animation read_gif(std::span<const uint8_t> file, uint32_t longest_side, size_t most_frames)
{
    const File gif = read_file(file, longest_side);
    if (gif.frames.empty()) {
        return {};
    }

    // Each lasts as long as the shortest one of the file, so none is lost unless they are too many.
    uint64_t duration = 0;
    for (const Frame& frame : gif.frames) {
        duration += frame.delay;
    }
    const uint64_t shortest = std::ranges::min_element(gif.frames, {}, &Frame::delay)->delay;
    const uint64_t count = std::min<uint64_t>((duration + shortest - 1) / shortest, most_frames);

    Animation animation{{}, static_cast<double>(duration) / 100 / static_cast<double>(count)};
    Image canvas{gif.width, gif.height, std::vector<uint8_t>(size_t{gif.width} * gif.height * kPixel)};
    std::vector<uint8_t> before;
    uint64_t end = 0;
    for (const Frame& frame : gif.frames) {
        if (frame.disposal == Disposal::restore) {
            before = canvas.pixels;
        }
        paint(frame, canvas);

        end += frame.delay;
        while (animation.frames.size() < count && animation.frames.size() * duration < end * count) {
            animation.frames.push_back(canvas);
        }
        if (animation.frames.size() == count) {
            break;
        }

        if (frame.disposal == Disposal::clear) {
            clear(frame, canvas);
        } else if (frame.disposal == Disposal::restore) {
            canvas.pixels = before;
        }
    }
    return animation;
}

} // namespace lastfm
