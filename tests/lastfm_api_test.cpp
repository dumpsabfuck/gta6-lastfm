#include "lastfm_api.hpp"

#include <doctest/doctest.h>

using namespace lastfm;

namespace {

LastfmApi answering(std::optional<std::string> answer, std::string* form = nullptr)
{
    return {"KEY", "SECRET", [=](Verb, const std::string& sent) {
        if (form) {
            *form = sent;
        }
        return answer;
    }};
}

} // namespace

TEST_CASE("md5")
{
    CHECK(md5("abc") == "900150983cd24fb0d6963f7d28e17f72");
}

TEST_CASE("a request that changes something is signed")
{
    std::string form;
    const Session session{"player", "SESSION"};
    answering("{}", &form).post("track.scrobble", {{"track", "Título"}}, &session);
    CHECK(form == "api_key=KEY&api_sig=" + md5("api_keyKEYmethodtrack.scrobbleskSESSIONtrackTítuloSECRET") +
            "&method=track.scrobble&sk=SESSION&track=T%C3%ADtulo&format=json");
}

TEST_CASE("trouble that may go away is temporary")
{
    CHECK(answering(std::nullopt).get("artist.getInfo", {}).is_temporary());
    CHECK(answering("<html>").get("artist.getInfo", {}).is_temporary());
    CHECK(answering(R"({"error":29})").get("artist.getInfo", {}).is_temporary());
    CHECK_FALSE(answering(R"({"error":6})").get("artist.getInfo", {}).is_temporary());
    CHECK(answering(R"({"error":9})").get("artist.getInfo", {}).error == ApiError::invalid_session);
}
