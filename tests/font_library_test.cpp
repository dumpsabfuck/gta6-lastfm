#include "game_call.hpp"
#include "hud_letters.hpp"

#include <doctest/doctest.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif

#include <algorithm>
#include <cstring>
#include <string>

using namespace lastfm;

namespace {

constexpr uint64_t kSource = 1, kFiles = 2, kFile = 3;

struct {
    std::vector<uint8_t> library;
    bool has_archive;
    int32_t readable; // how much of it can be read
    int32_t done;
    int open_archives;
    int open_files;
} disk;

uint64_t* GAME_CALL open_archive(uint64_t* archive, const char* path, bool)
{
    ++disk.open_archives;
    const bool is_there = disk.has_archive && std::string(path) == "platform:/data/ui/scaleform/scaleform_fontlib.rpf";
    archive[0] = is_there ? kSource : 0;
    archive[1] = is_there ? kFiles : 0;
    return archive;
}

void GAME_CALL close_archive(uint64_t*)
{
    --disk.open_archives;
}

uint64_t GAME_CALL open_file(uint64_t files, uint32_t place)
{
    const bool is_there = files == kFiles && place == 2;
    disk.open_files += is_there;
    return is_there ? kFile : 0;
}

int32_t GAME_CALL size_of(uint64_t, uint64_t)
{
    return static_cast<int32_t>(disk.library.size());
}

int32_t GAME_CALL read_file(uint64_t, uint64_t, uint8_t* out, int32_t size)
{
    const int32_t count = std::min({size, 300, disk.readable - disk.done});
    std::copy_n(disk.library.begin() + disk.done, count, out);
    disk.done += count;
    return count;
}

int32_t GAME_CALL close_file(uint64_t, uint64_t)
{
    --disk.open_files;
    return 0;
}

const int32_t* volatile nothing = nullptr;

int32_t GAME_CALL touch_nothing(uint64_t, uint64_t)
{
    return *nothing;
}

uint8_t* reserve_image()
{
    constexpr size_t kSize = 0x6000000;
#ifdef _WIN32
    void* const memory = VirtualAlloc(nullptr, kSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    REQUIRE(memory != nullptr);
#else
    void* const memory = mmap(
        nullptr, kSize, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    REQUIRE(memory != MAP_FAILED);
#endif
    return static_cast<uint8_t*>(memory);
}

// Memory as big as the game, with a jump to ours where it has each function.
class FakeGame {
public:
    FakeGame()
    {
        static uint8_t* const image = reserve_image();
        image_ = image;
        put(0x00FC20B0, &open_archive);
        put(0x056DD4B0, &close_archive);
        put(0x015DBD90, &open_file);
        put(0x00049180, &size_of);
        put(0x00314330, &read_file);
        put(0x009DF730, &close_file);
    }

    template <typename Function>
    void put(uint64_t offset, Function* function)
    {
        uint8_t jump[] = {0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0}; // mov rax, function; jmp rax
        std::memcpy(jump + 2, &function, sizeof function);
        std::memcpy(image_ + offset, jump, sizeof jump);
    }

    std::vector<uint8_t> read() const { return read_font_library(reinterpret_cast<uint64_t>(image_)); }

private:
    uint8_t* image_ = nullptr;
};

void fill_disk()
{
    disk = {.library = std::vector<uint8_t>(1000), .has_archive = true, .readable = 1000};
    for (size_t i = 0; i < disk.library.size(); ++i) {
        disk.library[i] = static_cast<uint8_t>(i * 7);
    }
}

} // namespace

TEST_CASE("the game reads its font library for us, and closes it")
{
    FakeGame game;
    fill_disk();
    CHECK(game.read() == disk.library);
    CHECK(disk.open_files == 0);
    CHECK(disk.open_archives == 0);
}

TEST_CASE("half a font library is none")
{
    FakeGame game;
    fill_disk();
    disk.readable = 700;
    CHECK(game.read().empty());
    CHECK(disk.open_files == 0);
    CHECK(disk.open_archives == 0);
}

TEST_CASE("there is no font library when the game can't open it")
{
    FakeGame game;
    fill_disk();
    disk.has_archive = false;
    CHECK(game.read().empty());
    CHECK(disk.open_archives == 0);
}

TEST_CASE("the game failing on its font library leaves nothing open")
{
    FakeGame game;
    for (const uint64_t function : {0x00049180, 0x00314330}) { // its size, and reading it
        fill_disk();
        game.put(function, &touch_nothing);
        CHECK(game.read().empty());
        CHECK(disk.open_files == 0);
        CHECK(disk.open_archives == 0);
        game.put(0x00049180, &size_of);
    }
}
