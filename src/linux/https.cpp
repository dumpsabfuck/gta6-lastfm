#include "https.hpp"

#include "programs.hpp"

#include <chrono>
#include <format>
#include <sstream>

namespace lastfm {

namespace {

const std::string kUrl = "https://ws.audioscrobbler.com/2.0/";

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

// `request` is in the format of curl's settings, and wins over the ones above.
std::optional<std::string> run_curl(const std::string& request, std::size_t limit = kLongestAnswer,
    std::chrono::seconds patience = kPatience)
{
    const auto curl = start_program(kCurl, request);
    const auto answer = curl ? read_output(*curl, limit, patience) : std::nullopt;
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

std::optional<Download> download(const std::string& host, const std::string& path, std::size_t most)
{
    // After the file, curl writes a line with the status and with what went wrong. Nothing waits for a download, so a slow
    // connection has five minutes.
    constexpr std::size_t kLongestLine = 64;
    constexpr std::chrono::seconds kDownloadPatience(305);
    auto answer = run_curl(std::format("url = \"https://{}{}\"\nrange = \"0-{}\"\nmax-filesize = \"{}\"\n"
                                       "max-time = \"300\"\nwrite-out = \"\\n%{{http_code}} %{{exitcode}}\"\n",
                               host, path, most - 1, most),
        most + kLongestLine, kDownloadPatience);
    const std::size_t end = answer ? answer->rfind('\n') : std::string::npos;
    if (end == std::string::npos) {
        return std::nullopt;
    }

    constexpr int kTooLong = 63; // the server ignored the range, and would do it again
    int status = 0;
    int problem = -1; // when the line isn't there
    std::istringstream(answer->substr(end + 1)) >> status >> problem;
    if (problem != 0 && problem != kTooLong) {
        return std::nullopt;
    }
    answer->resize(end);
    return Download{status, std::move(*answer)};
}

} // namespace lastfm
