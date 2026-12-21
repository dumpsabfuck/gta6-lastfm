#include "files.hpp"

#include <windows.h>

#include <fstream>
#include <iterator>

namespace lastfm {

std::optional<std::string> read_file(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::nullopt;
    }
    return std::string(std::istreambuf_iterator<char>(file), {});
}

bool write_file(const std::filesystem::path& path, const std::string& data)
{
    std::filesystem::path part = path;
    part += L".part";

    std::ofstream file(part, std::ios::binary);
    file << data;
    file.close();
    return file && MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}

} // namespace lastfm
