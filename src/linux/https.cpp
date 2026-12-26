#include "https.hpp"

#include "programs.hpp"

#include <chrono>

namespace lastfm {

namespace {

const std::string kUrl = "https://ws.audioscrobbler.com/2.0/";
constexpr std::size_t kLongestAnswer = 1024 * 1024;

// 15 seconds to connect and as many for the rest. Signing in and out waits for the request that is going.
constexpr const char* kCurl[] = {
    "curl",
    "-q", // without the player's own settings
    "--silent",
    "--proto", "=https",
    "--connect-timeout", "15",
    "--max-time", "30",
    "--max-filesize", "1048576",
    "--user-agent", "gta6-lastfm",
    "--config", "-",
};
constexpr std::chrono::seconds kPatience(35); // for a curl that doesn't keep to its own

// `request` is in the format of curl's settings.
std::optional<std::string> run_curl(const std::string& request)
{
    const auto curl = start_program(kCurl, request);
    const auto answer = curl ? read_output(*curl, kLongestAnswer, kPatience) : std::nullopt;
    return answer && !answer->empty() ? answer : std::nullopt; // curl says nothing when it can't connect
}

} // namespace

// The form has the player's key, so it goes in curl's input. It is already escaped, and can't close the quotes.
std::optional<std::string> send_https(Verb verb, const std::string& form)
{
    return run_curl(verb == Verb::post
        ? "url = \"" + kUrl + "\"\ndata-raw = \"" + form + "\"\n"
        : "url = \"" + kUrl + "?" + form + "\"\n");
}

std::optional<std::string> get_https(const std::string& host, const std::string& path)
{
    return run_curl("url = \"https://" + host + path + "\"\n");
}

} // namespace lastfm
