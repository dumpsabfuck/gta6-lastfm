#pragma once

#include <algorithm>
#include <chrono>
#include <functional>
#include <future>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>

namespace lastfm {

// Looks for one thing at a time on a thread of its own, so that nothing waits for it. A `Found` that `is_empty()` means
// that there is none.
template <typename Found>
class Finder {
public:
    // Nothing when there was no answer, and asking later may work. Doesn't throw.
    using Search = std::function<std::optional<Found>(const std::string& key)>;

    explicit Finder(Search search) : search_(std::move(search)) {}

    // What there is for `key`, or null while there is nothing to show. An empty key looks for nothing.
    std::shared_ptr<const Found> step(double clock, const std::string& key)
    {
        if (key != key_) {
            key_ = key;
            answer_ = {}; // one that is still coming is for the other key
            found_.reset();
            is_over_ = key.empty();
            next_try_ = clock;
            delay_ = kFirstDelay;
        }

        if (answer_.valid()) {
            if (answer_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
                return nullptr;
            }
            if (auto found = answer_.get()) {
                is_over_ = true;
                if (!found->is_empty()) {
                    found_ = std::make_shared<const Found>(std::move(*found));
                }
            } else {
                next_try_ = clock + delay_;
                delay_ = std::min(delay_ * kDelayGrowth, kLongestDelay);
            }
        } else if (!is_over_ && clock >= next_try_) {
            start();
        }
        return found_;
    }

private:
    static constexpr double kFirstDelay = 60;
    static constexpr double kDelayGrowth = 4;
    static constexpr double kLongestDelay = 15 * 60;

    // Not with std::async, whose future would wait for the answer when it is let go.
    void start()
    {
        std::packaged_task<std::optional<Found>()> task([search = search_, key = key_] { return search(key); });
        answer_ = task.get_future();
        std::thread(std::move(task)).detach();
    }

    Search search_;
    std::string key_;
    std::future<std::optional<Found>> answer_;
    std::shared_ptr<const Found> found_;
    bool is_over_ = true; // there is nothing else to ask about `key_`
    double next_try_ = 0;
    double delay_ = 0;
};

} // namespace lastfm
