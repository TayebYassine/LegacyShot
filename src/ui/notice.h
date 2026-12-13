/* Delay notice window. */
#ifndef LS_NOTICE_H
#define LS_NOTICE_H

/* Show a borderless window in the middle of the screen. It has no title
   bar and a soft transparency where the system allows it. */
void notice_show(const char* text);

/* Change the text of the window while it is open. */
void notice_set_text(const char* text);

/* Close the window again. */
void notice_hide(void);

#endif
