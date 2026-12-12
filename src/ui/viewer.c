/* Picture viewer. Five buttons: previous, zoom out, zoom in, next, exit. */
#include "ui/viewer.h"

#include <string.h>

#include <windows.h>

#include "core/decode.h"
#include "core/image.h"
#include "util/filelist.h"
#include "util/paths.h"

#define VW_CLASS "LegacyShotViewer"
#define VW_W 640
#define VW_H 480
#define VW_AREA 430

#define ID_PREV 1001
#define ID_OUT 1002
#define ID_IN 1003
#define ID_NEXT 1004
#define ID_EXIT 1005

static const char* const g_exts[5] = {".bmp", ".png", ".gif", ".jpg", ".jpeg"};
static const int g_steps[16] = {10,  15,  20,  25,  33,  50,  67,  75,
                                100, 125, 150, 200, 300, 400, 600, 800};

static HWND g_wnd;
static HWND g_owner;
static struct ls_image g_img;
static struct ls_filelist g_list;
static char g_path[400];
static int g_zoom;
static int g_step;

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

static int fit_percent(void) {
    int fw;
    int fh;
    int fit;

    if (g_img.width <= 0 || g_img.height <= 0) {
        return 100;
    }
    fw = VW_W * 100 / g_img.width;
    fh = VW_AREA * 100 / g_img.height;
    fit = fw < fh ? fw : fh;
    if (fit > 100) {
        fit = 100;
    }
    if (fit < 5) {
        fit = 5;
    }
    return fit;
}

static void set_zoom(int percent) {
    g_zoom = percent;
    update_title();
    InvalidateRect(g_wnd, NULL, FALSE);
}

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
    fit = fit_percent();
    g_step = 0;
    for (i = 0; i < 16; ++i) {
        if (g_steps[i] <= fit) {
            g_step = i;
        }
    }
    g_zoom = g_steps[g_step];
    update_title();
    InvalidateRect(g_wnd, NULL, FALSE);
}

static void move_file(int forward) {
    if (g_list.count <= 1) {
        return;
    }
    if (forward) {
        filelist_next(&g_list);
    } else {
        filelist_prev(&g_list);
    }
    load_current();
}

static void zoom_step(int forward) {
    int next;

    next = g_step + (forward ? 1 : -1);
    if (next < 0) {
        next = 0;
    }
    if (next > 15) {
        next = 15;
    }
    g_step = next;
    set_zoom(g_steps[g_step]);
}

static void paint_area(HDC hdc) {
    RECT rc;
    HBRUSH back;
    HBRUSH black;
    int w;
    int h;
    int x;
    int y;

    rc.left = 0;
    rc.top = 0;
    rc.right = VW_W;
    rc.bottom = VW_H;
    back = (HBRUSH)(COLOR_BTNFACE + 1);
    FillRect(hdc, &rc, back);

    rc.right = VW_W;
    rc.bottom = VW_AREA;
    black = (HBRUSH)GetStockObject(BLACK_BRUSH);
    FillRect(hdc, &rc, black);

    if (g_img.bmp == NULL || g_img.width <= 0) {
        return;
    }
    w = g_img.width * g_zoom / 100;
    h = g_img.height * g_zoom / 100;
    if (w < 1) {
        w = 1;
    }
    if (h < 1) {
        h = 1;
    }
    x = (VW_W - w) / 2;
    y = (VW_AREA - h) / 2;
    if (g_zoom <= 100) {
        SetStretchBltMode(hdc, HALFTONE);
        SetBrushOrgEx(hdc, 0, 0, NULL);
    } else {
        SetStretchBltMode(hdc, COLORONCOLOR);
    }
    StretchBlt(hdc, x, y, w, h, g_img.dc, 0, 0, g_img.width, g_img.height,
               SRCCOPY);
}

static void make_button(const char* text, int x, int id) {
    HWND ctl;

    ctl = CreateWindowExA(0, "BUTTON", text,
                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, x,
                          438, 84, 30, g_wnd, (HMENU)(UINT_PTR)id, NULL, NULL);
    if (ctl != NULL) {
        SendMessageA(ctl, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
                     0);
    }
}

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
                case ID_EXIT:
                case IDCANCEL:
                    DestroyWindow(hwnd);
                    return 0;
                default:
                    break;
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;

            BeginPaint(hwnd, &ps);
            paint_area(ps.hdc);
            EndPaint(hwnd, &ps);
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
                DestroyWindow(hwnd);
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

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

void viewer_show(HWND owner, const char* path) {
    HINSTANCE hinst;
    MSG msg;
    RECT rc;
    int w;
    int h;
    int x;
    int y;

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

    rc.left = 0;
    rc.top = 0;
    rc.right = VW_W;
    rc.bottom = VW_H;
    AdjustWindowRectEx(&rc, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE, 0);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;
    x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    g_wnd = CreateWindowExA(0, VW_CLASS, "LegacyShot Viewer",
                            WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, w, h,
                            owner, NULL, hinst, NULL);
    if (g_wnd == NULL) {
        return;
    }

    make_button("Previous", 94, ID_PREV);
    make_button("Zoom out", 186, ID_OUT);
    make_button("Zoom in", 278, ID_IN);
    make_button("Next", 370, ID_NEXT);
    make_button("Exit", 462, ID_EXIT);

    load_current();
    if (owner != NULL) {
        EnableWindow(owner, FALSE);
    }
    ShowWindow(g_wnd, SW_SHOWNORMAL);
    SetFocus(g_wnd);

    while (IsWindow(g_wnd)) {
        if (GetMessageA(&msg, NULL, 0, 0) <= 0) {
            if (msg.message == WM_QUIT) {
                PostQuitMessage((int)msg.wParam);
            }
            break;
        }
        if (!IsDialogMessageA(g_wnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    image_free(&g_img);
    memset(&g_img, 0, sizeof(g_img));
    if (owner != NULL) {
        EnableWindow(owner, TRUE);
        SetActiveWindow(owner);
    }
}
