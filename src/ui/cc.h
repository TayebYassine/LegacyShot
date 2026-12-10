/* Minimal common control pieces. Only what comctl32 4.00 has. */
#ifndef LS_CC_H
#define LS_CC_H

#include <windows.h>

/* Tab control */
#define LS_TCM_FIRST 0x1300
#define LS_TCM_INSERTITEMA (LS_TCM_FIRST + 7)
#define LS_TCM_GETCURSEL (LS_TCM_FIRST + 11)
#define LS_TCM_SETCURSEL (LS_TCM_FIRST + 12)
#define LS_TCIF_TEXT 0x0001

#define LS_TCN_FIRST (0U - 550U)
#define LS_TCN_SELCHANGE (LS_TCN_FIRST - 1)

typedef struct ls_tcitema {
    UINT mask;
    DWORD dwState;
    DWORD dwStateMask;
    char* pszText;
    int cchTextMax;
    int iImage;
    LPARAM lParam;
} LS_TCITEMA;

/* Hotkey control */
#define LS_HKM_SETHOTKEY (WM_USER + 1)
#define LS_HKM_GETHOTKEY (WM_USER + 2)
#define LS_HKM_SETRULES (WM_USER + 3)

#define LS_HOTKEYF_SHIFT 0x01
#define LS_HOTKEYF_CONTROL 0x02
#define LS_HOTKEYF_ALT 0x04

#define LS_HKCOMB_NONE 0x0001
#define LS_HKCOMB_S 0x0002
#define LS_HKCOMB_C 0x0004
#define LS_HKCOMB_A 0x0008
#define LS_HKCOMB_SC 0x0010
#define LS_HKCOMB_SA 0x0020
#define LS_HKCOMB_CA 0x0040
#define LS_HKCOMB_SCA 0x0080

/* Loads comctl32 and registers the standard control classes. */
void ls_init_common_controls(void);

#endif
