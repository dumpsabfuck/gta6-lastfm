#include "session_file.hpp"

#include "files.hpp"

#include <windows.h>

#include <dpapi.h>

namespace lastfm {

namespace {

using Convert = bool(DATA_BLOB& in, DATA_BLOB& out);

bool encrypt(DATA_BLOB& in, DATA_BLOB& out)
{
    return CryptProtectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out);
}

bool decrypt(DATA_BLOB& in, DATA_BLOB& out)
{
    return CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &out);
}

std::optional<std::string> convert(std::string data, Convert& function)
{
    DATA_BLOB in{static_cast<DWORD>(data.size()), reinterpret_cast<BYTE*>(data.data())};
    DATA_BLOB out{};
    if (!function(in, out)) {
        return std::nullopt;
    }

    std::string converted(reinterpret_cast<char*>(out.pbData), out.cbData);
    LocalFree(out.pbData);
    return converted;
}

} // namespace

std::optional<Session> load_session(const std::filesystem::path& file)
{
    const auto encrypted = read_file(file);
    const auto text = encrypted ? convert(*encrypted, decrypt) : std::nullopt;
    if (!text) {
        return std::nullopt;
    }

    const std::size_t line_break = text->find('\n');
    return Session{text->substr(0, line_break), text->substr(line_break + 1)};
}

bool save_session(const std::filesystem::path& file, const Session& session)
{
    const auto encrypted = convert(session.user + "\n" + session.key, encrypt);
    return encrypted && write_file(file, *encrypted);
}

} // namespace lastfm
