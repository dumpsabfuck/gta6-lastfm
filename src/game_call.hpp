#pragma once

// The game is a Windows program, and its functions take their arguments the way Windows does, on Linux too.
#ifdef _WIN32
#define GAME_CALL
#else
#define GAME_CALL __attribute__((ms_abi))
#endif
