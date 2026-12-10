/* App state used by the menu. */
#ifndef LS_STATE_H
#define LS_STATE_H

struct ls_state {
    int recording;
    int paused;
};

void state_init(void);
struct ls_state* state_get(void);

#endif
