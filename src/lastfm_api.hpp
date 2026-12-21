#pragma once

#include <nlohmann/json.hpp>

#include <functional>
#include <map>
#include <optional>
#include <string>

namespace lastfm {

using Params = std::map<std::string, std::string>; // sorted by name, the order the signature needs

struct Session {
    std::string user;
    std::string key;
};

// Codes from https://www.last.fm/api/errorcodes. The negative ones are ours.
enum class ApiError {
    none = 0,
    authentication_failed = 4,
    invalid_parameters = 6,
    operation_failed = 8,
    invalid_session = 9,
    service_offline = 11,
    not_authorized_yet = 14,
    temporarily_unavailable = 16,
    rate_limited = 29,
    no_answer = -1,
    bad_answer = -2,
};

struct Response {
    nlohmann::json body;
    ApiError error = ApiError::none;

    // The same request may work later.
    bool is_temporary() const;
};

// Sends the form to Last.fm and returns the body, or nothing when there was no answer.
enum class Verb { get, post };
using Transport = std::function<std::optional<std::string>(Verb verb, const std::string& form)>;

class LastfmApi {
public:
    LastfmApi(std::string key, std::string secret, Transport transport);

    // Asks for public data. Last.fm only answers these with GET.
    Response get(const std::string& method, Params params) const;

    // Signs in, or changes something on the player's account.
    Response post(const std::string& method, Params params, const Session* session = nullptr) const;

    // The page where the player approves the mod.
    std::string authorization_url(const std::string& token) const;

private:
    Response send(Verb verb, const Params& params) const;

    std::string key_;
    std::string secret_;
    Transport transport_;
};

std::string md5(const std::string& text);

} // namespace lastfm
