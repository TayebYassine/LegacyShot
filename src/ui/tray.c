/* Tray icon code. Uses the Win95 shell version of NOTIFYICONDATA. */
#include "ui/tray.h"

#include <string.h>

#include "platform/platform.h"
#include "resource.h"

#define LS_TRAY_ID 1
#define LS_TIP_LEN 64
#define LS_INFO_LEN 256
#define LS_TITLE_LEN 64

/* Shell version 3 tip text field. Windows 2000 and XP read 128 bytes here,
   not 64. With 64 the whole struct shifts and the shell sees an empty
   szInfo, which means "hide the balloon". */
#define LS_TIP3_LEN 128

/* The old SDKs in the Watcom tree have no balloon flags. */
#ifndef NIF_MESSAGE
#define NIF_MESSAGE 0x00000001
#endif
#ifndef NIF_ICON
#define NIF_ICON 0x00000002
#endif
#ifndef NIF_TIP
#define NIF_TIP 0x00000004
#endif
#ifndef NIF_INFO
#define NIF_INFO 0x00000010
#endif

/* Old shell struct (V1). Works on 95, NT4 and newer. */
struct ls_nid_v1 {
    DWORD cbSize;
    HWND hWnd;
    UINT uID;
    UINT uFlags;
    UINT uCallbackMessage;
    HICON hIcon;
    char szTip[LS_TIP_LEN];
};

/* Shell version 3 struct, used only for balloon tips. */
struct ls_nid_v3 {
    DWORD cbSize;
    HWND hWnd;
    UINT uID;
    UINT uFlags;
    UINT uCallbackMessage;
    HICON hIcon;
    char szTip[LS_TIP3_LEN];
    DWORD dwState;
    DWORD dwStateMask;
    char szInfo[LS_INFO_LEN];
    UINT uTimeout;
    char szInfoTitle[LS_TITLE_LEN];
    DWORD dwInfoFlags;
};

static struct ls_nid_v1 g_nid;
static UINT g_msg_taskbar;
static int g_added;
static HICON g_icon_normal;
/* Set when the icon is ours and must be destroyed. The shared system icon
   must never be destroyed. */
static int g_icon_owned;
/* File to select when the user clicks the balloon. */
static char g_target[400];

/* Load the 16x16 app icon from the exe resources. */
static HICON load_app_icon(void) {
    HICON icon;

    icon = (HICON)LoadImageA(GetModuleHandleA(NULL), MAKEINTRESOURCEA(IDI_APP),
                             IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    if (icon == NULL) {
        g_icon_owned = 0;
        return LoadIconA(NULL, IDI_APPLICATION);
    }
    g_icon_owned = 1;
    return icon;
}

/* Fill the icon data for the tray. */
static void tray_fill(HWND hwnd) {
    if (g_msg_taskbar == 0) {
        g_msg_taskbar = RegisterWindowMessageA("TaskbarCreated");
    }
    g_nid.cbSize = (DWORD)sizeof(g_nid);
    g_nid.hWnd = hwnd;
    g_nid.uID = LS_TRAY_ID;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = LS_WM_TRAY;
    if (g_icon_normal == NULL) {
        g_icon_normal = load_app_icon();
    }
    g_nid.hIcon = g_icon_normal;
    lstrcpynA(g_nid.szTip, "LegacyShot", LS_TIP_LEN);
}

/* Change the tooltip for the recording state. The icon stays the same. */
void tray_set_recording(HWND hwnd, int on) {
    if (g_icon_normal == NULL) {
        g_icon_normal = load_app_icon();
    }
    g_nid.hIcon = g_icon_normal;
    lstrcpynA(g_nid.szTip, on ? "LegacyShot - recording" : "LegacyShot",
              LS_TIP_LEN);
    if (g_added) {
        Shell_NotifyIconA(NIM_MODIFY, (NOTIFYICONDATAA*)&g_nid);
    }
    (void)hwnd;
}

/* Add the tray icon. */
void tray_create(HWND hwnd) {
    tray_fill(hwnd);
    if (Shell_NotifyIconA(NIM_ADD, (NOTIFYICONDATAA*)&g_nid)) {
        g_added = 1;
    }
}

/* Return 1 for the TaskbarCreated message. */
int tray_is_taskbar_message(UINT msg) {
    return g_msg_taskbar != 0 && msg == g_msg_taskbar;
}

/* Show a balloon tip. target is the file that a click must select, or NULL.
   Systems without balloon tips ignore it. */
void tray_balloon(HWND hwnd, const char* text, const char* target) {
    struct ls_nid_v3 tip;

    if (!g_added || !platform_has_balloon()) {
        return;
    }
    if (target != NULL) {
        lstrcpynA(g_target, target, (int)sizeof(g_target));
    } else {
        g_target[0] = 0;
    }
    memset(&tip, 0, sizeof(tip));
    tip.cbSize = (DWORD)sizeof(tip);
    tip.hWnd = hwnd;
    tip.uID = LS_TRAY_ID;
    /* The icon and the tip fields must match the added icon. Some shells
       drop the balloon when they do not. */
    tip.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP | NIF_INFO;
    tip.uCallbackMessage = LS_WM_TRAY;
    tip.hIcon = g_icon_normal;
    lstrcpynA(tip.szTip, "LegacyShot", LS_TIP3_LEN);
    lstrcpynA(tip.szInfo, text, LS_INFO_LEN);
    lstrcpynA(tip.szInfoTitle, "LegacyShot", LS_TITLE_LEN);
    tip.uTimeout = 10000;
    tip.dwInfoFlags = 1; /* NIIF_INFO */
    Shell_NotifyIconA(NIM_MODIFY, (NOTIFYICONDATAA*)&tip);
}

/* The file of the last balloon, or an empty string. */
const char* tray_balloon_target(void) {
    return g_target;
}

/* Remove the tray icon. */
void tray_destroy(HWND hwnd) {
    if (!g_added) {
        return;
    }
    g_nid.hWnd = hwnd;
    Shell_NotifyIconA(NIM_DELETE, (NOTIFYICONDATAA*)&g_nid);
    g_added = 0;
    if (g_icon_normal != NULL) {
        if (g_icon_owned) {
            DestroyIcon(g_icon_normal);
        }
        g_icon_normal = NULL;
        g_icon_owned = 0;
    }
    g_nid.hIcon = NULL;
    g_target[0] = 0;
}
