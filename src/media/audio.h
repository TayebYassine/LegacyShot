/* Sound capture with waveIn. It takes the system sound or a microphone. */
#ifndef LS_AUDIO_H
#define LS_AUDIO_H

#include <windows.h>

#include <mmsystem.h>

/* Start capture. Return 1 on success. */
int audio_start(void);

/* Stop capture and free the memory. */
void audio_stop(void);

/* Return 1 while the device is open. */
int audio_on(void);

/* The format in use. Only valid when audio_on() is 1. */
const WAVEFORMATEX* audio_format(void);

/* Count the bytes that wait to be taken. */
int audio_pending(void);

/* Copy up to len bytes to dst. Return the number taken. */
int audio_read(void* dst, int len);

/* Drop the sound that waits. */
void audio_flush(void);

#endif
