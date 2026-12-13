/* Modal window picker. Built from plain controls, no resource file. */
#include "ui/window_picker.h"

#include <windows.h>

#define LS_PICK_CLASS "LegacyShotPick"
#define LS_ID_COMBO 200
#define LS_ID_OK 201
#define LS_ID_CANCEL 202

/* Client size. A long list of windows must not push the buttons out. */
#define LS_PICK_W 340
#define LS_PICK_H 168

static HWND g_dlg;
static HWND g_combo;
static HWND g_ok;
static HWND g_chosen;
static int g_done;

/* Add one window to the list. */
static BOOL CALLBACK add_window(HWND hwnd, LPARAM lp) {
    char title[200];
    DWORD pid;
    LONG style;
    int index;

    if (!IsWindowVisible(hwnd)) {
        return TRUE;
    }
    if (GetWindow(hwnd, GW_OWNER) != NULL) {
        return TRUE;
    }
    style = (LONG)GetWindowLongA(hwnd, GWL_EXSTYLE);
    if ((style & WS_EX_TOOLWINDOW) != 0) {
        return TRUE;
    }
    pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == GetCurrentProcessId()) {
        return TRUE;
    }
    if (GetWindowTextA(hwnd, title, (int)sizeof(title)) <= 0) {
        return TRUE;
    }
    index = (int)SendMessageA((HWND)lp, CB_ADDSTRING, 0, (LPARAM)title);
    if (index >= 0) {
        SendMessageA((HWND)lp, CB_SETITEMDATA, (WPARAM)index, (LPARAM)hwnd);
    }
    return TRUE;
}

/* Close the dialog with an answer. */
static void finish(void) {
    int index;

    index = (int)SendMessageA(g_combo, CB_GETCURSEL, 0, 0);
    if (index >= 0) {
        g_chosen =
            (HWND)SendMessageA(g_combo, CB_GETITEMDATA, (WPARAM)index, 0);
    }
    g_done = 1;
    DestroyWindow(g_dlg);
}

/* Window procedure of the picker dialog. */
static LRESULT CALLBACK pick_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                  LPARAM lparam) {
    switch (msg) {
        case WM_COMMAND:
            if (LOWORD(wparam) == LS_ID_OK) {
                finish();
            } else if (LOWORD(wparam) == LS_ID_CANCEL) {
                g_done = 0;
                DestroyWindow(hwnd);
            } else if (LOWORD(wparam) == LS_ID_COMBO &&
                       HIWORD(wparam) == CBN_SELCHANGE) {
                EnableWindow(g_ok, TRUE);
            }
            return 0;
        case WM_CLOSE:
            g_done = 0;
            DestroyWindow(hwnd);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* Register the picker window class. */
static int register_pick_class(HINSTANCE hinst) {
    WNDCLASSA wc;

    wc.style = 0;
    wc.lpfnWndProc = pick_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = LS_PICK_CLASS;
    if (RegisterClassA(&wc)) {
        return 1;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

/* Create one child control of the picker. */
static HWND make_child(HWND parent, const char* cls, const char* text,
                       DWORD style, int x, int y, int w, int h, int id) {
    HFONT font;
    HWND child;

    child = CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y,
                            w, h, parent, (HMENU)(UINT_PTR)id, NULL, NULL);
    font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    if (child != NULL && font != NULL) {
        SendMessageA(child, WM_SETFONT, (WPARAM)font, 0);
    }
    return child;
}

/* Put the dialog in the middle of the screen. The main window stays hidden
   in the tray, so its position is no help here. */
static void center_on_screen(HWND dlg, int w, int h) {
    int x;
    int y;

    x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    SetWindowPos(dlg, HWND_TOP, x, y, w, h, SWP_NOACTIVATE);
}

/* Show the picker and return the chosen window. */
int pick_window(HWND owner, HWND* out) {
    HINSTANCE hinst;
    MSG msg;
    RECT rc;
    int w;
    int h;

    hinst = GetModuleHandleA(NULL);
    if (!register_pick_class(hinst)) {
        return 0;
    }

    /* The window size comes from the client size. A fixed window size cut
       the buttons in half. */
    rc.left = 0;
    rc.top = 0;
    rc.right = LS_PICK_W;
    rc.bottom = LS_PICK_H;
    AdjustWindowRectEx(&rc, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE,
                       WS_EX_DLGMODALFRAME | WS_EX_TOPMOST);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;

    g_done = 0;
    g_chosen = NULL;
    g_dlg =
        CreateWindowExA(WS_EX_DLGMODALFRAME | WS_EX_TOPMOST, LS_PICK_CLASS,
                        "Capture window", WS_POPUP | WS_CAPTION | WS_SYSMENU, 0,
                        0, w, h, owner, NULL, hinst, NULL);
    if (g_dlg == NULL) {
        return 0;
    }

    make_child(g_dlg, "STATIC", "Select a window:", SS_LEFT, 12, 12, 300, 18,
               0);
    g_combo = make_child(g_dlg, "COMBOBOX", "",
                         CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 12, 34,
                         LS_PICK_W - 28, 200, LS_ID_COMBO);
    g_ok = make_child(g_dlg, "BUTTON", "OK", BS_DEFPUSHBUTTON | WS_TABSTOP,
                      LS_PICK_W - 160, LS_PICK_H - 38, 70, 26, LS_ID_OK);
    make_child(g_dlg, "BUTTON", "Cancel", BS_PUSHBUTTON | WS_TABSTOP,
               LS_PICK_W - 84, LS_PICK_H - 38, 68, 26, LS_ID_CANCEL);

    if (g_combo == NULL || g_ok == NULL) {
        DestroyWindow(g_dlg);
        return 0;
    }
    EnableWindow(g_ok, FALSE);
    EnumWindows(add_window, (LPARAM)g_combo);
    if (SendMessageA(g_combo, CB_GETCOUNT, 0, 0) <= 0) {
        DestroyWindow(g_dlg);
        MessageBoxA(owner, "There are no windows to capture a screenshot.",
                    "LegacyShot", MB_OK | MB_ICONWARNING);
        return 0;
    }
    SendMessageA(g_combo, CB_SETCURSEL, 0, 0);
    EnableWindow(g_ok, TRUE);

    center_on_screen(g_dlg, w, h);
    if (owner != NULL) {
        EnableWindow(owner, FALSE);
    }
    ShowWindow(g_dlg, SW_SHOWNORMAL);
    SetForegroundWindow(g_dlg);
    SetFocus(g_combo);

    while (IsWindow(g_dlg)) {
        if (GetMessageA(&msg, NULL, 0, 0) <= 0) {
            if (msg.message == WM_QUIT) {
                PostQuitMessage((int)msg.wParam);
            }
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    if (owner != NULL) {
        EnableWindow(owner, TRUE);
        SetActiveWindow(owner);
    }
    if (g_done && g_chosen != NULL) {
        *out = g_chosen;
        return 1;
    }
    return 0;
}
