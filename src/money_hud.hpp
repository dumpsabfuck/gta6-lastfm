#pragma once

#include <cstdint>

// The money at the top right of the screen: the bank, the wallet and, at times, others, like the bag of a robbery. The
// game has no native that says when it is showing, so this reads the elements of its interface.
namespace lastfm {

class MoneyHud {
public:
    // Where one more line fits, under what is there. In the interface's own units: the screen is 2160 high.
    struct View {
        int opacity = 0; // the money's, 0 to 100, and 0 when it isn't showing
        float right = 0;
        float top = 0;
        bool is_choosing = false; // in a store: an icon is grey, the one that would not pay
        bool is_full = false;     // all of it, as the arrow shows it, and not only what changed
        float home_right = 0;     // where the first line of money goes, even with none there
        float home_top = 0;
        bool operator==(const View&) const = default;
    };

    // Only for a build the mod knows, because it reads the game's memory.
    explicit MoneyHud(uint64_t image_base) : image_base_(image_base) {}

    // Every frame.
    View look() noexcept;

private:
    static constexpr int kBank = 0;
    static constexpr int kWallet = 1;
    static constexpr int kStash = 3; // the money kept at home, which the arrow shows before there is a bank
    static constexpr int kLines = 9;
    static constexpr int kPlace = kLines + 2;
    static constexpr int kIcons = kPlace + 1;
    static constexpr int kParts = kIcons + 2;
    struct Element {
        uint64_t address = 0; // 0 until it is found
        uint32_t index = 0;
    };
    struct List;

    View read_view();
    void find_parts(const List& list);

    uint64_t image_base_;
    Element parts_[kParts];
    uint32_t next_ = 0;
    float home_top_ = 56; // the last one with the HUD on the screen, because without it the game may not update it
};

} // namespace lastfm
