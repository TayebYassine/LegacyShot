/* Start with Windows. Uses the Run key. */
#ifndef LS_AUTOSTART_H
#define LS_AUTOSTART_H

/* Return 1 if our Run entry exists. */
int autostart_is_enabled(void);

/* Add or remove the Run entry. Return 1 on success. */
int autostart_enable(void);
int autostart_disable(void);

#endif
