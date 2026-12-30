#pragma once

#include "finder.hpp"
#include "image_server.hpp"
#include "png.hpp"

#include <filesystem>
#include <mutex>
#include <optional>
#include <set>
#include <string>

namespace lastfm {

// The cover of an album, with its corners round. Without pixels when there is none.
struct Cover {
    std::string hash;
    Image image;

    bool is_empty() const { return image.pixels.empty(); }
};

// The covers on disk, so that each one is only downloaded once. The ones used the longest ago make room for the new.
class CoverStore {
public:
    CoverStore(std::filesystem::path folder, GetPublic get);

    // From the disk, or from Last.fm. Nothing when there was no answer, and asking later may work.
    std::optional<Cover> find(const std::string& hash);

private:
    std::filesystem::path path_of(const std::string& hash) const;
    std::optional<Cover> read(const std::string& hash) const;
    void keep(const std::string& hash, const std::string& file) const;

    // Held while downloading: whoever comes back to a song finds the cover that was still on its way.
    std::mutex mutex_;
    std::filesystem::path folder_;
    GetPublic get_;
    std::set<std::string> missing_; // Last.fm has no picture for these
};

// Looks for the cover of the song that is playing, by its hash.
class CoverFinder : public Finder<Cover> {
public:
    CoverFinder(std::filesystem::path folder, GetPublic get);
};

} // namespace lastfm
