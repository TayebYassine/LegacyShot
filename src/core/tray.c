/* Tray icon code. Uses the Win95 shell version of NOTIFYICONDATA. */
#include "core/tray.h"

#include <string.h>

#include "platform/platform.h"
#include "resource.h"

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
static HICON g_icon_normal;
static HICON g_icon_rec;

/* Load the 16x16 app icon from the exe resources. */
static HICON load_app_icon(void) {
    HICON icon;

    icon = (HICON)LoadImageA(GetModuleHandleA(NULL), MAKEINTRESOURCEA(IDI_APP),
                             IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    if (icon == NULL) {
        icon = LoadIconA(NULL, IDI_APPLICATION);
    }
    return icon;
}

/* Make a small red icon for the recording state. */
static HICON make_rec_icon(void) {
    HDC dc;
    HBITMAP color;
    HBITMAP mask;
    HBRUSH brush;
    HGDIOBJ old;
    ICONINFO ii;
    HICON icon;
    RECT r;

    dc = CreateCompatibleDC(NULL);
    if (dc == NULL) {
        return NULL;
    }
    color = CreateCompatibleBitmap(dc, 16, 16);
    mask = CreateBitmap(16, 16, 1, 1, NULL);
    if (color == NULL || mask == NULL) {
        DeleteObject(color);
        DeleteObject(mask);
        DeleteDC(dc);
        return NULL;
    }
    old = SelectObject(dc, color);
    r.left = 0;
    r.top = 0;
    r.right = 16;
    r.bottom = 16;
    brush = CreateSolidBrush(RGB(200, 0, 0));
    FillRect(dc, &r, brush);
    DeleteObject(brush);
    brush = CreateSolidBrush(RGB(0, 0, 0));
    FrameRect(dc, &r, brush);
    DeleteObject(brush);
    SelectObject(dc, old);
    DeleteDC(dc);

    ii.fIcon = 1;
    ii.xHotspot = 0;
    ii.yHotspot = 0;
    ii.hbmMask = mask;
    ii.hbmColor = color;
    icon = CreateIconIndirect(&ii);
    DeleteObject(color);
    DeleteObject(mask);
    return icon;
}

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

/* Change the tray icon and tooltip for the recording state. */
void tray_set_recording(HWND hwnd, int on) {
    HICON icon;

    if (on) {
        if (g_icon_rec == NULL) {
            g_icon_rec = make_rec_icon();
        }
        if (g_icon_rec != NULL) {
            icon = g_icon_rec;
            lstrcpynA(g_nid.szTip, "LegacyShot - recording", LS_TIP_LEN);
        } else {
            icon = g_nid.hIcon;
        }
    } else {
        if (g_icon_normal == NULL) {
            g_icon_normal = load_app_icon();
        }
        icon = g_icon_normal;
        lstrcpynA(g_nid.szTip, "LegacyShot", LS_TIP_LEN);
    }
    g_nid.hIcon = icon;
    if (g_added) {
        Shell_NotifyIconA(NIM_MODIFY, (NOTIFYICONDATAA*)&g_nid);
    }
    (void)hwnd;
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

    if (!g_added || !platform_has_balloon()) {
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
    if (g_icon_rec != NULL) {
        DestroyIcon(g_icon_rec);
        g_icon_rec = NULL;
    }
    if (g_icon_normal != NULL) {
        DestroyIcon(g_icon_normal);
        g_icon_normal = NULL;
    }
    g_nid.hIcon = NULL;
}
