#pragma once

#include <type_traits>

namespace lastfm {

// Runs `body`, which reads the game's memory or calls the game, and returns false when it touched memory that isn't
// there. It is left where it was, without cleaning up, so nothing in it may need to.
bool run_guarded(void (*body)(void* context), void* context) noexcept;

template <typename Body>
bool guarded(Body&& body) noexcept
{
    return run_guarded([](void* context) { (*static_cast<std::remove_reference_t<Body>*>(context))(); }, &body);
}

} // namespace lastfm
