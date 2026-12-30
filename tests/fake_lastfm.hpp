#pragma once

#include "lastfm_api.hpp"

#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

// Answers like Last.fm does, and keeps what it was asked.
class FakeLastfm {
public:
    struct Track {
        std::string artist;
        std::string title;
        int listeners = 1;
        int plays = 0;
        int seconds = 200;
        nlohmann::json album = nullptr; // left out when null
    };

    std::map<std::string, int> artists;                              // listeners, by name in upper case
    std::map<std::pair<std::string, std::string>, Track> tracks;     // by the artist and title asked for
    std::map<std::string, lastfm::ApiError> errors;                  // by method
    std::string broken_artist;                                       // always answered with an error
    std::string nonsense_method;                                     // answered with an empty object
    std::string ignored_code = "0";
    nlohmann::json images = nlohmann::json::array({{{"#text",        // of the player
        "https://lastfm-img.freetls.fastly.net/i/u/34s/0123456789abcdef0123456789abcdef.png"}}});
    bool is_offline = false;
    std::vector<lastfm::Params> requests;

    lastfm::LastfmApi api()
    {
        return {"KEY", "SECRET", [this](lastfm::Verb verb, const std::string& form) { return answer(verb, form); }};
    }

    std::vector<lastfm::Params> sent(const std::string& method) const
    {
        const std::lock_guard lock(mutex_);
        std::vector<lastfm::Params> matching;
        std::ranges::copy_if(requests, std::back_inserter(matching),
            [&](const lastfm::Params& request) { return request.at("method") == method; });
        return matching;
    }

private:
    using json = nlohmann::json;

    mutable std::mutex mutex_; // the photo is asked for on a thread of its own

    static std::string decode(const std::string& text)
    {
        std::string decoded;
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '%') {
                decoded += static_cast<char>(std::stoi(text.substr(i + 1, 2), nullptr, 16));
                i += 2;
            } else {
                decoded += text[i];
            }
        }
        return decoded;
    }

    static lastfm::Params parse(const std::string& form)
    {
        lastfm::Params params;
        for (std::size_t start = 0; start < form.size();) {
            const std::size_t end = std::min(form.find('&', start), form.size());
            const std::size_t equals = form.find('=', start);
            params[decode(form.substr(start, equals - start))] = decode(form.substr(equals + 1, end - equals - 1));
            start = end + 1;
        }
        return params;
    }

    static std::string error(lastfm::ApiError code)
    {
        return json{{"error", static_cast<int>(code)}, {"message", "no"}}.dump();
    }

    std::optional<std::string> answer(lastfm::Verb, const std::string& form)
    {
        const lastfm::Params params = parse(form);
        const std::string method = params.at("method");
        const std::lock_guard lock(mutex_);
        requests.push_back(params);
        if (is_offline) {
            return std::nullopt;
        }
        if (errors.contains(method)) {
            return error(errors[method]);
        }
        if (method == nonsense_method) {
            return "{}";
        }
        if (params.contains("artist") && params.at("artist") == broken_artist) {
            return error(lastfm::ApiError::temporarily_unavailable);
        }

        if (method == "artist.getInfo") {
            const auto artist = artists.find(params.at("artist"));
            return artist == artists.end()
                ? error(lastfm::ApiError::invalid_parameters)
                : json{{"artist", {{"stats", {{"listeners", std::to_string(artist->second)}}}}}}.dump();
        }
        if (method == "track.getInfo") {
            const auto track = tracks.find({params.at("artist"), params.at("track")});
            return track == tracks.end() ? error(lastfm::ApiError::invalid_parameters) : describe(track->second);
        }
        if (method == "track.scrobble") {
            return json{{"scrobbles", {{"scrobble", {{"ignoredMessage", {{"code", ignored_code}}}}}}}}.dump();
        }
        if (method == "user.getInfo") {
            return json{{"user", {{"name", params.at("user")}, {"image", images}}}}.dump();
        }
        if (method == "auth.getToken") {
            return json{{"token", "TOKEN"}}.dump();
        }
        if (method == "auth.getSession") {
            return json{{"session", {{"name", "player"}, {"key", "SESSION"}}}}.dump();
        }
        return "{}";
    }

    static std::string describe(const Track& track)
    {
        json answer{{"track", {
            {"name", track.title},
            {"artist", {{"name", track.artist}}},
            {"duration", std::to_string(track.seconds * 1000)},
            {"listeners", std::to_string(track.listeners)},
            {"userplaycount", std::to_string(track.plays)},
        }}};
        if (!track.album.is_null()) {
            answer["track"]["album"] = track.album;
        }
        return answer.dump();
    }
};
