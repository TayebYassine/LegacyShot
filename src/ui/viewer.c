/* Picture viewer. Scroll bars move big pictures. */
#include "ui/viewer.h"

#include <string.h>

#include <windows.h>

#include "bitmap/decode.h"
#include "bitmap/image.h"
#include "util/filelist.h"
#include "util/paths.h"
#include "util/registry.h"

#define VW_CLASS "LegacyShotViewer"
#define VW_W 640
#define VW_H 480
#define VW_BTN_W 84
#define VW_BTN_H 30
#define VW_BTN_GAP 12
#define VW_BTN_COUNT 5
#define VW_MARGIN 10
#define VW_STEP 24

/* Smallest client area that still holds the button row. */
#define VW_MIN_CW 520
#define VW_MIN_CH 200

#define VW_KEY "Software\\LegacyShot"

#define VW_STYLE                                                            \
    (WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN | WS_THICKFRAME | \
     WS_MINIMIZEBOX | WS_MAXIMIZEBOX)

#define ID_PREV 1001
#define ID_HBAR 1005
#define ID_VBAR 1006
#define ID_OUT 1002
#define ID_IN 1003
#define ID_NEXT 1004
#define ID_RESET 1007

static const char* const g_exts[5] = {".bmp", ".png", ".gif", ".jpg", ".jpeg"};
static const int g_steps[16] = {10,  15,  20,  25,  33,  50,  67,  75,
                                100, 125, 150, 200, 300, 400, 600, 800};

static HWND g_wnd;
static HWND g_owner;
static HWND g_prev;
static HWND g_next;
static HWND g_hbar;
static HWND g_vbar;
static HWND g_btn[VW_BTN_COUNT];
static struct ls_image g_img;
static struct ls_filelist g_list;
static char g_path[400];
static int g_zoom;
static int g_step;
static int g_cw;
static int g_ch;
static int g_vw;
static int g_vh;
static int g_sx;
static int g_sy;

/* (a * b) / c without an overflow, for the sizes of a picture. */
static int mul_div(int a, int b, int c) {
    unsigned long long v;
    int sign;

    if (b <= 0 || c <= 0) {
        return 0;
    }
    sign = 1;
    if (a < 0) {
        a = -a;
        sign = -1;
    }
    v = (unsigned long long)a * (unsigned long long)b / (unsigned long long)c;
    if (v > 0x7FFFFFFFULL) {
        v = 0x7FFFFFFFULL;
    }
    return sign * (int)v;
}

/* Space above the buttons for the picture. */
static int area_h(void) {
    return g_ch - VW_BTN_H - VW_MARGIN * 2;
}

/* Show the file name and the zoom in the title. */
static void update_title(void) {
    char title[500];
    const char* name;

    name = g_path;
    {
        int i;
        int cut;

        cut = 0;
        for (i = 0; g_path[i] != 0; ++i) {
            if (g_path[i] == '\\' || g_path[i] == '/') {
                cut = i + 1;
            }
        }
        name = g_path + cut;
    }
    wsprintfA(title, "%s - %d%% - %d of %d", name, g_zoom, g_list.cur + 1,
              g_list.count);
    SetWindowTextA(g_wnd, title);
}

/* Enable or disable the move buttons. */
static void update_buttons(void) {
    if (g_prev != NULL) {
        EnableWindow(g_prev, g_list.cur > 0);
    }
    if (g_next != NULL) {
        EnableWindow(g_next, g_list.cur < g_list.count - 1);
    }
}

/* Set the scroll bar ranges from the zoomed picture size. The bars are
   child windows inside the picture area. */
static void update_scroll(void) {
    SCROLLINFO si;
    int iw;
    int ih;
    int max;

    if (g_hbar == NULL || g_vbar == NULL) {
        return;
    }
    iw = g_img.width > 0 ? mul_div(g_img.width, g_zoom, 100) : 0;
    ih = g_img.height > 0 ? mul_div(g_img.height, g_zoom, 100) : 0;
    if (iw < 1) {
        iw = 1;
    }
    if (ih < 1) {
        ih = 1;
    }

    max = iw - g_vw;
    if (max < 0) {
        max = 0;
    }
    if (g_sx > max) {
        g_sx = max;
    }
    if (g_sx < 0) {
        g_sx = 0;
    }
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
    si.nMin = 0;
    si.nMax = iw - 1;
    si.nPage = (UINT)g_vw;
    si.nPos = g_sx;
    SetScrollInfo(g_hbar, SB_CTL, &si, TRUE);

    max = ih - g_vh;
    if (max < 0) {
        max = 0;
    }
    if (g_sy > max) {
        g_sy = max;
    }
    if (g_sy < 0) {
        g_sy = 0;
    }
    si.nMax = ih - 1;
    si.nPage = (UINT)g_vh;
    si.nPos = g_sy;
    SetScrollInfo(g_vbar, SB_CTL, &si, TRUE);
}

/* Put the buttons in one row at the bottom, centred on the width. */
static void place_buttons(void) {
    int total;
    int row;
    int y;
    int i;

    total = VW_BTN_COUNT * VW_BTN_W + (VW_BTN_COUNT - 1) * VW_BTN_GAP;
    row = (g_cw - total) / 2;
    if (row < VW_MARGIN) {
        row = VW_MARGIN;
    }
    y = g_ch - VW_BTN_H - VW_MARGIN;
    for (i = 0; i < VW_BTN_COUNT; ++i) {
        if (g_btn[i] != NULL) {
            MoveWindow(g_btn[i], row + i * (VW_BTN_W + VW_BTN_GAP), y, VW_BTN_W,
                       VW_BTN_H, TRUE);
        }
    }
}

/* Put the bars at the right and bottom edges of the picture area, and
   keep the buttons below them. */
static void layout(void) {
    RECT rc;
    int ah;
    int sbw;
    int sbh;

    GetClientRect(g_wnd, &rc);
    g_cw = (int)rc.right;
    g_ch = (int)rc.bottom;
    ah = area_h();
    if (ah < 1) {
        ah = 1;
    }
    sbw = GetSystemMetrics(SM_CXVSCROLL);
    sbh = GetSystemMetrics(SM_CYHSCROLL);
    g_vw = g_cw - sbw;
    g_vh = ah - sbh;
    if (g_vw < 1) {
        g_vw = 1;
    }
    if (g_vh < 1) {
        g_vh = 1;
    }
    if (g_hbar != NULL) {
        MoveWindow(g_hbar, 0, g_vh, g_vw, sbh, TRUE);
    }
    if (g_vbar != NULL) {
        MoveWindow(g_vbar, g_vw, 0, sbw, g_vh, TRUE);
    }
    place_buttons();
}

/* Return the zoom that shows the whole picture. */
static int fit_percent(void) {
    int fw;
    int fh;
    int fit;

    if (g_img.width <= 0 || g_img.height <= 0) {
        return 100;
    }
    fw = g_cw * 100 / g_img.width;
    fh = area_h() * 100 / g_img.height;
    fit = fw < fh ? fw : fh;
    if (fit > 100) {
        fit = 100;
    }
    if (fit < 5) {
        fit = 5;
    }
    return fit;
}

/* Set the zoom and draw the picture again. */
static void set_zoom(int percent) {
    g_zoom = percent;
    update_title();
    update_scroll();
    InvalidateRect(g_wnd, NULL, FALSE);
}

/* Load the current file of the folder list. */
static void load_current(void) {
    struct ls_image img;
    int fit;
    int i;

    if (!filelist_path(&g_list, g_path, (int)sizeof(g_path))) {
        return;
    }
    if (!decode_image_file(g_path, &img)) {
        MessageBoxA(g_wnd, "This picture could not be read.", "LegacyShot",
                    MB_OK | MB_ICONWARNING);
        return;
    }
    image_free(&g_img);
    g_img = img;
    g_sx = 0;
    g_sy = 0;
    fit = fit_percent();
    g_step = 0;
    for (i = 0; i < 16; ++i) {
        if (g_steps[i] <= fit) {
            g_step = i;
        }
    }
    g_zoom = g_steps[g_step];
    update_title();
    update_scroll();
    update_buttons();
    InvalidateRect(g_wnd, NULL, FALSE);
}

/* Show the next or previous picture. The list wraps, like filelist_next(). */
static void move_file(int forward) {
    if (forward) {
        filelist_next(&g_list);
    } else {
        filelist_prev(&g_list);
    }
    load_current();
}

/* Zoom so the picture point under (cx, cy) stays under it. The point is in
   client coordinates of the picture area. */
static void zoom_at(int cx, int cy, int forward) {
    int next;
    int old_zoom;
    int new_zoom;
    int iw;
    int ih;
    int niw;
    int nih;
    int x;
    int y;
    int ix;
    int iy;

    if (g_img.width <= 0 || g_img.height <= 0) {
        return;
    }
    next = g_step + (forward ? 1 : -1);
    if (next < 0) {
        next = 0;
    }
    if (next > 15) {
        next = 15;
    }
    if (next == g_step) {
        return;
    }

    /* Keep the point inside the picture area, away from the buttons. */
    if (cx < 0) {
        cx = 0;
    }
    if (cx >= g_vw) {
        cx = g_vw - 1;
    }
    if (cy < 0) {
        cy = 0;
    }
    if (cy >= g_vh) {
        cy = g_vh - 1;
    }

    old_zoom = g_zoom;
    new_zoom = g_steps[next];
    iw = mul_div(g_img.width, old_zoom, 100);
    ih = mul_div(g_img.height, old_zoom, 100);
    if (iw < 1) {
        iw = 1;
    }
    if (ih < 1) {
        ih = 1;
    }

    /* Where the picture starts now. paint_area uses the same rule. */
    x = iw <= g_vw ? (g_vw - iw) / 2 : -g_sx;
    y = ih <= g_vh ? (g_vh - ih) / 2 : -g_sy;

    /* Picture pixel under the point. */
    ix = mul_div(cx - x, g_img.width, iw);
    iy = mul_div(cy - y, g_img.height, ih);
    if (ix < 0) {
        ix = 0;
    }
    if (ix >= g_img.width) {
        ix = g_img.width - 1;
    }
    if (iy < 0) {
        iy = 0;
    }
    if (iy >= g_img.height) {
        iy = g_img.height - 1;
    }

    niw = mul_div(g_img.width, new_zoom, 100);
    nih = mul_div(g_img.height, new_zoom, 100);
    if (niw < 1) {
        niw = 1;
    }
    if (nih < 1) {
        nih = 1;
    }

    g_step = next;
    g_zoom = new_zoom;
    /* Scroll so that pixel comes back under the point. */
    if (niw <= g_vw) {
        g_sx = 0;
    } else {
        g_sx = mul_div(ix, niw, g_img.width) - cx;
        if (g_sx < 0) {
            g_sx = 0;
        }
        if (g_sx > niw - g_vw) {
            g_sx = niw - g_vw;
        }
    }
    if (nih <= g_vh) {
        g_sy = 0;
    } else {
        g_sy = mul_div(iy, nih, g_img.height) - cy;
        if (g_sy < 0) {
            g_sy = 0;
        }
        if (g_sy > nih - g_vh) {
            g_sy = nih - g_vh;
        }
    }
    update_title();
    update_scroll();
    InvalidateRect(g_wnd, NULL, FALSE);
}

/* Zoom in or out by one step around the middle of the picture. */
static void zoom_step(int forward) {
    zoom_at(g_vw / 2, g_vh / 2, forward);
}

/* Show the whole picture again. */
static void reset_zoom(void) {
    int fit;
    int i;

    fit = fit_percent();
    g_step = 0;
    for (i = 0; i < 16; ++i) {
        if (g_steps[i] <= fit) {
            g_step = i;
        }
    }
    set_zoom(g_steps[g_step]);
}

/* Paint the picture with scroll bars. */
static void paint_area(HDC hdc) {
    RECT rc;
    HBRUSH back;
    int vw;
    int vh;
    int iw;
    int ih;
    int x;
    int y;
    int dx;
    int dy;
    int dw;
    int dh;
    int sx;
    int sy;
    int sw;
    int sh;

    vw = g_vw;
    vh = g_vh;
    rc.left = 0;
    rc.top = 0;
    rc.right = g_cw;
    rc.bottom = g_ch;
    back = (HBRUSH)(COLOR_BTNFACE + 1);
    FillRect(hdc, &rc, back);

    rc.right = vw;
    rc.bottom = vh;
    FillRect(hdc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));

    if (g_img.bmp == NULL || g_img.width <= 0 || g_img.height <= 0) {
        return;
    }
    iw = mul_div(g_img.width, g_zoom, 100);
    ih = mul_div(g_img.height, g_zoom, 100);
    if (iw < 1) {
        iw = 1;
    }
    if (ih < 1) {
        ih = 1;
    }
    /* Where the whole picture starts in the picture area. */
    x = iw <= vw ? (vw - iw) / 2 : -g_sx;
    y = ih <= vh ? (vh - ih) / 2 : -g_sy;

    /* Keep only the part of the picture that is inside the picture area.
       A big zoom makes a rectangle far larger than the screen, and some
       display drivers fail on such a blit. */
    dx = x < 0 ? 0 : x;
    dy = y < 0 ? 0 : y;
    dw = (x + iw < vw ? x + iw : vw) - dx;
    dh = (y + ih < vh ? y + ih : vh) - dy;
    if (dw < 1 || dh < 1) {
        return;
    }

    /* The same part, in picture pixels. */
    sx = mul_div(dx - x, g_img.width, iw);
    sy = mul_div(dy - y, g_img.height, ih);
    sw = mul_div(dx - x + dw, g_img.width, iw) - sx;
    sh = mul_div(dy - y + dh, g_img.height, ih) - sy;
    if (sx < 0) {
        sx = 0;
    }
    if (sy < 0) {
        sy = 0;
    }
    if (sw < 1) {
        sw = 1;
    }
    if (sh < 1) {
        sh = 1;
    }
    if (sx + sw > g_img.width) {
        sx = g_img.width - sw;
        if (sx < 0) {
            sx = 0;
            sw = g_img.width;
        }
    }
    if (sy + sh > g_img.height) {
        sy = g_img.height - sh;
        if (sy < 0) {
            sy = 0;
            sh = g_img.height;
        }
    }

    if (g_zoom <= 100) {
        SetStretchBltMode(hdc, HALFTONE);
        SetBrushOrgEx(hdc, 0, 0, NULL);
    } else {
        SetStretchBltMode(hdc, COLORONCOLOR);
    }
    StretchBlt(hdc, dx, dy, dw, dh, g_img.dc, sx, sy, sw, sh, SRCCOPY);
}

/* Scroll the picture. */
static void scroll_by(HWND bar, int code) {
    SCROLLINFO si;
    int pos;
    int page;
    int max;

    if (bar == NULL) {
        return;
    }
    si.cbSize = sizeof(si);
    si.fMask = SIF_ALL;
    if (!GetScrollInfo(bar, SB_CTL, &si)) {
        return;
    }
    pos = si.nPos;
    page = (int)si.nPage;
    max = (int)si.nMax;
    switch (code) {
        /* SB_LINELEFT is SB_LINEUP, and so on. One case is enough. */
        case SB_LINEUP:
            pos -= VW_STEP;
            break;
        case SB_LINEDOWN:
            pos += VW_STEP;
            break;
        case SB_PAGEUP:
            pos -= page;
            break;
        case SB_PAGEDOWN:
            pos += page;
            break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION:
            pos = si.nTrackPos;
            break;
        case SB_TOP:
            pos = 0;
            break;
        case SB_BOTTOM:
            pos = max;
            break;
        default:
            return;
    }
    if (pos > max - page + 1) {
        pos = max - page + 1;
    }
    if (pos < 0) {
        pos = 0;
    }
    if (bar == g_hbar) {
        if (pos == g_sx) {
            return;
        }
        g_sx = pos;
    } else {
        if (pos == g_sy) {
            return;
        }
        g_sy = pos;
    }
    SetScrollPos(bar, SB_CTL, pos, TRUE);
    InvalidateRect(g_wnd, NULL, FALSE);
}

/* Create one viewer button. place_buttons() moves it in place later. */
static void make_button(int slot, const char* text, int id) {
    HWND ctl;

    ctl = CreateWindowExA(
        0, "BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, VW_BTN_W, VW_BTN_H, g_wnd, (HMENU)(UINT_PTR)id, NULL, NULL);
    if (ctl != NULL) {
        SendMessageA(ctl, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
                     0);
    }
    if (slot >= 0 && slot < VW_BTN_COUNT) {
        g_btn[slot] = ctl;
    }
}

/* Use a key here and return 1. IsDialogMessageA() takes the arrow keys for
   focus moves over the buttons, so the message loop asks this first. */
static int viewer_key(WPARAM vk) {
    switch (vk) {
        case VK_LEFT:
            move_file(0);
            return 1;
        case VK_RIGHT:
            move_file(1);
            return 1;
        case VK_UP:
            zoom_step(1);
            return 1;
        case VK_DOWN:
            zoom_step(0);
            return 1;
        case VK_PRIOR:
            zoom_step(1);
            return 1;
        case VK_NEXT:
            zoom_step(0);
            return 1;
        default:
            break;
    }
    return 0;
}

/* Fill the work area of the screen: the screen without the taskbar. */
static void work_area(RECT* wa) {
    wa->left = 0;
    wa->top = 0;
    wa->right = GetSystemMetrics(SM_CXSCREEN);
    wa->bottom = GetSystemMetrics(SM_CYSCREEN);
    SystemParametersInfoA(SPI_GETWORKAREA, 0, wa, 0);
}

/* Return the smallest window size that still holds the button row. */
static void min_size(int* w, int* h) {
    RECT rc;

    rc.left = 0;
    rc.top = 0;
    rc.right = VW_MIN_CW;
    rc.bottom = VW_MIN_CH;
    AdjustWindowRectEx(&rc, VW_STYLE, FALSE, 0);
    *w = (int)(rc.right - rc.left);
    *h = (int)(rc.bottom - rc.top);
}

/* Save the place, the size and the expanded state in the registry. */
static void save_geometry(void) {
    WINDOWPLACEMENT wp;
    RECT* r;
    DWORD maxed;

    if (g_wnd == NULL) {
        return;
    }
    memset(&wp, 0, sizeof(wp));
    wp.length = sizeof(wp);
    if (!GetWindowPlacement(g_wnd, &wp)) {
        return;
    }
    r = &wp.rcNormalPosition;
    maxed = wp.showCmd == SW_SHOWMAXIMIZED ? 1 : 0;
    reg_write_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerX", (DWORD)r->left);
    reg_write_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerY", (DWORD)r->top);
    reg_write_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerW",
                    (DWORD)(r->right - r->left));
    reg_write_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerH",
                    (DWORD)(r->bottom - r->top));
    reg_write_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerMax", maxed);
}

/* Read the saved place and size. Return 1 when they are usable. */
static int load_geometry(RECT* rc, int* maximized) {
    DWORD x;
    DWORD y;
    DWORD w;
    DWORD h;
    DWORD maxed;

    if (!reg_read_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerX", &x) ||
        !reg_read_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerY", &y) ||
        !reg_read_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerW", &w) ||
        !reg_read_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerH", &h)) {
        return 0;
    }
    if ((int)w < 200 || (int)h < 150 || (int)w > 6000 || (int)h > 6000) {
        return 0;
    }
    rc->left = (int)x;
    rc->top = (int)y;
    rc->right = (int)x + (int)w;
    rc->bottom = (int)y + (int)h;
    maxed = 0;
    *maximized = 0;
    if (reg_read_dword(HKEY_CURRENT_USER, VW_KEY, "ViewerMax", &maxed) &&
        maxed != 0) {
        *maximized = 1;
    }
    return 1;
}

/* Save the geometry and close the window. */
static void close_viewer(void) {
    save_geometry();
    if (g_wnd != NULL) {
        DestroyWindow(g_wnd);
    }
}

/* Window procedure of the viewer. */
static LRESULT CALLBACK viewer_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                    LPARAM lparam) {
    switch (msg) {
        case WM_COMMAND:
            switch (LOWORD(wparam)) {
                case ID_PREV:
                    move_file(0);
                    return 0;
                case ID_NEXT:
                    move_file(1);
                    return 0;
                case ID_OUT:
                    zoom_step(0);
                    return 0;
                case ID_IN:
                    zoom_step(1);
                    return 0;
                case ID_RESET:
                    reset_zoom();
                    return 0;
                case IDCANCEL:
                    close_viewer();
                    return 0;
                default:
                    break;
            }
            return 0;
        case WM_HSCROLL:
            scroll_by(g_hbar, (int)LOWORD(wparam));
            return 0;
        case WM_VSCROLL:
            scroll_by(g_vbar, (int)LOWORD(wparam));
            return 0;
        case WM_GETMINMAXINFO: {
            MINMAXINFO* mm;
            RECT wa;
            int mw;
            int mh;

            mm = (MINMAXINFO*)lparam;
            min_size(&mw, &mh);
            mm->ptMinTrackSize.x = mw;
            mm->ptMinTrackSize.y = mh;
            /* A popup window expands over the whole screen by default.
               Keep it inside the work area, above the taskbar. */
            work_area(&wa);
            mm->ptMaxSize.x = (LONG)(wa.right - wa.left);
            mm->ptMaxSize.y = (LONG)(wa.bottom - wa.top);
            mm->ptMaxPosition.x = (LONG)wa.left;
            mm->ptMaxPosition.y = (LONG)wa.top;
            return 0;
        }
        case WM_SIZE:
            if (wparam != SIZE_MINIMIZED && g_hbar != NULL && g_vbar != NULL) {
                layout();
                update_scroll();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;

            BeginPaint(hwnd, &ps);
            paint_area(ps.hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEWHEEL: {
            POINT pt;

            /* The wheel point comes in screen coordinates. */
            pt.x = (short)LOWORD(lparam);
            pt.y = (short)HIWORD(lparam);
            ScreenToClient(hwnd, &pt);
            zoom_at((int)pt.x, (int)pt.y,
                    GET_WHEEL_DELTA_WPARAM(wparam) > 0 ? 1 : 0);
            return 0;
        }
        case WM_KEYDOWN:
            if (wparam == VK_LEFT) {
                move_file(0);
            } else if (wparam == VK_RIGHT) {
                move_file(1);
            } else if (wparam == VK_UP) {
                zoom_step(1);
            } else if (wparam == VK_DOWN) {
                zoom_step(0);
            } else if (wparam == VK_ESCAPE) {
                close_viewer();
            }
            return 0;
        case WM_CLOSE:
            close_viewer();
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* Register the viewer window class. */
static int register_class(HINSTANCE hinst) {
    WNDCLASSA wc;

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = viewer_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = VW_CLASS;
    if (RegisterClassA(&wc)) {
        return 1;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

/* Open the viewer window. */
void viewer_show(HWND owner, const char* path) {
    HINSTANCE hinst;
    MSG msg;
    RECT rc;
    RECT wa;
    RECT saved;
    int w;
    int h;
    int x;
    int y;
    int cw;
    int ch;
    int mw;
    int mh;
    int maximized;
    int i;

    hinst = GetModuleHandleA(NULL);
    if (!register_class(hinst)) {
        return;
    }
    if (!filelist_open(&g_list, path, g_exts, 5)) {
        return;
    }
    g_owner = owner;
    g_zoom = 100;
    g_step = 8;
    g_path[0] = 0;
    g_sx = 0;
    g_sy = 0;
    for (i = 0; i < VW_BTN_COUNT; ++i) {
        g_btn[i] = NULL;
    }
    memset(&g_img, 0, sizeof(g_img));

    /* The default size must fit the screen of this computer. A 640x480
       screen gets a window smaller than 640x480. */
    work_area(&wa);
    cw = VW_W;
    ch = VW_H;
    if (cw > (int)(wa.right - wa.left) - 32) {
        cw = (int)(wa.right - wa.left) - 32;
    }
    if (ch > (int)(wa.bottom - wa.top) - 72) {
        ch = (int)(wa.bottom - wa.top) - 72;
    }
    min_size(&mw, &mh);
    rc.left = 0;
    rc.top = 0;
    rc.right = cw;
    rc.bottom = ch;
    AdjustWindowRectEx(&rc, VW_STYLE, FALSE, 0);
    w = (int)(rc.right - rc.left);
    h = (int)(rc.bottom - rc.top);
    if (w < mw) {
        w = mw;
    }
    if (h < mh) {
        h = mh;
    }

    /* Use the last size and place, else sit in the middle of the screen. */
    maximized = 0;
    if (load_geometry(&saved, &maximized)) {
        w = (int)(saved.right - saved.left);
        h = (int)(saved.bottom - saved.top);
        x = (int)saved.left;
        y = (int)saved.top;
    } else {
        x = (int)wa.left + ((int)(wa.right - wa.left) - w) / 2;
        y = (int)wa.top + ((int)(wa.bottom - wa.top) - h) / 2;
    }
    /* Keep the window inside the work area, also when the saved size comes
       from a bigger screen. */
    if (w < mw) {
        w = mw;
    }
    if (h < mh) {
        h = mh;
    }
    if (w > (int)(wa.right - wa.left)) {
        w = (int)(wa.right - wa.left);
    }
    if (h > (int)(wa.bottom - wa.top)) {
        h = (int)(wa.bottom - wa.top);
    }
    if (x < (int)wa.left) {
        x = (int)wa.left;
    }
    if (y < (int)wa.top) {
        y = (int)wa.top;
    }
    if (x + w > (int)wa.right) {
        x = (int)wa.right - w;
    }
    if (y + h > (int)wa.bottom) {
        y = (int)wa.bottom - h;
    }
    /* WS_EX_APPWINDOW gives a minimized viewer a taskbar button. */
    g_wnd = CreateWindowExA(WS_EX_APPWINDOW, VW_CLASS, "LegacyShot Viewer",
                            VW_STYLE, x, y, w, h, owner, NULL, hinst, NULL);
    if (g_wnd == NULL) {
        return;
    }

    GetClientRect(g_wnd, &rc);
    g_cw = (int)rc.right;
    g_ch = (int)rc.bottom;
    g_vw = g_cw;
    g_vh = area_h();
    g_hbar = CreateWindowExA(0, "SCROLLBAR", "",
                             WS_CHILD | WS_VISIBLE | SBS_HORZ, 0, 0, 10, 10,
                             g_wnd, (HMENU)(UINT_PTR)ID_HBAR, hinst, NULL);
    g_vbar = CreateWindowExA(0, "SCROLLBAR", "",
                             WS_CHILD | WS_VISIBLE | SBS_VERT, 0, 0, 10, 10,
                             g_wnd, (HMENU)(UINT_PTR)ID_VBAR, hinst, NULL);
    layout();
    make_button(0, "Previous", ID_PREV);
    make_button(1, "Zoom out", ID_OUT);
    make_button(2, "Zoom in", ID_IN);
    make_button(3, "Reset zoom", ID_RESET);
    make_button(4, "Next", ID_NEXT);
    place_buttons();
    g_prev = g_btn[0];
    g_next = g_btn[4];

    load_current();
    if (owner != NULL) {
        EnableWindow(owner, FALSE);
    }
    ShowWindow(g_wnd, maximized ? SW_SHOWMAXIMIZED : SW_SHOWNORMAL);
    SetFocus(g_wnd);

    while (IsWindow(g_wnd)) {
        if (GetMessageA(&msg, NULL, 0, 0) <= 0) {
            if (msg.message == WM_QUIT) {
                PostQuitMessage((int)msg.wParam);
            }
            break;
        }
        if (msg.message == WM_KEYDOWN && viewer_key(msg.wParam)) {
            continue;
        }
        if (!IsDialogMessageA(g_wnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    for (i = 0; i < VW_BTN_COUNT; ++i) {
        g_btn[i] = NULL;
    }
    g_prev = NULL;
    g_next = NULL;
    g_hbar = NULL;
    g_vbar = NULL;
    image_free(&g_img);
    memset(&g_img, 0, sizeof(g_img));
    if (owner != NULL) {
        EnableWindow(owner, TRUE);
        SetActiveWindow(owner);
    }
}
