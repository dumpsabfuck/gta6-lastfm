#include "account.hpp"

#include "fake_lastfm.hpp"
#include "session_file.hpp"
#include "temporary_folder.hpp"

#include <doctest/doctest.h>

using namespace lastfm;

namespace {

struct SignIn {
    TemporaryFolder folder;
    FakeLastfm web;
    LastfmApi api = web.api();
    std::string opened;
    Account account{api, folder.path / "session.dat", [this](const std::string& url) { opened = url; }};
};

} // namespace

TEST_CASE("signing in waits for the player's approval, and is remembered")
{
    SignIn test;
    test.web.errors["auth.getSession"] = ApiError::not_authorized_yet;
    test.account.sign_in(0);
    CHECK(test.opened == "https://www.last.fm/api/auth/?api_key=KEY&token=TOKEN");
    test.account.step(5);
    CHECK(test.account.state() == AccountState::waiting_for_approval);

    test.web.errors.clear();
    test.account.step(10);
    CHECK(test.account.state() == AccountState::signed_in);
    CHECK(load_session(test.folder.path / "session.dat")->key == "SESSION");
}

TEST_CASE("asking again opens the same page")
{
    SignIn test;
    test.web.errors["auth.getSession"] = ApiError::not_authorized_yet;
    test.account.sign_in(0);
    test.opened.clear();
    test.account.sign_in(20);
    CHECK_FALSE(test.opened.empty());
    CHECK(test.web.sent("auth.getToken").size() == 1);
}

TEST_CASE("asking again just after signing in keeps the account")
{
    SignIn test;
    test.account.sign_in(0);
    test.account.step(5);
    test.opened.clear();
    test.account.sign_in(6);
    CHECK(test.account.state() == AccountState::signed_in);
    CHECK(test.opened.empty());
}

TEST_CASE("signing in gives up after ten minutes")
{
    SignIn test;
    test.web.errors["auth.getSession"] = ApiError::not_authorized_yet;
    test.account.sign_in(0);
    test.account.step(601);
    CHECK(test.account.state() == AccountState::failed);
}

TEST_CASE("signing out forgets the account")
{
    SignIn test;
    test.account.sign_in(0);
    test.account.step(5);
    test.account.sign_out();
    CHECK(test.account.state() == AccountState::signed_out);
    CHECK_FALSE(load_session(test.folder.path / "session.dat"));
}
