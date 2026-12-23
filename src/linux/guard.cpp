#include "guard.hpp"

#include "host.hpp"

namespace lastfm {

namespace {

struct Call {
    void (*body)(void* context);
    void* context;
};

} // namespace

// Only outside of VISE's own calls: see `call_every_frame`. PengVIn does it without asking the system for anything, so
// it is cheap enough for every frame, and it covers the game's functions too.
bool run_guarded(void (*body)(void* context), void* context) noexcept
{
    const auto run = [](uintptr_t arg) {
        const auto* call = reinterpret_cast<const Call*>(arg);
        call->body(call->context);
    };
    const Call call{body, context};
    uint32_t signal = 0;
    uintptr_t address = 0;
    return pengvin.memory_ext.run_guarded(
        pengvin.memory_ext.ctx, run, reinterpret_cast<uintptr_t>(&call), &signal, &address);
}

} // namespace lastfm
