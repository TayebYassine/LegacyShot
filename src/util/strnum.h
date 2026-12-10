/* Small number helpers for the dialog fields. */
#ifndef LS_STRNUM_H
#define LS_STRNUM_H

/* Parse an int. Use the fallback when the text is empty or bad. */
int str_to_int(const char* text, int fallback);

/* Write an int into buf. */
void int_to_str(int value, char* buf, int size);

#endif
