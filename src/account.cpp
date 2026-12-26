#include "account.hpp"

#include "session_file.hpp"

#include <system_error>
#include <utility>

namespace lastfm {

namespace {

constexpr double kCheckEvery = 3;
constexpr double kPatience = 10 * 60;

} // namespace

Account::Account(const LastfmApi& api, std::filesystem::path session_file, OpenBrowser open_browser)
    : api_(api), session_file_(std::move(session_file)), open_browser_(std::move(open_browser)),
      session_(load_session(session_file_)), state_(session_ ? AccountState::signed_in : AccountState::signed_out)
{
}

void Account::sign_in(double clock)
{
    if (session_) { // it came while the player was asking again
        return;
    }
    if (state_ == AccountState::waiting_for_approval) { // the player closed the page, or didn't see it
        open_browser_(api_.authorization_url(token_));
        return;
    }

    const Response response = api_.post("auth.getToken", {});
    if (response.error != ApiError::none) {
        state_ = AccountState::failed;
        return;
    }

    token_ = response.body.at("token");
    state_ = AccountState::waiting_for_approval;
    next_check_ = clock + kCheckEvery;
    give_up_at_ = clock + kPatience;
    open_browser_(api_.authorization_url(token_));
}

void Account::sign_out()
{
    std::error_code ignored;
    std::filesystem::remove(session_file_, ignored);
    session_.reset();
    state_ = AccountState::signed_out;
}

void Account::reject()
{
    sign_out();
    state_ = AccountState::failed;
}

void Account::step(double clock)
{
    if (state_ != AccountState::waiting_for_approval || clock < next_check_) {
        return;
    }

    next_check_ = clock + kCheckEvery;
    const Response response = api_.post("auth.getSession", {{"token", token_}});
    if (response.error == ApiError::none) {
        const auto& session = response.body.at("session");
        session_ = Session{session.at("name"), session.at("key")};
        save_session(session_file_, *session_);
        state_ = AccountState::signed_in;
    } else if (clock > give_up_at_ || (response.error != ApiError::not_authorized_yet && !response.is_temporary())) {
        state_ = AccountState::failed;
    }
}

} // namespace lastfm
