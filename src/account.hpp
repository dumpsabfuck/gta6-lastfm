#pragma once

#include "lastfm_api.hpp"

#include <filesystem>
#include <functional>
#include <optional>
#include <string>

namespace lastfm {

enum class AccountState { signed_out, waiting_for_approval, signed_in, failed };

// Signs the player in through their browser, and remembers them.
class Account {
public:
    using OpenBrowser = std::function<void(const std::string& url)>;

    Account(const LastfmApi& api, std::filesystem::path session_file, OpenBrowser open_browser);

    void sign_in(double clock);
    void sign_out();

    // Last.fm took the session back.
    void reject();

    // Checks whether the player has approved. `clock` is in seconds and only goes forward.
    void step(double clock);

    AccountState state() const { return state_; }
    const std::optional<Session>& session() const { return session_; }

private:
    const LastfmApi& api_;
    std::filesystem::path session_file_;
    OpenBrowser open_browser_;
    std::optional<Session> session_;
    AccountState state_ = AccountState::signed_out;
    std::string token_;
    double next_check_ = 0;
    double give_up_at_ = 0;
};

} // namespace lastfm
