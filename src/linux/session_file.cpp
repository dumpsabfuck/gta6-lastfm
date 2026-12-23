#include "session_file.hpp"

#include "files.hpp"

namespace lastfm {

std::optional<Session> load_session(const std::filesystem::path& file)
{
    const auto text = read_file(file);
    const std::size_t line_break = text ? text->find('\n') : std::string::npos;
    if (line_break == std::string::npos) {
        return std::nullopt;
    }
    return Session{text->substr(0, line_break), text->substr(line_break + 1)};
}

bool save_session(const std::filesystem::path& file, const Session& session)
{
    return write_file(file, session.user + "\n" + session.key);
}

} // namespace lastfm
