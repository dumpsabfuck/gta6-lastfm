#include "lastfm_api.hpp"

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <format>

namespace lastfm {

// RFC 1321.
std::string md5(const std::string& text)
{
    constexpr int kShifts[4][4] = {{7, 12, 17, 22}, {5, 9, 14, 20}, {4, 11, 16, 23}, {6, 10, 15, 21}};

    std::string data = text + '\x80';
    data.resize((data.size() + 8 + 63) / 64 * 64);
    for (int byte = 0; byte < 8; ++byte) { // the size in bits, at the end
        data[data.size() - 8 + byte] = static_cast<char>(uint64_t{text.size()} * 8 >> 8 * byte);
    }

    std::array<uint32_t, 4> state = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476};
    for (std::size_t block = 0; block < data.size(); block += 64) {
        std::array<uint32_t, 16> words{};
        for (std::size_t i = 0; i < 64; ++i) {
            words[i / 4] |= uint32_t{static_cast<unsigned char>(data[block + i])} << 8 * (i % 4);
        }

        auto [a, b, c, d] = state;
        for (uint32_t step = 0; step < 64; ++step) {
            uint32_t mixed = 0;
            uint32_t word = 0;
            switch (step / 16) {
            case 0: mixed = (b & c) | (~b & d); word = step; break;
            case 1: mixed = (d & b) | (~d & c); word = 5 * step + 1; break;
            case 2: mixed = b ^ c ^ d; word = 3 * step + 5; break;
            default: mixed = c ^ (b | ~d); word = 7 * step; break;
            }
            const auto constant = static_cast<uint32_t>(std::abs(std::sin(step + 1.0)) * 4294967296.0);
            const uint32_t sum = a + mixed + constant + words[word % 16];
            a = d;
            d = c;
            c = b;
            b += std::rotl(sum, kShifts[step / 16][step % 4]);
        }
        state = {state[0] + a, state[1] + b, state[2] + c, state[3] + d};
    }

    std::string hex;
    for (const uint32_t word : state) {
        hex += std::format("{:08x}", std::byteswap(word));
    }
    return hex;
}

} // namespace lastfm
