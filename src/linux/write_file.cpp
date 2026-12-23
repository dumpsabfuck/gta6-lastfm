#include "files.hpp"

#include "file_descriptor.hpp"

#include <fcntl.h>

#include <cerrno>
#include <cstdio>

namespace lastfm {

namespace {

bool write_all(int file, const std::string& data)
{
    for (std::size_t written = 0; written < data.size();) {
        const ssize_t count = write(file, data.data() + written, data.size() - written);
        if (count > 0) {
            written += static_cast<std::size_t>(count);
        } else if (count == 0 || errno != EINTR) {
            return false;
        }
    }
    return true;
}

} // namespace

// Only the player may read it, from the moment it exists.
bool write_file(const std::filesystem::path& path, const std::string& data)
{
    std::filesystem::path part = path;
    part += ".part";
    unlink(part.c_str()); // one left by a crash

    {
        const FileDescriptor file(open(part.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600));
        if (!file) {
            return false;
        }
        if (!write_all(file.get(), data) || fsync(file.get()) != 0) {
            unlink(part.c_str());
            return false;
        }
    }
    if (std::rename(part.c_str(), path.c_str()) != 0) {
        unlink(part.c_str());
        return false;
    }

    const FileDescriptor folder(open(path.parent_path().c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    if (folder) {
        fsync(folder.get()); // or a power cut could bring the old file back
    }
    return true;
}

} // namespace lastfm
