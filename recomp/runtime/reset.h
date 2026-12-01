// The game resetting the board by itself: what EXIT on the operator (Test) menu does. A cabinet then powers
// on again from the BIOS, which isn't recompiled, so here the program starts again instead (hw.cpp).
// (Not in hw.h, so that adding it didn't make the small-machine builds rebuild the game code.)
#pragma once

extern "C" {

// Set by the front end when there is a window: saves the settings and the save memory and starts a fresh copy
// of the program, exactly as the menu's System > Restart game does. Not set headless.
extern void (*g_reset_hook)(void);

// The game asked for a reset; `how` says in which way, for the log. With a window: g_reset_hook. Headless:
// prints "[reset]" and ends the run with exit code 0 (the save memory is written on the way out).
[[noreturn]] void hw_board_reset(const char* how);

}
