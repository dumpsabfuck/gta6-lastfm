#include "guard.hpp"

#include <windows.h>

namespace lastfm {

bool run_guarded(void (*body)(void* context), void* context) noexcept
{
    __try {
        body(context);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

} // namespace lastfm
