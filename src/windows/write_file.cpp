#include "files.hpp"

#include <windows.h>

#include <fstream>

namespace lastfm {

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
