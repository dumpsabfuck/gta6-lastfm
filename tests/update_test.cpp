#include "update.hpp"

#include <doctest/doctest.h>

using namespace lastfm;

namespace {

bool is_tag_newer(const std::string& tag, std::string_view version)
{
    return is_newer(R"({"tag_name": ")" + tag + "\"}", version);
}

} // namespace

TEST_CASE("versions are compared by number")
{
    CHECK(is_tag_newer("v1.3.2", "1.3.1"));
    CHECK(is_tag_newer("1.10.0", "1.9.0"));
    CHECK(is_tag_newer("v2.0.0", "1.9.9"));
    CHECK_FALSE(is_tag_newer("v1.3.1", "1.3.1"));
    CHECK_FALSE(is_tag_newer("v1.9.0", "1.10.0"));
    CHECK_FALSE(is_tag_newer("v1.9.9", "2.0.0"));
}

TEST_CASE("a tag that isn't a version is never newer")
{
    for (const char* tag : {"", "v", "latest", "v9", "v9.0", "v9.0.", "v9..0", "v9.0.0.0", "v9.0.0-beta", "vv9.0.0",
             "v-9.0.0", "v9.0.-1", " 9.0.0", "9.0.0 ", "v99999999999.0.0"}) {
        CAPTURE(tag);
        CHECK_FALSE(is_tag_newer(tag, "1.3.1"));
    }
}

TEST_CASE("an answer without a tag is no news")
{
    CHECK_FALSE(is_newer(std::nullopt, "1.3.1"));
    for (const char* answer : {"", "<html></html>", R"({"message": "API rate limit exceeded"})", "[]", "null", "9",
             R"("v9.0.0")", R"(["tag_name"])", R"({"tag_name": 9})", R"({"tag_name": null})",
             R"({"tag_name": ["v9.0.0"]})", R"({"tag_name": "v9.0.0")"}) {
        CAPTURE(answer);
        CHECK_FALSE(is_newer(answer, "1.3.1"));
    }
}
