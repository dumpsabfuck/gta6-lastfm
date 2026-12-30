cmake_minimum_required(VERSION 3.25)

file(READ package/vise.mod.json manifest)
string(JSON version GET ${manifest} version)
project(gta6-lastfm VERSION ${version} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded") # so players don't need to install anything
if(WIN32)
    add_compile_options(/W4 /WX /utf-8)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
else()
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Release)
    endif()
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)
    set(CMAKE_CXX_VISIBILITY_PRESET hidden)
    add_compile_options(-Wall -Wextra -Werror -Wno-missing-field-initializers)
endif()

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
if(WIN32)
    find_package(VISE CONFIG REQUIRED PATHS ${vise_SOURCE_DIR} NO_DEFAULT_PATH)
else()
    # The VISE of PengVIn takes the same plugins, so the headers are all it needs.
    add_library(vise_headers INTERFACE)
    target_include_directories(vise_headers SYSTEM INTERFACE ${vise_SOURCE_DIR}/include)
    add_library(vise::sdk_cpp ALIAS vise_headers)

    # Under the GPL, version 3 or later, so it stays out of this repo.
    set(PENGVIN_MODS https://git.gtahub.st/api/v1/repos/pengvin-community/pengvin-community-mods/raw)
    file(DOWNLOAD
        "${PENGVIN_MODS}/sdk/pengvin-mod/include/pengvin_mod.h?ref=f6a57e068f3056502e7ef1bf59071fef8e4a1ef5"
        ${CMAKE_BINARY_DIR}/pengvin/pengvin_mod.h
        EXPECTED_HASH SHA256=e3c0b9283b3152e38334f6007eb9563866de7ca2440be01d4cc1d983fc338fe2)
endif()

# What VISE reads the game's fonts with, which its SDK leaves out.
set(FONT_READER ${CMAKE_BINARY_DIR}/font_reader)
set(VISE_CORE https://raw.githubusercontent.com/letilav0/VISE/v0.9.5/core)
file(DOWNLOAD ${VISE_CORE}/src/swf_raster.cpp ${FONT_READER}/swf_raster.cpp
    EXPECTED_HASH SHA256=1f01baf456bff3cf49713414e0ba96af9ec66b4615fab1be89853b18d41e4800)
file(DOWNLOAD ${VISE_CORE}/include/vise/swf_raster.hpp ${FONT_READER}/vise/swf_raster.hpp
    EXPECTED_HASH SHA256=c413c4caf55f7592f6c03fecc22440a98c8a9411e98770288ab01a04077c46a2)
add_library(font_reader STATIC ${FONT_READER}/swf_raster.cpp)
target_include_directories(font_reader SYSTEM PUBLIC ${FONT_READER})

# ---- The mod ----

add_library(core STATIC
    src/account.cpp
    src/catalog.cpp
    src/cover.cpp
    src/cover_display.cpp
    src/crop.cpp
    src/files.cpp
    src/font_library.cpp
    src/gif.cpp
    src/hud_letters.cpp
    src/image_server.cpp
    src/lastfm_api.cpp
    src/listener.cpp
    src/md5.cpp
    src/money_hud.cpp
    src/photo.cpp
    src/play.cpp
    src/play_store.cpp
    src/png.cpp
    src/scrobbler.cpp
    src/song_names.cpp
    src/update.cpp
    src/worker.cpp
)
target_include_directories(core PUBLIC src)
target_link_libraries(core PUBLIC nlohmann_json::nlohmann_json PRIVATE font_reader)
if(WIN32)
    target_sources(core PRIVATE
        src/windows/guard.cpp
        src/windows/https.cpp
        src/windows/session_file.cpp
        src/windows/write_file.cpp
    )
    target_link_libraries(core PUBLIC crypt32 winhttp)
else()
    target_sources(core PRIVATE
        src/linux/guard.cpp
        src/linux/https.cpp
        src/linux/line.cpp
        src/linux/picture.cpp
        src/linux/programs.cpp
        src/linux/session_file.cpp
        src/linux/write_file.cpp
    )
    target_include_directories(core SYSTEM PUBLIC ${CMAKE_BINARY_DIR}/pengvin)
    target_link_libraries(core PRIVATE vise::sdk_cpp)
endif()

set(LASTFM_API_KEY "$ENV{LASTFM_API_KEY}" CACHE STRING "From https://www.last.fm/api/account/create")
set(LASTFM_API_SECRET "$ENV{LASTFM_API_SECRET}" CACHE STRING "The key's shared secret")

add_library(lastfm MODULE
    src/game.cpp
    src/mod.cpp
    src/plugin.cpp
    src/world_radio.cpp
)
target_link_libraries(lastfm PRIVATE core vise::sdk_cpp)
target_compile_definitions(lastfm PRIVATE
    LASTFM_API_KEY="${LASTFM_API_KEY}"
    LASTFM_API_SECRET="${LASTFM_API_SECRET}"
    LASTFM_VERSION="${PROJECT_VERSION}"
)

# `cmake --install <build> --prefix <folder>` leaves there what goes in the game's folder, or in the mods' on Linux.
include(src/linux/scripts.cmake)
set(LINUX_SCRIPTS ${CMAKE_BINARY_DIR}/linux_scripts)
stage_linux_scripts(${CMAKE_SOURCE_DIR}/package ${LINUX_SCRIPTS})
if(WIN32)
    target_sources(lastfm PRIVATE src/windows/picture.cpp src/windows/platform.cpp)
    target_link_libraries(lastfm PRIVATE shell32)
    set_target_properties(lastfm PROPERTIES PREFIX "" SUFFIX ".asi")
    add_library(lastfm-lock MODULE src/windows/lock.cpp)
    set_target_properties(lastfm-lock PROPERTIES PREFIX "" SUFFIX ".asi")
    install(DIRECTORY package/ DESTINATION packages/lastfm)
    install(TARGETS lastfm LIBRARY DESTINATION packages/lastfm/plugins)
    install(TARGETS lastfm-lock LIBRARY DESTINATION plugins)
else()
    target_sources(lastfm PRIVATE src/linux/entry.cpp src/linux/platform.cpp)
    # VISE and other mods have functions of the same names, and each has to use its own.
    target_link_options(lastfm PRIVATE -Wl,-Bsymbolic -Wl,--no-undefined)
    configure_file(src/linux/mod.toml.in mod.toml @ONLY)
    install(FILES ${CMAKE_BINARY_DIR}/mod.toml DESTINATION lastfm)
    install(TARGETS lastfm LIBRARY DESTINATION lastfm)
    install(DIRECTORY ${LINUX_SCRIPTS}/ DESTINATION lastfm/scripts)
    install(DIRECTORY package/licenses src/linux/licenses DESTINATION lastfm)
    install(FILES LICENSE DESTINATION lastfm/licenses RENAME lastfm.txt)
    install(FILES package/assets/icon.png DESTINATION lastfm) # for the list of mods. The scripts have theirs
endif()

# ---- Tests ----

enable_testing()
add_executable(core_tests
    tests/account_test.cpp
    tests/catalog_test.cpp
    tests/cover_display_test.cpp
    tests/cover_test.cpp
    tests/font_library_test.cpp
    tests/gif_test.cpp
    tests/hud_letters_test.cpp
    tests/lastfm_api_test.cpp
    tests/listener_test.cpp
    tests/money_hud_test.cpp
    tests/photo_test.cpp
    tests/play_store_test.cpp
    tests/play_test.cpp
    tests/png_test.cpp
    tests/scrobbler_test.cpp
    tests/song_names_test.cpp
    tests/update_test.cpp
    tests/worker_test.cpp
)
target_link_libraries(core_tests PRIVATE core doctest::doctest_with_main)
target_compile_definitions(core_tests PRIVATE LASTFM_HUD_PICTURE="${CMAKE_SOURCE_DIR}/package/assets/hud.png")
add_test(NAME core COMMAND core_tests)
if(WIN32)
    target_sources(core_tests PRIVATE tests/lock_text_test.cpp)
else()
    target_sources(core_tests PRIVATE
        tests/linux/entry_test.cpp
        tests/linux/fake_pengvin.cpp
        tests/linux/files_test.cpp
        tests/linux/guard_test.cpp
        tests/linux/https_test.cpp
        tests/linux/line_test.cpp
        tests/linux/picture_test.cpp
        tests/linux/programs_test.cpp
    )
    target_link_libraries(core_tests PRIVATE vise::sdk_cpp)
    add_dependencies(core_tests lastfm)
    target_compile_definitions(core_tests PRIVATE LASTFM_LIBRARY="$<TARGET_FILE:lastfm>")
endif()

# VISE's fake game only runs on Windows, so the scripts of both systems are tested there.
if(WIN32)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    set(SCRIPT_TESTS Python3::Interpreter ${CMAKE_SOURCE_DIR}/tests/run_script_tests.py ${vise_SOURCE_DIR})
    add_test(NAME scripts COMMAND ${SCRIPT_TESTS})
    add_test(NAME linux_scripts COMMAND ${SCRIPT_TESTS} ${LINUX_SCRIPTS})
endif()
