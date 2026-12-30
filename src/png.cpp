#include "png.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <span>
#include <stdexcept>

namespace lastfm {

namespace {

constexpr size_t kPixel = 4;

uint32_t read_big_endian(const uint8_t* bytes)
{
    return uint32_t{bytes[0]} << 24 | uint32_t{bytes[1]} << 16 | uint32_t{bytes[2]} << 8 | bytes[3];
}

class Bits {
public:
    explicit Bits(std::span<const uint8_t> bytes) : bytes_(bytes) {}

    uint32_t take(int count)
    {
        uint32_t value = 0;
        for (int i = 0; i < count; ++i, ++at_) {
            if (at_ / 8 >= bytes_.size()) {
                throw std::runtime_error("the picture is cut");
            }
            value |= (bytes_[at_ / 8] >> at_ % 8 & 1u) << i;
        }
        return value;
    }
    void skip_to_byte() { at_ = (at_ + 7) / 8 * 8; }

private:
    std::span<const uint8_t> bytes_;
    size_t at_ = 0;
};

// A Huffman code, from the length of each symbol's.
class Code {
public:
    explicit Code(std::span<const uint8_t> lengths)
    {
        for (const uint8_t length : lengths) {
            ++counts_[length];
        }
        counts_[0] = 0;
        std::array<uint16_t, 17> starts{};
        for (size_t length = 0; length < counts_.size(); ++length) {
            starts[length + 1] = static_cast<uint16_t>(starts[length] + counts_[length]);
        }
        symbols_.resize(starts.back());
        for (size_t symbol = 0; symbol < lengths.size(); ++symbol) {
            if (lengths[symbol] != 0) {
                symbols_[starts[lengths[symbol]]++] = static_cast<uint16_t>(symbol);
            }
        }
    }

    uint32_t read(Bits& bits) const
    {
        uint32_t code = 0;
        uint32_t first = 0;
        uint32_t index = 0;
        for (size_t length = 1; length < counts_.size(); ++length) {
            code |= bits.take(1);
            if (code < first + counts_[length]) {
                return symbols_[index + code - first];
            }
            index += counts_[length];
            first = (first + counts_[length]) << 1;
            code <<= 1;
        }
        throw std::runtime_error("the picture is broken");
    }

private:
    std::array<uint16_t, 16> counts_{};
    std::vector<uint16_t> symbols_;
};

struct Codes {
    Code symbols;
    Code distances;
};

Codes read_codes(Bits& bits)
{
    constexpr uint8_t kOrder[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    const size_t symbols = bits.take(5) + 257;
    const size_t distances = bits.take(5) + 1;
    const size_t orders = bits.take(4) + 4;
    std::array<uint8_t, 19> order_lengths{};
    for (size_t i = 0; i < orders; ++i) {
        order_lengths[kOrder[i]] = static_cast<uint8_t>(bits.take(3));
    }

    const Code code(order_lengths);
    std::vector<uint8_t> lengths;
    while (lengths.size() < symbols + distances) {
        const uint32_t symbol = code.read(bits);
        if (symbol < 16) {
            lengths.push_back(static_cast<uint8_t>(symbol));
        } else if (symbol == 16) {
            const uint8_t last = lengths.empty() ? uint8_t{0} : lengths.back();
            lengths.insert(lengths.end(), 3 + bits.take(2), last);
        } else {
            lengths.insert(lengths.end(), symbol == 17 ? 3 + bits.take(3) : 11 + bits.take(7), uint8_t{0});
        }
    }
    const std::span<const uint8_t> all(lengths);
    return {Code(all.first(symbols)), Code(all.subspan(symbols, distances))};
}

Codes fixed_codes()
{
    std::array<uint8_t, 288> symbols;
    std::fill_n(symbols.begin(), 144, uint8_t{8});
    std::fill_n(symbols.begin() + 144, 112, uint8_t{9});
    std::fill_n(symbols.begin() + 256, 24, uint8_t{7});
    std::fill_n(symbols.begin() + 280, 8, uint8_t{8});
    std::array<uint8_t, 30> distances;
    distances.fill(5);
    return {Code(symbols), Code(distances)};
}

void unpack_block(Bits& bits, const Codes& codes, std::vector<uint8_t>& out, size_t size)
{
    constexpr uint16_t kLengths[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99,
        115, 131, 163, 195, 227, 258};
    constexpr uint8_t kLengthBits[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5,
        5, 0};
    constexpr uint16_t kDistances[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769,
        1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};

    constexpr uint32_t kEnd = 256;
    for (uint32_t symbol; (symbol = codes.symbols.read(bits)) != kEnd;) {
        if (symbol < kEnd) {
            out.push_back(static_cast<uint8_t>(symbol));
        } else {
            symbol -= kEnd + 1;
            if (symbol >= std::size(kLengths)) {
                throw std::runtime_error("the picture is broken");
            }
            const uint32_t length = kLengths[symbol] + bits.take(kLengthBits[symbol]);
            const uint32_t far = codes.distances.read(bits);
            if (far >= std::size(kDistances)) {
                throw std::runtime_error("the picture is broken");
            }
            const uint32_t distance = kDistances[far] + bits.take(far < 2 ? 0 : static_cast<int>(far / 2 - 1));
            if (distance > out.size()) {
                throw std::runtime_error("the picture is broken");
            }
            for (uint32_t i = 0; i < length; ++i) {
                out.push_back(out[out.size() - distance]);
            }
        }
        if (out.size() > size) {
            throw std::runtime_error("the picture is broken");
        }
    }
}

std::vector<uint8_t> unpack(std::span<const uint8_t> packed, size_t size)
{
    Bits bits(packed);
    bits.take(16); // zlib's header
    std::vector<uint8_t> out;
    out.reserve(size);
    for (bool is_last = false; !is_last;) {
        is_last = bits.take(1) != 0;
        switch (bits.take(2)) {
        case 0: {
            bits.skip_to_byte();
            const uint32_t length = bits.take(16);
            bits.take(16);
            for (uint32_t i = 0; i < length; ++i) {
                out.push_back(static_cast<uint8_t>(bits.take(8)));
            }
            break;
        }
        case 1:
            unpack_block(bits, fixed_codes(), out, size);
            break;
        case 2:
            unpack_block(bits, read_codes(bits), out, size);
            break;
        default:
            throw std::runtime_error("the picture is broken");
        }
    }
    if (out.size() != size) {
        throw std::runtime_error("the picture is broken");
    }
    return out;
}

uint8_t guess(uint8_t filter, int left, int up, int corner)
{
    switch (filter) {
    case 1:
        return static_cast<uint8_t>(left);
    case 2:
        return static_cast<uint8_t>(up);
    case 3:
        return static_cast<uint8_t>((left + up) / 2);
    case 4: {
        const int far_left = std::abs(up - corner);
        const int far_up = std::abs(left - corner);
        const int far_corner = std::abs(left + up - 2 * corner);
        return static_cast<uint8_t>(
            far_left <= far_up && far_left <= far_corner ? left : far_up <= far_corner ? up : corner);
    }
    default:
        return 0;
    }
}

Image read(const std::vector<uint8_t>& file, uint32_t longest_side)
{
    constexpr uint8_t kStart[] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    constexpr uint8_t kFormat[] = {8, 6, 0, 0, 0}; // the only one we read
    if (file.size() < 33 || std::memcmp(file.data(), kStart, sizeof kStart) != 0 ||
        std::memcmp(&file[24], kFormat, sizeof kFormat) != 0) {
        return {};
    }
    Image image{read_big_endian(&file[16]), read_big_endian(&file[20]), {}};
    if (image.width == 0 || image.height == 0 || image.width > longest_side || image.height > longest_side) {
        return {};
    }

    std::vector<uint8_t> packed;
    for (size_t at = sizeof kStart; at + 12 <= file.size();) {
        const size_t size = read_big_endian(&file[at]);
        if (size > file.size() - at - 12) {
            return {};
        }
        if (std::memcmp(&file[at + 4], "IDAT", 4) == 0) {
            packed.insert(packed.end(), &file[at + 8], &file[at + 8] + size);
        }
        at += size + 12;
    }

    // Each row says how its bytes were guessed from the ones before, and has what was missing.
    const size_t row = image.width * kPixel;
    const std::vector<uint8_t> rows = unpack(packed, (row + 1) * image.height);
    image.pixels.resize(row * image.height);
    for (size_t y = 0; y < image.height; ++y) {
        const uint8_t* from = &rows[y * (row + 1)];
        uint8_t* to = &image.pixels[y * row];
        for (size_t x = 0; x < row; ++x) {
            const int left = x < kPixel ? 0 : to[x - kPixel];
            const int up = y == 0 ? 0 : *(to + x - row);
            const int corner = x < kPixel || y == 0 ? 0 : *(to + x - row - kPixel);
            to[x] = static_cast<uint8_t>(from[x + 1] + guess(from[0], left, up, corner));
        }
    }
    return image;
}

} // namespace

Image read_png(const std::vector<uint8_t>& file, uint32_t longest_side)
{
    try {
        return read(file, longest_side);
    } catch (const std::runtime_error&) {
        return {};
    }
}

} // namespace lastfm
