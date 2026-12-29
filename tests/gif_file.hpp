#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Writes a GIF, a part at a time.
struct GifFile {
    using Palette = std::vector<uint8_t>; // three to a color, for a power of two of them

    struct Frame {
        int left = 0;
        int top = 0;
        int width = 0;
        int height = 0;
        std::vector<uint8_t> colors; // in the order of the file, even if that isn't from top to bottom
        int delay = 10;              // hundredths of a second
        int disposal = 1;
        std::optional<uint8_t> transparent;
        Palette palette = {};
        bool is_interlaced = false;
    };

    std::vector<uint8_t> bytes;

    GifFile(int width, int height, const Palette& palette, std::string_view version = "89a")
    {
        add_text("GIF");
        add_text(version);
        add_number(width);
        add_number(height);
        bytes.push_back(flags_of(palette));
        bytes.insert(bytes.end(), {0, 0}); // the background and the shape of the pixels
        bytes.insert(bytes.end(), palette.begin(), palette.end());
    }

    void add_control(const Frame& frame)
    {
        const int flags = frame.disposal << 2 | (frame.transparent ? 1 : 0);
        bytes.insert(bytes.end(), {0x21, 0xF9, 4, static_cast<uint8_t>(flags)});
        add_number(frame.delay);
        bytes.insert(bytes.end(), {frame.transparent.value_or(0), 0});
    }

    void start_picture(const Frame& frame, int smallest = 2) // its data comes next, in blocks
    {
        bytes.push_back(0x2C);
        for (const int number : {frame.left, frame.top, frame.width, frame.height}) {
            add_number(number);
        }
        bytes.push_back(static_cast<uint8_t>(flags_of(frame.palette) | (frame.is_interlaced ? 0x40 : 0)));
        bytes.insert(bytes.end(), frame.palette.begin(), frame.palette.end());
        bytes.push_back(static_cast<uint8_t>(smallest));
    }

    void add_picture(const Frame& frame, int smallest = 2)
    {
        start_picture(frame, smallest);
        add_blocks(pack(frame.colors, smallest));
    }

    void add(const Frame& frame, int smallest = 2)
    {
        add_control(frame);
        add_picture(frame, smallest);
    }

    void add_blocks(const std::vector<uint8_t>& data)
    {
        for (size_t at = 0; at < data.size(); at += 255) {
            const size_t size = std::min<size_t>(data.size() - at, 255);
            bytes.push_back(static_cast<uint8_t>(size));
            bytes.insert(bytes.end(), data.begin() + static_cast<ptrdiff_t>(at),
                data.begin() + static_cast<ptrdiff_t>(at + size));
        }
        bytes.push_back(0);
    }

    void end() { bytes.push_back(0x3B); }

    std::string text() const { return {bytes.begin(), bytes.end()}; }

    // With every code that LZW makes. `clears` is whether to start again when there is no room for more.
    static std::vector<uint8_t> pack(const std::vector<uint8_t>& colors, int smallest, bool clears = true)
    {
        std::vector<uint8_t> packed;
        uint32_t waiting = 0;
        int count = 0;
        int bits = smallest + 1;
        const auto put = [&](uint32_t code) {
            waiting |= code << count;
            for (count += bits; count >= 8; count -= 8, waiting >>= 8) {
                packed.push_back(static_cast<uint8_t>(waiting));
            }
        };

        const uint32_t clear = 1u << smallest;
        std::map<std::pair<uint32_t, uint8_t>, uint32_t> codes; // by the code of the text before, and its last color
        uint32_t next = clear + 2;
        put(clear);
        std::optional<uint32_t> text;
        for (const uint8_t color : colors) {
            if (!text) {
                text = color;
                continue;
            }
            if (const auto known = codes.find({*text, color}); known != codes.end()) {
                text = known->second;
                continue;
            }
            put(*text);
            if (next < 4096) {
                if (next == 1u << bits) {
                    ++bits;
                }
                codes[{*text, color}] = next++;
            } else if (clears) {
                put(clear);
                codes.clear();
                next = clear + 2;
                bits = smallest + 1;
            }
            text = color;
        }
        if (text) {
            put(*text);
            if (next == 1u << bits && bits < 12) {
                ++bits;
            }
        }
        put(clear + 1);
        if (count > 0) {
            packed.push_back(static_cast<uint8_t>(waiting));
        }
        return packed;
    }

private:
    void add_text(std::string_view text) { bytes.insert(bytes.end(), text.begin(), text.end()); }

    void add_number(int number)
    {
        bytes.insert(bytes.end(), {static_cast<uint8_t>(number), static_cast<uint8_t>(number >> 8)});
    }

    static uint8_t flags_of(const Palette& palette)
    {
        uint8_t flags = 0;
        for (size_t colors = palette.size() / 3; colors > 2; colors /= 2) {
            ++flags;
        }
        return palette.empty() ? uint8_t{0} : static_cast<uint8_t>(flags | 0x80);
    }
};
