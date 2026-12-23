#include "money_hud.hpp"

#include <doctest/doctest.h>

#include <cstring>
#include <utility>
#include <vector>

using namespace lastfm;

namespace {

constexpr uint32_t kBank = 0x2020CA33;
constexpr uint32_t kWallet = 0xC5A11701;
constexpr uint32_t kBag = 0x291D1D15;
constexpr uint32_t kStash = 0xAD831A65;
constexpr uint32_t kWeapon = 0x95E0BC14;
constexpr uint32_t kMoneyPlace = 0x4AF20EAA;
constexpr uint32_t kWalletIcon = 0x9EC5C9B7;
constexpr uint8_t kShown = 2;

struct Element {
    uint8_t bytes[0x160]{};

    Element(uint32_t number, float x, float y, float width, float height)
    {
        put(0x80, 0x99DEB9C4u);
        put(0x84, number);
        put(0x118, width);
        put(0x11C, height);
        put(0x120, x);
        put(0x124, y);
        bytes[0x157] = 100;
    }

    template <typename T>
    void put(size_t at, T value)
    {
        std::memcpy(bytes + at, &value, sizeof value);
    }
};

// The game's list of elements, with the bank over the wallet.
struct Screen {
    Element bank{kBank, 3020, 56, 756, 76};
    Element wallet{kWallet, 3020, 132, 756, 76};
    Element extra{0, 3020, 208, 756, 76};
    Element place{kMoneyPlace, 3020, 56, 756, 152};
    Element other{1, 0, 0, 9, 9};
    std::vector<const Element*> elements = std::vector<const Element*>(500, &other);
    std::vector<uint8_t> flags = std::vector<uint8_t>(500);
    struct {
        const void* elements;
        uint32_t capacity;
        uint32_t count;
        const void* flags;
    } list{elements.data(), 600, 500, flags.data()};
    MoneyHud hud{reinterpret_cast<uint64_t>(&list) - 0x074E5380};

    Screen()
    {
        elements[450] = &bank;
        elements[451] = &wallet;
        elements[452] = &extra;
        elements[453] = &place;
        flags[450] = flags[451] = flags[452] = flags[453] = kShown;
    }

    // It takes a few frames to go through the list.
    MoneyHud::View look()
    {
        for (int frame = 0; frame < 5; ++frame) {
            hud.look();
        }
        return hud.look();
    }
};

// The money with its top at `top`, and the bank in its place.
MoneyHud::View shown(int opacity, float top, bool is_full = true, bool is_choosing = false)
{
    return {.opacity = opacity, .right = 3776, .top = top, .is_choosing = is_choosing, .is_full = is_full,
        .home_right = 3776, .home_top = 56};
}

const MoneyHud::View kHidden{.home_right = 3776, .home_top = 56};

} // namespace

TEST_CASE("the line goes under the last one that is showing")
{
    Screen screen;
    CHECK(screen.look() == shown(100, 208));
    screen.flags[451] = 0;
    CHECK(screen.look() == shown(100, 132, false));
    screen.flags[450] = 0;
    CHECK(screen.look() == kHidden);
}

TEST_CASE("before there is a bank, the arrow shows the wallet and the money kept at home")
{
    Screen screen;
    screen.flags[450] = 0;
    screen.extra.put(0x84, kStash);
    CHECK(screen.look() == shown(100, 284));
    screen.flags[451] = 0;
    CHECK(screen.look() == shown(100, 284, false));
    screen.flags[451] = kShown;
    screen.extra.put(0x84, kBag);
    CHECK(screen.look() == shown(100, 284, false));
}

TEST_CASE("the bag of a robbery is money, and what else goes there only takes room")
{
    Screen screen;
    screen.bank.bytes[0x157] = screen.wallet.bytes[0x157] = 38;
    screen.extra.put(0x84, kBag);
    CHECK(screen.look() == shown(100, 284));
    screen.extra.put(0x84, kWeapon);
    CHECK(screen.look() == shown(38, 284));
}

TEST_CASE("a grey icon means the game is asking which money to use")
{
    Screen screen;
    screen.extra.put(0x84, kWalletIcon);
    CHECK(screen.look() == shown(100, 208));
    screen.extra.put(0x13C, 0x86F0B991u);
    CHECK(screen.look() == shown(100, 208, true, true));
    screen.flags[452] = 0;
    CHECK(screen.look() == shown(100, 208));
}

TEST_CASE("without money, its place still goes down for a weapon and back up after it")
{
    Screen screen;
    screen.flags[450] = screen.flags[451] = screen.flags[452] = 0;
    screen.place.put(0x120, 3776.0f); // it has no size when it is empty
    screen.place.put(0x118, 0.0f);
    CHECK(screen.look() == kHidden);

    screen.extra.put(0x84, kWeapon);
    screen.flags[452] = kShown;
    screen.place.put(0x124, 246.0f);
    CHECK(screen.look() == MoneyHud::View{.home_right = 3776, .home_top = 246});

    screen.bank.put(0x124, 246.0f); // where the bank last showed says nothing
    screen.flags[450] = kShown;
    screen.look();
    screen.flags[450] = screen.flags[452] = 0;
    screen.place.put(0x124, 56.0f);
    CHECK(screen.look() == kHidden);
}

TEST_CASE("the money's place only counts with the HUD on the screen")
{
    Screen screen;
    screen.flags[450] = screen.flags[451] = screen.flags[452] = screen.flags[453] = 0;
    screen.place.put(0x124, 296.0f); // before the game first shows it
    CHECK(screen.look().home_top == 56);
    screen.place.put(0x124, 70.0f);
    screen.flags[453] = kShown;
    CHECK(screen.look().home_top == 70);
    screen.flags[453] = 0;
    screen.place.put(0x124, 296.0f);
    CHECK(screen.look().home_top == 70);
}

TEST_CASE("the game may take the money away and put it somewhere else")
{
    Screen screen;
    screen.look();
    screen.list.elements = reinterpret_cast<const void*>(16); // no memory there
    CHECK(screen.hud.look() == MoneyHud::View{});
    screen.list.elements = nullptr;
    CHECK(screen.hud.look() == MoneyHud::View{});

    screen.list.elements = screen.elements.data();
    std::swap(screen.elements[451], screen.elements[20]);
    std::swap(screen.flags[451], screen.flags[20]);
    CHECK(screen.look() == shown(100, 208));
}
