/* Single instance guard. */
#ifndef LS_SINGLE_H
#define LS_SINGLE_H

#include <windows.h>

/* Take the named mutex. Return 1 if another instance already holds it. */
int single_check_other(void);

/* Ask the user, and stop the other instance if the answer is yes.
   Return 1 to continue starting, 0 to exit. */
int single_reclaim(void);

#endif
