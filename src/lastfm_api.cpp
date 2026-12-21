#include "lastfm_api.hpp"

#include <windows.h>

#include <bcrypt.h>

#include <algorithm>
#include <array>
#include <format>
#include <utility>

namespace lastfm {

namespace {

using nlohmann::json;

std::string escape(const std::string& text)
{
    constexpr std::string_view kPlain = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.~";
    std::string escaped;
    for (const char letter : text) {
        if (kPlain.contains(letter)) {
            escaped += letter;
        } else {
            escaped += std::format("%{:02X}", static_cast<unsigned char>(letter));
        }
    }
    return escaped;
}

std::string encode_form(const Params& params)
{
    std::string form;
    for (const auto& [name, value] : params) {
        form += (form.empty() ? "" : "&") + escape(name) + "=" + escape(value);
    }
    return form;
}

} // namespace

bool Response::is_temporary() const
{
    constexpr std::array kTemporary = {
        ApiError::no_answer,       ApiError::bad_answer,
        ApiError::operation_failed, ApiError::service_offline,
        ApiError::temporarily_unavailable, ApiError::rate_limited,
    };
    return std::ranges::contains(kTemporary, error);
}

LastfmApi::LastfmApi(std::string key, std::string secret, Transport transport)
    : key_(std::move(key)), secret_(std::move(secret)), transport_(std::move(transport))
{
}

Response LastfmApi::get(const std::string& method, Params params) const
{
    params["method"] = method;
    params["api_key"] = key_;
    return send(Verb::get, params);
}

Response LastfmApi::post(const std::string& method, Params params, const Session* session) const
{
    params["method"] = method;
    params["api_key"] = key_;
    if (session) {
        params["sk"] = session->key;
    }

    std::string signature;
    for (const auto& [name, value] : params) {
        signature += name + value;
    }
    params["api_sig"] = md5(signature + secret_);
    return send(Verb::post, params);
}

std::string LastfmApi::authorization_url(const std::string& token) const
{
    return "https://www.last.fm/api/auth/?" + encode_form({{"api_key", key_}, {"token", token}});
}

Response LastfmApi::send(Verb verb, const Params& params) const
{
    const auto answer = transport_(verb, encode_form(params) + "&format=json");
    if (!answer) {
        return {.error = ApiError::no_answer};
    }

    json body = json::parse(*answer, nullptr, false);
    if (!body.is_object()) {
        return {.error = ApiError::bad_answer};
    }

    const auto error = static_cast<ApiError>(body.value("error", 0));
    return {std::move(body), error};
}

std::string md5(const std::string& text)
{
    std::array<unsigned char, 16> hash{};
    BCryptHash(BCRYPT_MD5_ALG_HANDLE, nullptr, 0, reinterpret_cast<PUCHAR>(const_cast<char*>(text.data())),
        static_cast<ULONG>(text.size()), hash.data(), static_cast<ULONG>(hash.size()));

    std::string hex;
    for (const unsigned char byte : hash) {
        hex += std::format("{:02x}", byte);
    }
    return hex;
}

} // namespace lastfm
