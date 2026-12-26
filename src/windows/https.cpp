#include "https.hpp"

#include <windows.h>

#include <winhttp.h>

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

std::optional<std::string> send(const wchar_t* verb, const std::string& host, const std::string& path,
    std::wstring_view headers, const std::string& body)
{
    const std::wstring wide_host(host.begin(), host.end());
    const std::wstring wide_path(path.begin(), path.end());
    const auto size = static_cast<DWORD>(body.size());

    const Handle session(WinHttpOpen(L"gta6-lastfm", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0));
    WinHttpSetTimeouts(session.get(), kTimeout, kTimeout, kTimeout, kTimeout);
    const Handle server(WinHttpConnect(session.get(), wide_host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
    const Handle request(WinHttpOpenRequest(server.get(), verb, wide_path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    const bool answered = WinHttpSendRequest(request.get(), headers.data(), static_cast<DWORD>(headers.size()),
                              const_cast<char*>(body.data()), size, size, 0) &&
        WinHttpReceiveResponse(request.get(), nullptr);
    if (!answered) {
        return std::nullopt;
    }

    std::string answer;
    char buffer[8192];
    DWORD read = 0;
    do {
        if (!WinHttpReadData(request.get(), buffer, sizeof buffer, &read)) {
            return std::nullopt;
        }
        answer.append(buffer, read);
    } while (read > 0);
    return answer;
}

} // namespace

std::optional<std::string> send_https(Verb verb, const std::string& form)
{
    const std::string host = "ws.audioscrobbler.com";
    return verb == Verb::post ? send(L"POST", host, "/2.0/", kFormHeaders, form)
                              : send(L"GET", host, "/2.0/?" + form, kFormHeaders, "");
}

std::optional<std::string> get_https(const std::string& host, const std::string& path)
{
    return send(L"GET", host, path, {}, "");
}

} // namespace lastfm
