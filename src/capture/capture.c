/* Screenshot capture. */
#include "capture/capture.h"

#include <windows.h>

#include "app/app.h"
#include "capture/cursor.h"
#include "platform/platform.h"
#include "ui/window_picker.h"

#ifndef SM_XVIRTUALSCREEN
#define SM_XVIRTUALSCREEN 76
#define SM_YVIRTUALSCREEN 77
#define SM_CXVIRTUALSCREEN 78
#define SM_CYVIRTUALSCREEN 79
#endif

#define LS_OVERLAY_CLASS "LegacyShotOverlay"
#define LS_MIN_SIZE 2

/* What the last capture took, for the repeat command. */
#define LS_LAST_NONE 0
#define LS_LAST_SCREEN 1
#define LS_LAST_REGION 2
#define LS_LAST_WINDOW 3

static HWND g_overlay;
static int g_include_cursor;
static const struct ls_image* g_shot;
static int g_last_kind;
static RECT g_last_rect;
static HWND g_last_window;
static int g_dragging;
static int g_have_sel;
static POINT g_start;
static POINT g_end;
static RECT g_sel;

/* Fill the rectangle of the whole screen, or of the virtual screen. */
static void screen_rect(RECT* r) {
    if (platform_has_virtual_screen()) {
        r->left = GetSystemMetrics(SM_XVIRTUALSCREEN);
        r->top = GetSystemMetrics(SM_YVIRTUALSCREEN);
        r->right = r->left + GetSystemMetrics(SM_CXVIRTUALSCREEN);
        r->bottom = r->top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
    } else {
        r->left = 0;
        r->top = 0;
        r->right = GetSystemMetrics(SM_CXSCREEN);
        r->bottom = GetSystemMetrics(SM_CYSCREEN);
    }
}

/* Set if the mouse cursor is drawn into the images. */
void capture_set_include_cursor(int on) {
    g_include_cursor = on;
}

/* Copy the whole screen into a new image. */
static int grab_screen(struct ls_image* img) {
    RECT r;
    int layered;
    int ok;

    screen_rect(&r);
    layered = platform_has_captureblt();
    ok = image_capture(img, r.left, r.top, r.right - r.left, r.bottom - r.top,
                       layered);
    if (ok && g_include_cursor) {
        cursor_draw(img, r.left, r.top);
    }
    return ok;
}

/* Copy the whole screen and remember it as the last capture. */
int capture_full_screen(struct ls_image* img) {
    if (!grab_screen(img)) {
        return 0;
    }
    g_last_kind = LS_LAST_SCREEN;
    return 1;
}

/* Overlay: frozen screenshot plus a focus rectangle. */
static void sel_rect(RECT* out) {
    out->left = g_start.x < g_end.x ? g_start.x : g_end.x;
    out->top = g_start.y < g_end.y ? g_start.y : g_end.y;
    out->right = g_start.x < g_end.x ? g_end.x : g_start.x;
    out->bottom = g_start.y < g_end.y ? g_end.y : g_start.y;
}

/* Window procedure of the region selection overlay. */
static LRESULT CALLBACK overlay_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                     LPARAM lparam) {
    HDC dc;
    PAINTSTRUCT ps;
    RECT r;

    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            dc = BeginPaint(hwnd, &ps);
            if (g_shot != NULL) {
                BitBlt(dc, 0, 0, g_shot->width, g_shot->height, g_shot->dc, 0,
                       0, SRCCOPY);
            }
            EndPaint(hwnd, &ps);
            return 0;
        case WM_SETCURSOR:
            SetCursor(LoadCursorA(NULL, IDC_CROSS));
            return TRUE;
        case WM_LBUTTONDOWN:
            g_dragging = 1;
            g_start.x = (short)LOWORD(lparam);
            g_start.y = (short)HIWORD(lparam);
            g_end = g_start;
            SetCapture(hwnd);
            return 0;
        case WM_MOUSEMOVE:
            if (!g_dragging) {
                return 0;
            }
            dc = GetDC(hwnd);
            sel_rect(&r);
            DrawFocusRect(dc, &r);
            g_end.x = (short)LOWORD(lparam);
            g_end.y = (short)HIWORD(lparam);
            sel_rect(&r);
            DrawFocusRect(dc, &r);
            ReleaseDC(hwnd, dc);
            return 0;
        case WM_LBUTTONUP:
            if (!g_dragging) {
                return 0;
            }
            g_dragging = 0;
            ReleaseCapture();
            g_end.x = (short)LOWORD(lparam);
            g_end.y = (short)HIWORD(lparam);
            sel_rect(&r);
            if (r.right - r.left >= LS_MIN_SIZE &&
                r.bottom - r.top >= LS_MIN_SIZE) {
                g_sel = r;
                g_have_sel = 1;
            }
            DestroyWindow(hwnd);
            return 0;
        case WM_KEYDOWN:
            if (wparam == VK_ESCAPE) {
                g_have_sel = 0;
                DestroyWindow(hwnd);
            }
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* Register the overlay window class. Return 1 on success. */
static int register_overlay(HINSTANCE hinst) {
    WNDCLASSA wc;

    wc.style = 0;
    wc.lpfnWndProc = overlay_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursorA(NULL, IDC_CROSS);
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = LS_OVERLAY_CLASS;
    if (RegisterClassA(&wc)) {
        return 1;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

/* Let the user drag a box, then copy it. */
int capture_region(struct ls_image* img) {
    HINSTANCE hinst;
    struct ls_image full;
    RECT r;
    MSG msg;
    int ok;

    g_have_sel = 0;
    g_dragging = 0;
    hinst = GetModuleHandleA(NULL);
    if (!register_overlay(hinst)) {
        return 0;
    }

    /* Take the shot before the overlay shows. */
    if (!grab_screen(&full)) {
        return 0;
    }
    screen_rect(&r);
    g_shot = &full;
    g_overlay = CreateWindowExA(WS_EX_TOPMOST, LS_OVERLAY_CLASS, "", WS_POPUP,
                                r.left, r.top, r.right - r.left,
                                r.bottom - r.top, NULL, NULL, hinst, NULL);
    if (g_overlay == NULL) {
        image_free(&full);
        return 0;
    }
    ShowWindow(g_overlay, SW_SHOWNORMAL);
    SetForegroundWindow(g_overlay);
    SetFocus(g_overlay);

    while (IsWindow(g_overlay)) {
        if (GetMessageA(&msg, NULL, 0, 0) <= 0) {
            if (msg.message == WM_QUIT) {
                PostQuitMessage((int)msg.wParam);
            }
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    g_shot = NULL;

    if (!g_have_sel) {
        image_free(&full);
        return 0;
    }
    ok = image_crop(&full, img, g_sel.left, g_sel.top, g_sel.right - g_sel.left,
                    g_sel.bottom - g_sel.top);
    image_free(&full);
    if (ok) {
        g_last_kind = LS_LAST_REGION;
        /* The drag is in overlay coordinates. The repeat command copies from
           the screen, so the rectangle must be in screen coordinates. */
        g_last_rect = g_sel;
        OffsetRect(&g_last_rect, r.left, r.top);
    }
    return ok;
}

/* Copy the rectangle of one window. Return 1 on success. */
static int window_shot(HWND target, struct ls_image* img) {
    RECT r;
    int w;
    int h;
    int layered;

    if (IsIconic(target)) {
        ShowWindow(target, SW_RESTORE);
        Sleep(250);
    }
    SetForegroundWindow(target);
    UpdateWindow(target);
    Sleep(300);

    if (!GetWindowRect(target, &r)) {
        return 0;
    }
    w = r.right - r.left;
    h = r.bottom - r.top;
    if (w <= 0 || h <= 0) {
        return 0;
    }
    layered = platform_has_captureblt();
    if (!image_capture(img, r.left, r.top, w, h, layered)) {
        return 0;
    }
    if (g_include_cursor) {
        cursor_draw(img, r.left, r.top);
    }
    return 1;
}

/* Ask the user which window to capture. */
int capture_ask_window(HWND owner, HWND* out) {
    return pick_window(owner, out);
}

/* Copy the rectangle of the chosen window. */
int capture_window(HWND target, struct ls_image* img) {
    if (target == NULL || !IsWindow(target)) {
        return 0;
    }
    if (!window_shot(target, img)) {
        return 0;
    }
    g_last_kind = LS_LAST_WINDOW;
    g_last_window = target;
    return 1;
}

/* Return 1 when there is a capture to repeat. */
int capture_has_last(void) {
    if (g_last_kind == LS_LAST_WINDOW) {
        return IsWindow(g_last_window) ? 1 : 0;
    }
    return g_last_kind != LS_LAST_NONE;
}

/* Repeat the last capture. */
int capture_last(struct ls_image* img) {
    RECT r;
    int layered;
    int ok;

    switch (g_last_kind) {
        case LS_LAST_SCREEN:
            return grab_screen(img);
        case LS_LAST_REGION:
            r = g_last_rect;
            layered = platform_has_captureblt();
            ok = image_capture(img, r.left, r.top, r.right - r.left,
                               r.bottom - r.top, layered);
            if (ok && g_include_cursor) {
                cursor_draw(img, r.left, r.top);
            }
            return ok;
        case LS_LAST_WINDOW:
            if (!IsWindow(g_last_window)) {
                return 0;
            }
            return window_shot(g_last_window, img);
        default:
            break;
    }
    return 0;
}
