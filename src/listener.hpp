#pragma once

#include "play.hpp"

#include <cstdint>
#include <list>
#include <vector>

namespace lastfm {

// What the radio is playing right now. An empty title is silence: no radio, a talk show or an advert.
struct Sample {
    Song song;
    double position = -1; // seconds into the file, -1 when the game doesn't say
    double length = 0;    // of the file, 0 when unknown
};

// Turns samples of the radio into plays, counting only the seconds the player heard.
class Listener {
public:
    // Returns the plays that changed. `elapsed` is the time since the last sample, `now` is Unix time.
    std::vector<Play> update(double elapsed, int64_t now, const Sample& sample);

    // Ends every play and starts from scratch.
    std::vector<Play> finish();

    // The song playing now, or null in silence.
    const Play* current() const { return current_ ? &current_->play : nullptr; }

private:
    struct Entry {
        Play play;
        double file_length = 0;
        double position = -1;
        double away = 0;        // seconds since the player last heard it
        double unconfirmed = 0; // seconds counted while the game was hiding the position
    };

    Entry* find(const Sample& sample);
    bool is_over(const Entry& entry, const Sample& next) const;
    static void count(Entry& entry, double elapsed, const Sample& sample);

    std::list<Entry> entries_; // a list, so `current_` stays valid when others are erased
    Entry* current_ = nullptr;
};

} // namespace lastfm
