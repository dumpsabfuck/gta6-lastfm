#include "song_names.hpp"

#include <algorithm>
#include <string_view>

namespace lastfm {

namespace {

constexpr std::string_view kFeaturing[] = {" FT. ", " FT ", " FEAT. ", " FEAT ", " FEATURING ", " W/ "};
constexpr std::string_view kComma = ", ";
constexpr std::string_view kAnd = " & ";

std::string to_upper(std::string text)
{
    std::ranges::transform(text, text.begin(), [](char letter) {
        return letter >= 'a' && letter <= 'z' ? static_cast<char>(letter - 'a' + 'A') : letter;
    });
    return text;
}

struct Separator {
    std::size_t position = std::string::npos;
    std::size_t length = 0;
};

Separator first_featuring(const std::string& credit)
{
    const std::string upper = to_upper(credit);
    Separator first;
    for (const std::string_view word : kFeaturing) {
        if (const std::size_t position = upper.find(word); position < first.position) {
            first = {position, word.size()};
        }
    }
    return first;
}

Separator first_separator(const std::string& credit)
{
    Separator first = first_featuring(credit);
    for (const std::string_view word : {kComma, kAnd}) {
        if (const std::size_t position = credit.find(word); position < first.position) {
            first = {position, word.size()};
        }
    }
    return first;
}

std::vector<std::string> split_names(std::string credit)
{
    std::vector<std::string> names;
    while (!credit.empty()) {
        const Separator separator = first_separator(credit);
        if (separator.position > 0) {
            names.push_back(credit.substr(0, separator.position));
        }
        if (separator.position == std::string::npos) {
            break;
        }
        credit.erase(0, separator.position + separator.length);
    }
    return names;
}

// The way titles write them: "B", "B & C", "B, C & D".
std::string join_names(const std::vector<std::string>& names)
{
    std::string joined;
    for (std::size_t i = 0; i < names.size(); ++i) {
        const bool is_last = i + 1 == names.size();
        joined += i == 0 ? "" : is_last ? " & " : ", ";
        joined += names[i];
    }
    return joined;
}

void add_new(std::vector<std::string>& list, const std::string& text)
{
    if (!std::ranges::contains(list, text)) {
        list.push_back(text);
    }
}

} // namespace

std::vector<std::string> possible_artists(const std::string& credit)
{
    const std::string leads = credit.substr(0, first_featuring(credit).position);
    const std::string before_comma = leads.substr(0, leads.find(kComma));

    std::vector<std::string> artists;
    add_new(artists, leads);
    add_new(artists, before_comma);
    add_new(artists, before_comma.substr(0, before_comma.find(kAnd)));
    return artists;
}

std::vector<std::string> possible_titles(const Song& song, const std::string& lead_artist)
{
    std::vector<std::string> titles{song.title};
    std::string guests = song.artist.substr(lead_artist.size());
    if (guests.empty()) {
        return titles;
    }

    guests.erase(0, first_separator(guests).length);
    // As written too, because a comma may be part of a name: "TYLER, THE CREATOR".
    for (const std::string& names : {join_names(split_names(guests)), guests}) {
        add_new(titles, song.title + " (feat. " + names + ")");
        add_new(titles, song.title + " (with " + names + ")");
    }
    return titles;
}

std::string with_straight_apostrophes(std::string text)
{
    constexpr std::string_view kCurly = "\xE2\x80\x99";
    for (std::size_t at = 0; (at = text.find(kCurly, at)) != std::string::npos; ++at) {
        text.replace(at, kCurly.size(), "'");
    }
    return text;
}

} // namespace lastfm
