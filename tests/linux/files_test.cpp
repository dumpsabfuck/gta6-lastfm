#include "files.hpp"

#include "session_file.hpp"
#include "../temporary_folder.hpp"

#include <doctest/doctest.h>

#include <sys/stat.h>

#include <fstream>
#include <iterator>

using namespace lastfm;

namespace {

int mode_of(const std::filesystem::path& path)
{
    struct stat info{};
    return stat(path.c_str(), &info) == 0 ? info.st_mode & 0777 : -1;
}

} // namespace

TEST_CASE("only the player can read the account")
{
    const TemporaryFolder folder;
    const auto file = folder.path / "session.dat";
    const mode_t before = umask(0);
    std::ofstream(file) << "old"; // open to everyone
    CHECK(mode_of(file) == 0666);
    CHECK(save_session(file, {"user", "key"}));
    umask(before);

    CHECK(mode_of(file) == 0600);
    const auto session = load_session(file);
    REQUIRE(session);
    CHECK(session->user == "user");
    CHECK(session->key == "key");
}

TEST_CASE("a file is replaced whole or not at all")
{
    const TemporaryFolder folder;
    const auto file = folder.path / "plays.json";
    CHECK(write_file(file, "one"));
    std::ifstream reader(file); // whoever has the old one open keeps it
    std::ofstream(folder.path / "plays.json.part") << "left by a crash";
    CHECK(write_file(file, "two"));
    CHECK(read_file(file) == "two");
    CHECK(std::string(std::istreambuf_iterator<char>(reader), {}) == "one");
    CHECK_FALSE(std::filesystem::exists(folder.path / "plays.json.part"));

    std::filesystem::create_directory(folder.path / "folder");
    CHECK_FALSE(write_file(folder.path / "folder", "three"));
    CHECK_FALSE(std::filesystem::exists(folder.path / "folder.part"));
    CHECK_FALSE(write_file(folder.path / "missing" / "file", "four"));
}
