#pragma once

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

// A PNG in RGBA around what is said to be its packed rows. The checksums are zeros, since nobody looks at them.
inline std::vector<uint8_t> wrap_png(uint32_t width, uint32_t height, const std::vector<uint8_t>& packed)
{
    std::vector<uint8_t> file{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    const auto add_number = [&](uint32_t number) {
        for (const int shift : {24, 16, 8, 0}) {
            file.push_back(static_cast<uint8_t>(number >> shift));
        }
    };
    const auto add_chunk = [&](std::string_view name, uint32_t size) {
        add_number(size);
        file.insert(file.end(), name.begin(), name.end());
    };
    add_chunk("IHDR", 13);
    add_number(width);
    add_number(height);
    file.insert(file.end(), {8, 6, 0, 0, 0});
    add_number(0);
    add_chunk("IDAT", static_cast<uint32_t>(packed.size()));
    file.insert(file.end(), packed.begin(), packed.end());
    add_number(0);
    add_chunk("IEND", 0);
    add_number(0);
    return file;
}

// With all of `pixels`, even if the size says something else.
inline std::vector<uint8_t> make_png(uint32_t width, uint32_t height, const std::vector<uint8_t>& pixels)
{
    std::vector<uint8_t> rows;
    const size_t row = size_t{width} * 4;
    for (size_t at = 0; at < pixels.size(); at += row) {
        rows.push_back(0); // not guessed from the others
        rows.insert(rows.end(), pixels.begin() + static_cast<ptrdiff_t>(at),
            pixels.begin() + static_cast<ptrdiff_t>(std::min(at + row, pixels.size())));
    }

    std::vector<uint8_t> packed;
    packed.reserve(rows.size() + 64);
    packed.insert(packed.end(), {uint8_t{0x78}, uint8_t{0x01}});
    size_t at = 0;
    do { // in blocks that aren't compressed, which have a limit
        const size_t size = std::min<size_t>(rows.size() - at, 0xFFFF);
        const bool is_last = at + size == rows.size();
        packed.insert(packed.end(), {static_cast<uint8_t>(is_last), static_cast<uint8_t>(size),
            static_cast<uint8_t>(size >> 8), static_cast<uint8_t>(~size), static_cast<uint8_t>(~size >> 8)});
        packed.insert(packed.end(), rows.begin() + static_cast<ptrdiff_t>(at),
            rows.begin() + static_cast<ptrdiff_t>(at + size));
        at += size;
    } while (at < rows.size());
    packed.insert(packed.end(), 4, uint8_t{0});
    return wrap_png(width, height, packed);
}

inline std::string as_text(const std::vector<uint8_t>& file)
{
    return {file.begin(), file.end()};
}
