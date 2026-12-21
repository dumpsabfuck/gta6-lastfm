#include "listener.hpp"

#include <algorithm>

namespace lastfm {

namespace {

constexpr double kLongestStep = 2; // a loading screen is not listening
constexpr double kForgetAfter = 10 * 60;
constexpr double kPositionSlack = 5;
constexpr double kClockSlack = 0.2;

// Some stations are a single file hours long, whose length says nothing about the song.
bool is_show(double file_length)
{
    return file_length > 15 * 60;
}

} // namespace

std::vector<Play> Listener::update(double elapsed, int64_t now, const Sample& sample)
{
    elapsed = std::clamp(elapsed, 0.0, kLongestStep);
    const bool silent = sample.song.title.empty();
    Entry* heard = silent ? nullptr : find(sample);

    std::vector<Play> changed;
    if (current_ && current_ != heard) {
        changed.push_back(current_->play);
    }

    for (auto entry = entries_.begin(); entry != entries_.end();) {
        if (&*entry == heard) {
            ++entry;
            continue;
        }
        entry->away += elapsed;
        if (entry->away > kForgetAfter || (!silent && !heard && is_over(*entry, sample))) {
            entry->play.ended = true;
            changed.push_back(entry->play);
            entry = entries_.erase(entry);
        } else {
            ++entry;
        }
    }

    if (silent) {
        current_ = nullptr;
        return changed;
    }

    if (!heard) {
        const Play play{.song = sample.song, .started = now};
        heard = &entries_.emplace_back(Entry{.play = play, .file_length = sample.length});
    }
    count(*heard, elapsed, sample);
    current_ = heard;

    Play confirmed = heard->play;
    confirmed.listened -= heard->unconfirmed;
    changed.push_back(confirmed);
    return changed;
}

std::vector<Play> Listener::finish()
{
    std::vector<Play> plays;
    for (Entry& entry : entries_) {
        entry.play.ended = true;
        plays.push_back(entry.play);
    }

    entries_.clear();
    current_ = nullptr;
    return plays;
}

// The radio goes on without the player, so the same song further ahead is still the same play.
Listener::Entry* Listener::find(const Sample& sample)
{
    const auto found = std::ranges::find_if(entries_, [&](const Entry& entry) {
        const bool can_compare = sample.position >= 0 && entry.position >= 0;
        return entry.play.song == sample.song && (!can_compare || sample.position >= entry.position - kPositionSlack);
    });
    return found == entries_.end() ? nullptr : &*found;
}

// `next` is a play of its own, and it ends the ones it proves to be over.
bool Listener::is_over(const Entry& entry, const Sample& next) const
{
    const bool started_again = entry.play.song == next.song;
    const bool next_in_show = &entry == current_ && is_show(next.length) && entry.file_length == next.length;
    return started_again || next_in_show;
}

// Goes by the song's own clock, so a paused song doesn't count. The game hides the position while the phone is open:
// until it is back, time counts on trust, and is then put right.
void Listener::count(Entry& entry, double elapsed, const Sample& sample)
{
    if (entry.position >= 0 && sample.position >= 0) {
        const bool came_back = entry.away > 0; // the clock also ran without the player, so it says nothing of `elapsed`
        const double moved = std::max(0.0, sample.position - entry.position);
        const double most = entry.unconfirmed + (came_back ? 0 : elapsed + kClockSlack);
        entry.play.listened += std::min(moved, most) - entry.unconfirmed + (came_back ? elapsed : 0);
        entry.unconfirmed = 0;
    } else {
        entry.play.listened += elapsed;
        if (entry.position >= 0) {
            entry.unconfirmed += elapsed;
        }
    }

    entry.away = 0;
    if (sample.position >= 0) {
        entry.position = sample.position;
    }
    if (entry.play.length == 0 && !is_show(sample.length)) {
        entry.play.length = sample.length;
    }
}

} // namespace lastfm
