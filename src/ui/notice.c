/* Delay notice: a small dark window that says when the shot happens. */
#include "ui/notice.h"

#include <windows.h>

#define NT_CLASS "LegacyShotNotice"
#define NT_W 400
#define NT_H 90

/* These are missing from the Win95 headers. */
#define LS_EX_LAYERED 0x00080000L
#define LS_LWA_ALPHA 0x00000002L

typedef BOOL(WINAPI* set_alpha_fn)(HWND, COLORREF, BYTE, DWORD);

static HWND g_wnd;
static HFONT g_font;
static char g_text[128];

/* Draw the notice text. */
static void paint(HDC hdc, int w, int h) {
    RECT rc;
    HGDIOBJ old;
    HBRUSH back;

    back = (HBRUSH)GetStockObject(BLACK_BRUSH);
    rc.left = 0;
    rc.top = 0;
    rc.right = w;
    rc.bottom = h;
    FillRect(hdc, &rc, back);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    old = SelectObject(hdc, g_font);
    DrawTextA(hdc, g_text, -1, &rc,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(hdc, old);
}

/* Window procedure of the notice window. */
static LRESULT CALLBACK notice_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                    LPARAM lparam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            RECT rc;

            BeginPaint(hwnd, &ps);
            GetClientRect(hwnd, &rc);
            paint(ps.hdc, (int)rc.right, (int)rc.bottom);
            EndPaint(hwnd, &ps);
            return 0;
        }
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* Try to make the window transparent. */
static void add_transparency(HWND hwnd) {
    HMODULE user;
    set_alpha_fn set_alpha;

    user = GetModuleHandleA("user32.dll");
    if (user == NULL) {
        return;
    }
    set_alpha =
        (set_alpha_fn)(void*)GetProcAddress(user, "SetLayeredWindowAttributes");
    if (set_alpha == NULL) {
        return;
    }
    SetWindowLongA(hwnd, GWL_EXSTYLE,
                   GetWindowLongA(hwnd, GWL_EXSTYLE) | LS_EX_LAYERED);
    set_alpha(hwnd, 0, (BYTE)235, LS_LWA_ALPHA);
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

/* Show the notice in the middle of the screen. */
void notice_show(const char* text) {
    HINSTANCE hinst;
    WNDCLASSA wc;
    int x;
    int y;

    notice_hide();
    hinst = GetModuleHandleA(NULL);
    wc.style = 0;
    wc.lpfnWndProc = notice_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = NULL;
    wc.hCursor = NULL;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = NT_CLASS;
    RegisterClassA(&wc);

    if (g_font == NULL) {
        g_font = CreateFontA(-20, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS,
                             "MS Shell Dlg");
    }
    lstrcpynA(g_text, text, (int)sizeof(g_text));

    x = (GetSystemMetrics(SM_CXSCREEN) - NT_W) / 2;
    y = (GetSystemMetrics(SM_CYSCREEN) - NT_H) / 2;
    g_wnd =
        CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, NT_CLASS, "",
                        WS_POPUP, x, y, NT_W, NT_H, NULL, NULL, hinst, NULL);
    if (g_wnd == NULL) {
        return;
    }
    ShowWindow(g_wnd, SW_SHOWNORMAL);
    UpdateWindow(g_wnd);
    add_transparency(g_wnd);
}

/* Change the text and draw the window again. */
void notice_set_text(const char* text) {
    lstrcpynA(g_text, text, (int)sizeof(g_text));
    if (g_wnd != NULL) {
        InvalidateRect(g_wnd, NULL, TRUE);
        UpdateWindow(g_wnd);
    }
}

/* Close the notice window. The font stays, because a capture makes a new
   notice each time and a new font each time is a visible flicker on slow
   machines. */
void notice_hide(void) {
    if (g_wnd != NULL) {
        DestroyWindow(g_wnd);
        g_wnd = NULL;
    }
}
