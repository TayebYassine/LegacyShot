/* Common app constants. */
#ifndef LS_APP_H
#define LS_APP_H

#include <windows.h>

#define LS_CLASS_NAME "LegacyShotMain"

/* Private message: another instance asks us to exit. */
#define LS_WM_SHUTDOWN (WM_APP + 2)

/* Menu command ids. */
#define LS_CMD_QUIT 100
#define LS_CMD_CAPTURE_REGION 101
#define LS_CMD_CAPTURE_WINDOW 102
#define LS_CMD_CAPTURE_SCREEN 103
#define LS_CMD_REPEAT 104
#define LS_CMD_RECORD 110
#define LS_CMD_PAUSE 111
#define LS_CMD_RESUME 112
#define LS_CMD_STOP 113
#define LS_CMD_PREFS 120
#define LS_CMD_VIEWER 140
#define LS_CMD_PLAYER 141
#define LS_CMD_ABOUT 130

#endif
