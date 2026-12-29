#include "https.hpp"

#include <windows.h>

#include <winhttp.h>

#include <algorithm>
#include <format>
#include <memory>
#include <string_view>

namespace lastfm {

namespace {

constexpr int kTimeout = 15'000; // milliseconds. Signing in and out waits for the request that is going
constexpr std::wstring_view kFormHeaders = L"Content-Type: application/x-www-form-urlencoded";

struct CloseHandle {
    void operator()(HINTERNET handle) const { WinHttpCloseHandle(handle); }
};
using Handle = std::unique_ptr<void, CloseHandle>;

// With `most`, reads no more than that of the answer. Without it, a long one is no answer.
std::optional<Download> send(const wchar_t* verb, const std::string& host, const std::string& path,
    std::wstring_view headers, const std::string& body, std::optional<std::size_t> most = std::nullopt)
{
    const std::wstring wide_host(host.begin(), host.end());
    const std::wstring wide_path(path.begin(), path.end());
    const auto size = static_cast<DWORD>(body.size());

    const Handle session(WinHttpOpen(L"gta6-lastfm", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0));
    WinHttpSetTimeouts(session.get(), kTimeout, kTimeout, kTimeout, kTimeout);
    const Handle server(WinHttpConnect(session.get(), wide_host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
    const Handle request(WinHttpOpenRequest(server.get(), verb, wide_path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    if (most) {
        DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
        WinHttpSetOption(request.get(), WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof policy);
    }
    const bool answered = WinHttpSendRequest(request.get(), headers.data(), static_cast<DWORD>(headers.size()),
                              const_cast<char*>(body.data()), size, size, 0) &&
        WinHttpReceiveResponse(request.get(), nullptr);
    if (!answered) {
        return std::nullopt;
    }

    DWORD status = 0;
    DWORD status_size = sizeof status;
    WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size, WINHTTP_NO_HEADER_INDEX);

    Download answer{static_cast<int>(status), {}};
    char buffer[8192];
    while (answer.body.size() < most.value_or(SIZE_MAX)) {
        const std::size_t wanted = std::min(sizeof buffer, most.value_or(SIZE_MAX) - answer.body.size());
        DWORD read = 0;
        if (!WinHttpReadData(request.get(), buffer, static_cast<DWORD>(wanted), &read)) {
            return std::nullopt;
        }
        if (read == 0) {
            break;
        }
        answer.body.append(buffer, read);
        if (!most && answer.body.size() > kLongestAnswer) {
            return std::nullopt;
        }
    }
    return answer;
}

std::optional<std::string> body_of(std::optional<Download> answer)
{
    return answer ? std::optional(std::move(answer->body)) : std::nullopt;
}

} // namespace

std::optional<std::string> send_https(Verb verb, const std::string& form)
{
    const std::string host = "ws.audioscrobbler.com";
    return body_of(verb == Verb::post ? send(L"POST", host, "/2.0/", kFormHeaders, form)
                                      : send(L"GET", host, "/2.0/?" + form, kFormHeaders, ""));
}

std::optional<std::string> get_https(const std::string& host, const std::string& path)
{
    return body_of(send(L"GET", host, path, {}, ""));
}

std::optional<Download> download(const std::string& host, const std::string& path, std::size_t most)
{
    return send(L"GET", host, path, std::format(L"Range: bytes=0-{}", most - 1), "", most);
}

} // namespace lastfm
