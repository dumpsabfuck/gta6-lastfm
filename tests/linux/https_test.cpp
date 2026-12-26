#include "https.hpp"

#include "fake_pengvin.hpp"
#include "files.hpp"
#include "../temporary_folder.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>

using namespace lastfm;

namespace {

const std::string kForm = "api_key=KEY&sk=SECRET%22%0A&format=json";

// A curl of our own, the first one in the PATH.
struct FakeCurl {
    TemporaryFolder folder;
    std::string path_before = std::getenv("PATH");

    explicit FakeCurl(const std::string& script)
    {
        fake_pengvin = {};
        const auto curl = folder.path / "curl";
        std::ofstream(curl) << "#!/bin/sh\ncat > '" << (folder.path / "input").string() << "'\n" << script << "\n";
        std::filesystem::permissions(curl, std::filesystem::perms::owner_all);
        setenv("PATH", (folder.path.string() + ":" + path_before).c_str(), 1);
    }
    ~FakeCurl() { setenv("PATH", path_before.c_str(), 1); }

    std::string input() const { return read_file(folder.path / "input").value_or(""); }
};

} // namespace

TEST_CASE("what is secret goes to curl's input, and never to the command")
{
    const FakeCurl curl("echo problem >&2; printf '{\"ok\": 1}'");
    CHECK(send_https(Verb::post, kForm) == "{\"ok\": 1}");
    CHECK(curl.input() == "url = \"https://ws.audioscrobbler.com/2.0/\"\ndata-raw = \"" + kForm + "\"\n");
    CHECK(fake_pengvin.flags == std::vector<uint32_t>{1});
    CHECK(std::ranges::none_of(fake_pengvin.arguments, [](const std::string& argument) {
        return argument.contains("KEY") || argument.contains("SECRET");
    }));

    CHECK(send_https(Verb::get, kForm) == "{\"ok\": 1}");
    CHECK(curl.input() == "url = \"https://ws.audioscrobbler.com/2.0/?" + kForm + "\"\n");
}

TEST_CASE("another server only gets the address")
{
    const FakeCurl curl("printf '{}'");
    CHECK(get_https("example.com", "/a/b") == "{}");
    CHECK(curl.input() == "url = \"https://example.com/a/b\"\n");
}

TEST_CASE("without a network in PengVIn, curl gets one try with its own")
{
    const FakeCurl curl("printf yes");
    fake_pengvin.network_problem = ENETUNREACH;
    CHECK(send_https(Verb::post, kForm) == "yes");
    CHECK(fake_pengvin.flags == std::vector<uint32_t>{1, 0});

    fake_pengvin.flags.clear();
    fake_pengvin.network_problem = EACCES;
    CHECK_FALSE(send_https(Verb::post, kForm));
    CHECK(fake_pengvin.flags == std::vector<uint32_t>{1});
}

TEST_CASE("no curl, no answer and too long an answer are all no connection")
{
    {
        const FakeCurl curl("exit 6");
        CHECK_FALSE(send_https(Verb::post, kForm));
    }
    {
        const FakeCurl curl("head -c 2000000 /dev/zero");
        CHECK_FALSE(send_https(Verb::post, kForm));
    }
    const FakeCurl curl("");
    setenv("PATH", "/nowhere", 1);
    CHECK_FALSE(send_https(Verb::post, kForm));
}
