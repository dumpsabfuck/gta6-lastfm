cmake_minimum_required(VERSION 3.25)

file(READ package/vise.mod.json manifest)
string(JSON version GET ${manifest} version)
project(gta6-lastfm VERSION ${version} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded") # so players don't need to install anything
add_compile_options(/W4 /WX /utf-8)
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)

# ---- Dependencies ----

set(DOCTEST_NO_INSTALL ON)
include(FetchContent)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
    SYSTEM
)
FetchContent_Declare(doctest
    URL https://github.com/doctest/doctest/archive/refs/tags/v2.5.3.tar.gz
    URL_HASH SHA256=174ebc4e769928959614789c5b4e9c3d0a0f81a62bb608756b127bfebfb21331
    SYSTEM
)
FetchContent_Declare(vise
    URL https://github.com/letilav0/VISE/releases/download/v0.9.5/VISE-Developer-SDK-0.9.5-windows-x64.zip
    URL_HASH SHA256=0674fa531d03b715aa6a40cbfb113e13b130512e11880f3351b76a97e9bae6f8
)
FetchContent_MakeAvailable(json doctest vise)
find_package(VISE CONFIG REQUIRED PATHS ${vise_SOURCE_DIR} NO_DEFAULT_PATH)

# ---- The mod ----

add_library(core STATIC
    src/account.cpp
    src/catalog.cpp
    src/files.cpp
    src/https.cpp
    src/lastfm_api.cpp
    src/listener.cpp
    src/play.cpp
    src/play_store.cpp
    src/scrobbler.cpp
    src/session_file.cpp
    src/song_names.cpp
    src/worker.cpp
)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC nlohmann_json::nlohmann_json bcrypt crypt32 winhttp)

set(LASTFM_API_KEY "$ENV{LASTFM_API_KEY}" CACHE STRING "From https://www.last.fm/api/account/create")
set(LASTFM_API_SECRET "$ENV{LASTFM_API_SECRET}" CACHE STRING "The key's shared secret")

add_library(lastfm MODULE src/game.cpp src/mod.cpp src/plugin.cpp src/world_radio.cpp)
target_link_libraries(lastfm PRIVATE core vise::sdk_cpp shell32)
target_compile_definitions(lastfm PRIVATE
    LASTFM_API_KEY="${LASTFM_API_KEY}"
    LASTFM_API_SECRET="${LASTFM_API_SECRET}"
    LASTFM_VERSION="${PROJECT_VERSION}"
)
set_target_properties(lastfm PROPERTIES PREFIX "" SUFFIX ".asi")

# `cmake --install <build> --prefix <folder>` leaves there what goes in the game's folder.
install(DIRECTORY package/ DESTINATION packages/lastfm)
install(TARGETS lastfm LIBRARY DESTINATION packages/lastfm/plugins)

# ---- Tests ----

enable_testing()
add_executable(core_tests
    tests/account_test.cpp
    tests/lastfm_api_test.cpp
    tests/listener_test.cpp
    tests/play_store_test.cpp
    tests/play_test.cpp
    tests/scrobbler_test.cpp
    tests/song_names_test.cpp
)
target_link_libraries(core_tests PRIVATE core doctest::doctest_with_main)
add_test(NAME core COMMAND core_tests)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME scripts COMMAND Python3::Interpreter ${CMAKE_SOURCE_DIR}/tests/run_script_tests.py ${vise_SOURCE_DIR})
