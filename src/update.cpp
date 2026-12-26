#include "update.hpp"

#include "https.hpp"

#include <nlohmann/json.hpp>

#include <array>
#include <charconv>

namespace lastfm {

namespace {

using nlohmann::json;
using Version = std::array<unsigned, 3>;

// Only takes X.Y.Z, with or without a "v" before it.
std::optional<Version> parse_version(std::string_view text)
{
    if (text.starts_with('v')) {
        text.remove_prefix(1);
    }

    Version version{};
    const char* next = text.data();
    const char* const end = next + text.size();
    for (std::size_t i = 0; i < version.size(); ++i) {
        if (i > 0 && (next == end || *next++ != '.')) {
            return std::nullopt;
        }
        const auto [after, problem] = std::from_chars(next, end, version[i]);
        if (problem != std::errc()) {
            return std::nullopt;
        }
        next = after;
    }
    return next == end ? std::optional(version) : std::nullopt;
}

} // namespace

bool is_newer(const std::optional<std::string>& answer, std::string_view version)
{
    const json release = json::parse(answer.value_or(""), nullptr, false);
    const auto tag = release.find("tag_name"); // the end when it isn't an object
    if (tag == release.end() || !tag->is_string()) { // GitHub limits how much each address may ask
        return false;
    }
    return parse_version(tag->get<std::string>()) > parse_version(version); // no version is older than any
}

bool check_for_update(std::string_view version)
{
    return is_newer(get_https("api.github.com", "/repos/dumpsabfuck/gta6-lastfm/releases/latest"), version);
}

} // namespace lastfm
