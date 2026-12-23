#include "money_hud.hpp"

#include "guard.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace lastfm {

namespace {

constexpr uint64_t kElements = 0x074E5380;
constexpr uint32_t kMaxElements = 65536;
constexpr uint32_t kElementsPerLook = 200; // there are some 1300
constexpr uint8_t kDrawn = 2;              // it, and everything it is inside of

// Each element has the number of the screen it is from and its own.
constexpr uint32_t kGrey = 0x86F0B991; // a colour, by its number
constexpr uint32_t kHudScreen = 0x99DEB9C4;
constexpr uint32_t kNumbers[] = {
    // The lines of money: the bank, the wallet, the bag, the stash, and five more that are the same.
    0x2020CA33, 0xC5A11701, 0x291D1D15, 0xAD831A65, 0x0A559167, 0xD4571E7F, 0xB2DA4CAD, 0xAB46E31E, 0x9E9D9182,
    // The two things that go above them with a weapon in hand.
    0x95E0BC14, 0x7FA789B1,
    // What the lines of money are inside of.
    0x4AF20EAA,
    // The icons of the bank and the wallet.
    0x618BDD0F, 0x9EC5C9B7,
};

template <typename T>
T read(uint64_t address) noexcept
{
    return *reinterpret_cast<const T*>(address);
}

bool is_part(uint64_t element, uint32_t number) noexcept
{
    return element != 0 && read<uint32_t>(element + 0x84) == number && read<uint32_t>(element + 0x80) == kHudScreen;
}

} // namespace

struct MoneyHud::List {
    uint64_t elements;
    uint32_t capacity;
    uint32_t count;
    uint64_t flags; // a byte for each one
};

// The game may take its interface down while we look at it.
MoneyHud::View MoneyHud::look() noexcept
{
    View view;
    if (!guarded([&] { view = read_view(); })) {
        std::fill(std::begin(parts_), std::end(parts_), Element{});
        return {};
    }
    return view;
}

MoneyHud::View MoneyHud::read_view()
{
    static_assert(std::size(kNumbers) == kParts);
    const auto list = read<List>(image_base_ + kElements);
    if (list.elements == 0 || list.flags == 0 || list.count > list.capacity || list.capacity > kMaxElements) {
        return {};
    }
    find_parts(list);

    View view;
    bool is_saved_shown = false;
    bool is_wallet_shown = false;
    for (int part = 0; part < kParts; ++part) {
        const auto [address, index] = parts_[part];
        if (address == 0) {
            continue;
        }
        const bool is_drawn = (read<uint8_t>(list.flags + index) & kDrawn) != 0;
        if (part >= kIcons) {
            view.is_choosing = view.is_choosing || (is_drawn && read<uint32_t>(address + 0x13C) == kGrey);
            continue;
        }
        const float top = read<float>(address + 0x124);
        const float right = read<float>(address + 0x120) + read<float>(address + 0x118);
        const float bottom = top + read<float>(address + 0x11C);
        if (!std::isfinite(right) || !std::isfinite(bottom)) {
            continue;
        }
        if (part == kPlace) {
            home_top_ = is_drawn ? top : home_top_;
            view.home_right = right;
            view.home_top = home_top_;
            continue;
        }
        if (!is_drawn) {
            continue;
        }
        view.top = std::max(view.top, bottom);
        if (part < kLines) {
            view.opacity = std::max(view.opacity, std::min<int>(read<uint8_t>(address + 0x157), 100));
            view.right = right;
            is_saved_shown = is_saved_shown || part == kBank || part == kStash;
            is_wallet_shown = is_wallet_shown || part == kWallet;
        }
    }
    view.is_full = is_saved_shown && is_wallet_shown;
    return view.opacity > 0 ? view : View{.home_right = view.home_right, .home_top = view.home_top};
}

// Some at a time, because until the game puts its interface up there is nothing to find.
void MoneyHud::find_parts(const List& list)
{
    bool is_missing = false;
    for (int part = 0; part < kParts; ++part) {
        Element& known = parts_[part];
        const bool is_there = known.address != 0 && known.index < list.count &&
            read<uint64_t>(list.elements + 8ull * known.index) == known.address && is_part(known.address, kNumbers[part]);
        if (!is_there) {
            known = {};
            is_missing = true;
        }
    }
    if (!is_missing) {
        return;
    }

    if (next_ >= list.count) {
        next_ = 0;
    }
    const uint32_t end = std::min(next_ + kElementsPerLook, list.count);
    for (; next_ < end; ++next_) {
        const auto element = read<uint64_t>(list.elements + 8ull * next_);
        for (int part = 0; part < kParts; ++part) {
            if (is_part(element, kNumbers[part])) {
                parts_[part] = {element, next_};
            }
        }
    }
}

} // namespace lastfm
