#include "worker.hpp"

#include "fake_lastfm.hpp"
#include "png_file.hpp"
#include "session_file.hpp"
#include "temporary_folder.hpp"
#include "update.hpp"

#include <doctest/doctest.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <future>
#include <mutex>
#include <stdexcept>
#include <thread>

using namespace lastfm;

namespace {

constexpr auto kStep = std::chrono::milliseconds(500); // of the worker

bool happens(const std::function<bool()>& condition)
{
    const auto deadline = std::chrono::steady_clock::now() + 10 * kStep;
    while (!condition()) {
        if (std::chrono::steady_clock::now() > deadline) {
            return false;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return true;
}

struct Running {
    FakeLastfm web;
    std::mutex mutex; // for `opened`
    std::vector<std::string> opened;
    std::mutex sign_in_page; // the worker is stuck opening it while a test has this
    std::atomic<int> checks = 0;
    std::mutex photo; // the server is stuck sending it while a test has this
    std::atomic<int> downloads = 0;
    std::atomic<int> logged = 0;
    Worker worker;

    Running(const TemporaryFolder& folder, Worker::CheckForUpdate check)
        : worker(web.api(), folder.path,
              [this](const std::string& url) {
                  {
                      const std::lock_guard lock(mutex);
                      opened.push_back(url);
                  }
                  if (url != kDownloadPage) {
                      const std::lock_guard wait(sign_in_page);
                  }
              },
              [this](const std::string&) { ++logged; },
              [this, check = std::move(check)] {
                  ++checks;
                  return check();
              },
              [this](const std::string&, const std::string&, size_t) -> std::optional<Download> {
                  ++downloads;
                  const std::lock_guard wait(photo);
                  return Download{200, as_text(make_png(2, 2, std::vector<uint8_t>(2 * 2 * 4, 255)))};
              })
    {
    }

    std::vector<std::string> pages()
    {
        const std::lock_guard lock(mutex);
        return opened;
    }

    bool can_sign_in()
    {
        worker.sign_in();
        return happens([this] { return worker.status().account == AccountState::waiting_for_approval; });
    }
};

// Never freed, like in the game, because the worker's threads may outlive the test.
Running& start(const TemporaryFolder& folder, Worker::CheckForUpdate check)
{
    return *new Running(folder, std::move(check));
}

} // namespace

TEST_CASE("the worker looks for an update once, and goes on telling about it")
{
    const TemporaryFolder folder;
    Running& test = start(folder, [] { return true; });
    CHECK(happens([&] { return test.worker.status().has_update; }));
    CHECK(test.can_sign_in());
    std::this_thread::sleep_for(2 * kStep);
    CHECK(test.worker.status().has_update);
    CHECK(test.checks == 1);
    test.worker.stop();
}

TEST_CASE("failing to look for an update doesn't get in the way of signing in")
{
    const TemporaryFolder folder;
    Running& test = start(folder, []() -> bool { throw std::runtime_error("no"); });
    CHECK(happens([&] { return test.checks == 1; }));
    CHECK(test.can_sign_in());
    CHECK_FALSE(test.worker.status().has_update);
    test.worker.stop();
}

TEST_CASE("a slow answer about the update holds neither signing in nor the end of the game")
{
    const TemporaryFolder folder;
    std::promise<void> answer;
    std::promise<void> answered;
    Running& test = start(folder, [&]() -> bool {
        answer.get_future().wait();
        answered.set_value_at_thread_exit();
        return true;
    });
    CHECK(happens([&] { return test.checks == 1; }));
    CHECK(test.can_sign_in());

    const auto before = std::chrono::steady_clock::now();
    test.worker.stop();
    CHECK(std::chrono::steady_clock::now() - before < kStep);

    answer.set_value();
    answered.get_future().wait(); // it uses what is on the stack
}

TEST_CASE("the download page opens in the browser")
{
    const TemporaryFolder folder;
    Running& test = start(folder, [] { return false; });
    test.worker.open_download_page();
    CHECK(happens([&] { return !test.pages().empty(); }));
    std::this_thread::sleep_for(2 * kStep);
    CHECK(test.pages() ==
        std::vector<std::string>{"https://github.com/dumpsabfuck/gta6-lastfm/releases/latest"});
    CHECK_FALSE(test.worker.status().has_update);
    test.worker.stop();
}

TEST_CASE("the download page doesn't wait for what the worker is doing")
{
    const TemporaryFolder folder;
    Running& test = start(folder, [] { return false; });
    {
        const std::lock_guard hold(test.sign_in_page);
        test.worker.sign_in();
        CHECK(happens([&] { return test.pages().size() == 1; }));
        test.worker.open_download_page();
        CHECK(happens([&] { return test.pages().size() == 2; }));
    }
    test.worker.stop();
}

TEST_CASE("the photo comes and goes with the account, and signing out doesn't wait for it")
{
    const TemporaryFolder folder;
    REQUIRE(save_session(folder.path / "session.dat", {"player", "SESSION"}));
    Running& test = start(folder, [] { return false; });
    {
        const std::lock_guard hold(test.photo);
        CHECK(happens([&] { return !test.web.sent("user.getInfo").empty(); }));
        CHECK(happens([&] { return test.worker.status().user == "player"; }));
        CHECK_FALSE(test.worker.status().photo);
        test.worker.sign_out();
        CHECK(happens([&] { return test.worker.status().account == AccountState::signed_out; }));
    }
    std::this_thread::sleep_for(2 * kStep);
    CHECK_FALSE(test.worker.status().photo);

    CHECK(test.can_sign_in());
    CHECK(happens([&] { return test.worker.status().account == AccountState::signed_in; }));
    CHECK(happens([&] { return test.worker.status().photo != nullptr; }));
    CHECK(test.web.sent("user.getInfo").size() == 1); // it is the same account
    test.worker.sign_out();
    CHECK(happens([&] { return !test.worker.status().photo; }));
    CHECK(test.logged == 0);
    test.worker.stop();
}

TEST_CASE("the cover is only downloaded for who can show it, and goes with its song")
{
    const TemporaryFolder folder;
    REQUIRE(save_session(folder.path / "session.dat", {"player", "SESSION"}));
    Running& test = start(folder, [] { return false; });
    CHECK(happens([&] { return test.worker.status().photo != nullptr; }));
    CHECK(test.downloads == 1);

    const std::string hash = "00112233445566778899aabbccddeeff";
    const std::string address = "https://lastfm.freetls.fastly.net/i/u/34s/" + hash + ".png";
    const nlohmann::json album{{"image", nlohmann::json::array({{{"#text", address}}})}};
    test.web.tracks[{"ONE", "WITH"}] = {.artist = "One", .title = "With", .album = album};
    test.web.tracks[{"ONE", "WITHOUT"}] = {.artist = "One", .title = "Without"};
    const Song with{"ONE", "WITH"};
    const Song without{"ONE", "WITHOUT"};
    test.worker.set_playing(Play{.song = with});
    CHECK(happens([&] { return test.worker.status().tracks.contains(with); }));
    std::this_thread::sleep_for(2 * kStep);
    CHECK(test.downloads == 1);
    CHECK_FALSE(test.worker.status().cover);

    {
        const std::lock_guard hold(test.photo); // a slow cover holds neither the songs nor signing out
        test.worker.set_wants_covers(true);
        CHECK(happens([&] { return test.downloads == 2; }));
        test.worker.set_playing(Play{.song = without});
        CHECK(happens([&] { return test.worker.status().tracks.contains(without); }));
    }
    std::this_thread::sleep_for(2 * kStep);
    CHECK_FALSE(test.worker.status().cover);

    test.worker.set_playing(Play{.song = with});
    CHECK(happens([&] { return test.worker.status().cover != nullptr; }));
    CHECK(test.worker.status().cover->hash == hash);
    CHECK(test.downloads == 2); // it was on its way when the song changed
    CHECK(std::filesystem::exists(folder.path / "covers" / (hash + ".png")));
    CHECK(test.web.sent("track.getInfo").size() == 2);
    test.worker.set_playing(std::nullopt);
    CHECK(happens([&] { return !test.worker.status().cover; }));
    CHECK(test.logged == 3); // the two songs on the profile, one of them twice
    test.worker.stop();
}
