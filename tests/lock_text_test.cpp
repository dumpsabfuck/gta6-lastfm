#include "windows/lock_text.hpp"

#include <doctest/doctest.h>

#include <string>

using lastfm::find_lock_text;

TEST_CASE("VISE's text of the lock is only taken when it's there once, and whole")
{
    const std::string text(lastfm::kLockText, sizeof lastfm::kLockText);
    const std::string other("other\0", 6);
    CHECK(find_lock_text(other + text + other) == other.size());
    CHECK(find_lock_text(other) == std::string::npos);
    CHECK(find_lock_text("") == std::string::npos);
    CHECK(find_lock_text(text + other + text) == std::string::npos);
    CHECK(find_lock_text(other + text.substr(0, text.size() - 1) + " 48" + other) == std::string::npos);
    CHECK(find_lock_text(other + "56 " + text.substr(1) + other) == std::string::npos);
    CHECK(find_lock_text(std::string(lastfm::kAnyLockText, sizeof lastfm::kAnyLockText)) == std::string::npos);
}
