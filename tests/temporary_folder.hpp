#pragma once

#include <filesystem>
#include <string>

// An empty folder that goes away with the test.
class TemporaryFolder {
public:
    TemporaryFolder() : path(std::filesystem::temp_directory_path() / ("gta6-lastfm-" + std::to_string(++count_)))
    {
        std::filesystem::remove_all(path);
        std::filesystem::create_directories(path);
    }
    ~TemporaryFolder() { std::filesystem::remove_all(path); }
    TemporaryFolder(const TemporaryFolder&) = delete;

    const std::filesystem::path path;

private:
    static inline int count_ = 0;
};
