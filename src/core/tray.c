/* Tray icon code. Uses the Win95 shell version of NOTIFYICONDATA. */
#include "core/tray.h"

#include <string.h>

#define LS_TRAY_ID 1
#define LS_TIP_LEN 64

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

/* Shell version 2 struct, used only for balloon tips. */
struct ls_nid_v2 {
    DWORD cbSize;
    HWND hWnd;
    UINT uID;
    UINT uFlags;
    UINT uCallbackMessage;
    HICON hIcon;
    char szTip[LS_TIP_LEN];
    DWORD dwState;
    DWORD dwStateMask;
    char szInfo[256];
    UINT uTimeout;
    char szInfoTitle[64];
    DWORD dwInfoFlags;
};

static struct ls_nid_v1 g_nid;
static UINT g_msg_taskbar;
static int g_added;

static void tray_fill(HWND hwnd) {
    if (g_msg_taskbar == 0) {
        g_msg_taskbar = RegisterWindowMessageA("TaskbarCreated");
    }
    g_nid.cbSize = (DWORD)sizeof(g_nid);
    g_nid.hWnd = hwnd;
    g_nid.uID = LS_TRAY_ID;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = LS_WM_TRAY;
    g_nid.hIcon = LoadIconA(NULL, IDI_APPLICATION);
    lstrcpynA(g_nid.szTip, "LegacyShot", LS_TIP_LEN);
}

void tray_create(HWND hwnd) {
    tray_fill(hwnd);
    if (Shell_NotifyIconA(NIM_ADD, (NOTIFYICONDATAA*)&g_nid)) {
        g_added = 1;
    }
}

int tray_is_taskbar_message(UINT msg) {
    return g_msg_taskbar != 0 && msg == g_msg_taskbar;
}

void tray_balloon(HWND hwnd, const char* text) {
    struct ls_nid_v2 tip;

    if (!g_added) {
        return;
    }
    memset(&tip, 0, sizeof(tip));
    tip.cbSize = (DWORD)sizeof(tip);
    tip.hWnd = hwnd;
    tip.uID = LS_TRAY_ID;
    tip.uFlags = 0x10; /* NIF_INFO */
    lstrcpynA(tip.szInfo, text, (int)sizeof(tip.szInfo));
    lstrcpynA(tip.szInfoTitle, "LegacyShot", (int)sizeof(tip.szInfoTitle));
    tip.uTimeout = 5000;
    tip.dwInfoFlags = 0; /* NIIF_NONE */
    Shell_NotifyIconA(NIM_MODIFY, (NOTIFYICONDATAA*)&tip);
}

void tray_destroy(HWND hwnd) {
    if (!g_added) {
        return;
    }
    g_nid.hWnd = hwnd;
    Shell_NotifyIconA(NIM_DELETE, (NOTIFYICONDATAA*)&g_nid);
    g_added = 0;
}
