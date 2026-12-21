#include "play_store.hpp"

#include "files.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <ctime>
#include <utility>

namespace lastfm {

namespace {

using nlohmann::json;

constexpr int64_t kKeepFor = 13 * 24 * 60 * 60; // Last.fm refuses plays older than two weeks

auto is_same(const Play& play)
{
    return [&play](const Play& other) { return other.started == play.started && other.song == play.song; };
}

} // namespace

PlayStore::PlayStore(std::filesystem::path file) : file_(std::move(file))
{
    const auto text = read_file(file_);
    if (!text) {
        return;
    }

    const json saved = json::parse(*text, nullptr, false);
    if (saved.is_discarded()) {
        return;
    }

    owner_ = saved.at("owner");
    const int64_t oldest = std::time(nullptr) - kKeepFor;
    for (const json& play : saved.at("plays")) {
        if (play.at("started") < oldest) {
            continue;
        }
        plays_.push_back({
            .song = {play.at("artist"), play.at("title")},
            .started = play.at("started"),
            .listened = play.at("listened"),
            .length = play.at("length"),
            .ended = true, // the game that was playing it has closed
        });
    }
}

void PlayStore::add(const Play& play)
{
    const std::lock_guard lock(mutex_);
    if (forgotten_.contains({play.started, play.song})) {
        return;
    }

    const auto known = std::ranges::find_if(plays_, is_same(play));
    if (known == plays_.end()) {
        plays_.push_back(play);
    } else {
        *known = play;
    }
    changed_ = true;
}

void PlayStore::forget(const Play& play)
{
    const std::lock_guard lock(mutex_);
    forgotten_.insert({play.started, play.song});
    std::erase_if(plays_, is_same(play));
    changed_ = true;
}

void PlayStore::set_owner(const std::string& user)
{
    const std::lock_guard lock(mutex_);
    if (owner_ == user) {
        return;
    }

    if (!owner_.empty()) {
        plays_.clear();
    }
    owner_ = user;
    changed_ = true;
}

std::vector<Play> PlayStore::plays() const
{
    const std::lock_guard lock(mutex_);
    return plays_;
}

void PlayStore::save()
{
    const std::lock_guard writing(file_mutex_);
    json saved;
    {
        const std::lock_guard lock(mutex_);
        if (!std::exchange(changed_, false)) {
            return;
        }

        saved = {{"owner", owner_}, {"plays", json::array()}};
        for (const Play& play : plays_) {
            saved["plays"].push_back({
                {"artist", play.song.artist},
                {"title", play.song.title},
                {"started", play.started},
                {"listened", play.listened},
                {"length", play.length},
            });
        }
    }

    if (!write_file(file_, saved.dump(1, '\t', false, json::error_handler_t::replace))) {
        const std::lock_guard lock(mutex_);
        changed_ = true;
    }
}

} // namespace lastfm
