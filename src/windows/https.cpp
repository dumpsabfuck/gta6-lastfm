#include "https.hpp"

#include <windows.h>

#include <winhttp.h>

#include <iterator>
#include <memory>

namespace lastfm {

namespace {

constexpr int kTimeout = 15'000; // milliseconds. Signing in and out waits for the request that is going
constexpr wchar_t kHeaders[] = L"Content-Type: application/x-www-form-urlencoded";

struct CloseHandle {
    void operator()(HINTERNET handle) const { WinHttpCloseHandle(handle); }
};
using Handle = std::unique_ptr<void, CloseHandle>;

} // namespace

std::optional<std::string> send_https(Verb verb, const std::string& form)
{
    const bool is_post = verb == Verb::post;
    const std::wstring path = L"/2.0/" + (is_post ? L"" : L"?" + std::wstring(form.begin(), form.end()));
    const std::string body = is_post ? form : "";
    const auto size = static_cast<DWORD>(body.size());

    const Handle session(WinHttpOpen(L"gta6-lastfm", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0));
    WinHttpSetTimeouts(session.get(), kTimeout, kTimeout, kTimeout, kTimeout);
    const Handle server(WinHttpConnect(session.get(), L"ws.audioscrobbler.com", INTERNET_DEFAULT_HTTPS_PORT, 0));
    const Handle request(WinHttpOpenRequest(server.get(), is_post ? L"POST" : L"GET", path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    const bool answered = WinHttpSendRequest(request.get(), kHeaders, static_cast<DWORD>(std::size(kHeaders) - 1),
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

} // namespace lastfm
