/* App state. */
#include "core/state.h"

static struct ls_state g_state;

/* Clear the state. */
void state_init(void) {
    g_state.recording = 0;
    g_state.paused = 0;
}

/* Return the one state block. */
struct ls_state* state_get(void) {
    return &g_state;
}
