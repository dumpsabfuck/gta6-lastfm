#include "cover.hpp"

#include "crop.hpp"
#include "files.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <system_error>
#include <utility>
#include <vector>

namespace lastfm {

namespace {

namespace fs = std::filesystem;

constexpr uint32_t kSide = 300; // what we ask for and show: song_view.luau draws it in some 320 pixels at most, in 4K
constexpr double kRadius = kSide * 20 / 260.0; // 20 units of song_view.luau, where the cover has 260
constexpr size_t kMostFiles = 300; // some 45 MB

Image read_cover(const std::string& file)
{
    const Image image = read_png({file.begin(), file.end()}, kSide);
    return image.pixels.empty() ? Image{} : cut_rounded(image, kSide, kRadius);
}

// A ".part" is what a crash left of one.
bool is_cover(const fs::path& path)
{
    const fs::path name = path.extension() == ".part" ? path.stem() : path.filename();
    const std::u8string hash = name.stem().u8string(); // `string` throws at letters that Windows can't write in it
    return name.extension() == ".png" && is_image_hash({hash.begin(), hash.end()});
}

void remove_oldest(const fs::path& folder)
{
    std::vector<std::pair<fs::file_time_type, fs::path>> covers;
    for (const fs::directory_entry& entry : fs::directory_iterator(folder)) {
        if (is_cover(entry.path())) {
            const fs::file_time_type last_use = entry.last_write_time();
            // One from the future, of when the clock was wrong, would push out every new one.
            const bool is_wrong = last_use > fs::file_time_type::clock::now();
            covers.emplace_back(is_wrong ? fs::file_time_type::min() : last_use, entry.path());
        }
    }
    std::ranges::sort(covers, {}, [](const auto& cover) { return cover.first; });
    for (size_t i = 0; i + kMostFiles < covers.size(); ++i) {
        std::error_code ignored; // it goes another time
        fs::remove(covers[i].second, ignored);
    }
}

} // namespace

CoverStore::CoverStore(fs::path folder, GetPublic get) : folder_(std::move(folder)), get_(std::move(get)) {}

std::optional<Cover> CoverStore::find(const std::string& hash)
{
    if (auto cover = read(hash)) { // without waiting for the download of another
        return cover;
    }
    const std::lock_guard lock(mutex_);
    if (auto cover = read(hash)) { // it came while this waited
        return cover;
    }
    if (missing_.contains(hash)) {
        return Cover{};
    }

    const auto file = get_(kImageHost, image_path("300x300", hash, "png"), kLongestAnswer);
    if (is_temporary(file)) {
        return std::nullopt;
    }
    Cover cover{hash, read_cover(file->body)};
    if (cover.is_empty()) {
        missing_.insert(hash);
    } else {
        keep(hash, file->body);
    }
    return cover;
}

fs::path CoverStore::path_of(const std::string& hash) const
{
    return folder_ / (hash + ".png");
}

std::optional<Cover> CoverStore::read(const std::string& hash) const
{
    const auto file = read_file(path_of(hash));
    Cover cover{hash, file ? read_cover(*file) : Image{}};
    if (cover.is_empty()) {
        return std::nullopt;
    }
    std::error_code ignored;
    fs::last_write_time(path_of(hash), fs::file_time_type::clock::now(), ignored); // the time of its last use
    return cover;
}

void CoverStore::keep(const std::string& hash, const std::string& file) const
{
    try {
        fs::create_directories(folder_);
        write_file(path_of(hash), file);
        remove_oldest(folder_);
    } catch (const std::system_error&) { // the cover shows anyway
    }
}

CoverFinder::CoverFinder(fs::path folder, GetPublic get)
    : Finder([store = std::make_shared<CoverStore>(std::move(folder), std::move(get))](
                 const std::string& hash) { return store->find(hash); })
{
}

} // namespace lastfm
