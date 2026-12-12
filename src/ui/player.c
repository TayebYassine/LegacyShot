/* AVI player. One timer moves the frames. DrawDib draws them. */
#include "ui/player.h"

#include <string.h>

#include <windows.h>

#include "core/avip.h"
#include "util/filelist.h"

#define PL_CLASS "LegacyShotPlayer"
#define PL_W 620
#define PL_H 470
#define PL_AREA 380
#define PL_BAR_Y 388
#define PL_BTN_Y 414
#define PL_TIMER 1

#define ID_PLAY 1201
#define ID_PAUSE 1202
#define ID_STOP 1203
#define ID_PREV 1204
#define ID_NEXT 1205
#define ID_BACK 1206
#define ID_FWD 1207
#define ID_LOOP 1208
#define ID_BAR 1209
#define ID_EXIT 1210

#define LS_PBM_SETRANGE (WM_USER + 1)
#define LS_PBM_SETPOS (WM_USER + 2)

static const char* const g_exts[1] = {".avi"};

static HWND g_wnd;
static HWND g_owner;
static HWND g_bar;
static HWND g_pause;
static struct ls_avip g_av;
static struct ls_filelist g_list;
static char g_path[400];
static int g_loaded;
static int g_playing;
static int g_paused;
static int g_loop;

static void update_title(void) {
    char title[520];
    const char* name;
    int i;
    int cut;

    cut = 0;
    for (i = 0; g_path[i] != 0; ++i) {
        if (g_path[i] == '\\' || g_path[i] == '/') {
            cut = i + 1;
        }
    }
    name = g_path + cut;
    wsprintfA(title, "%s - %dx%d - %d fps - %d of %d", name, g_av.width,
              g_av.height, g_av.fps, g_list.cur + 1, g_list.count);
    SetWindowTextA(g_wnd, title);
}

static void update_pos(void) {
    if (g_bar != NULL) {
        SendMessageA(g_bar, LS_PBM_SETPOS, (WPARAM)g_av.cur, 0);
    }
}

static void video_rect(RECT* rc) {
    rc->left = 0;
    rc->top = 0;
    rc->right = PL_W;
    rc->bottom = PL_AREA;
}

static void redraw_video(void) {
    RECT rc;

    video_rect(&rc);
    InvalidateRect(g_wnd, &rc, FALSE);
}

static void stop_playback(void) {
    KillTimer(g_wnd, PL_TIMER);
    g_playing = 0;
    g_paused = 0;
    if (g_pause != NULL) {
        SetWindowTextA(g_pause, "Pause");
        EnableWindow(g_pause, g_loaded);
    }
}

static void load_file(const char* path) {
    int i;

    stop_playback();
    avip_close(&g_av);
    g_loaded = 0;
    if (!avip_open(&g_av, path)) {
        MessageBoxA(g_wnd, "This AVI file could not be opened.", "LegacyShot",
                    MB_OK | MB_ICONWARNING);
        InvalidateRect(g_wnd, NULL, FALSE);
        return;
    }
    lstrcpynA(g_path, path, (int)sizeof(g_path));
    g_loaded = 1;
    SendMessageA(g_bar, LS_PBM_SETRANGE, 0,
                 MAKELPARAM(0, g_av.frames > 1 ? g_av.frames - 1 : 0));
    update_pos();
    update_title();
    for (i = ID_PLAY; i <= ID_FWD; ++i) {
        HWND ctl;

        ctl = GetDlgItem(g_wnd, i);
        if (ctl != NULL) {
            EnableWindow(ctl, TRUE);
        }
    }
    EnableWindow(g_pause, TRUE);
    redraw_video();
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
    if (filelist_path(&g_list, g_path, (int)sizeof(g_path))) {
        load_file(g_path);
    }
}

static void start_timer(void) {
    int interval;

    interval = 1000 / (g_av.fps > 0 ? g_av.fps : 10);
    if (interval < 10) {
        interval = 10;
    }
    SetTimer(g_wnd, PL_TIMER, (UINT)interval, NULL);
}

static void do_play(void) {
    if (!g_loaded || g_playing) {
        return;
    }
    if (g_av.cur >= g_av.frames - 1) {
        if (avip_read(&g_av, 0)) {
            update_pos();
            redraw_video();
        }
    }
    g_playing = 1;
    g_paused = 0;
    start_timer();
    SetWindowTextA(g_pause, "Pause");
}

static void do_pause(void) {
    if (!g_loaded || !g_playing) {
        return;
    }
    if (!g_paused) {
        KillTimer(g_wnd, PL_TIMER);
        g_paused = 1;
        SetWindowTextA(g_pause, "Resume");
    } else {
        g_paused = 0;
        start_timer();
        SetWindowTextA(g_pause, "Pause");
    }
}

static void do_stop(void) {
    stop_playback();
    if (g_loaded && avip_read(&g_av, 0)) {
        update_pos();
        redraw_video();
    }
}

static void seek_frames(int delta) {
    int target;

    if (!g_loaded) {
        return;
    }
    target = g_av.cur + delta;
    if (target < 0) {
        target = 0;
    }
    if (target >= g_av.frames) {
        target = g_av.frames - 1;
    }
    if (avip_read(&g_av, target)) {
        update_pos();
        redraw_video();
    }
}

static void on_timer(void) {
    int next;

    if (!g_loaded) {
        stop_playback();
        return;
    }
    next = g_av.cur + 1;
    if (next >= g_av.frames) {
        if (g_loop) {
            next = 0;
        } else {
            stop_playback();
            return;
        }
    }
    if (!avip_read(&g_av, next)) {
        stop_playback();
        return;
    }
    update_pos();
    redraw_video();
}

static void paint_area(HDC hdc) {
    RECT rc;
    HBRUSH back;
    HBRUSH black;
    int w;
    int h;
    int x;
    int y;
    int sw;
    int sh;

    rc.left = 0;
    rc.top = 0;
    rc.right = PL_W;
    rc.bottom = PL_H;
    back = (HBRUSH)(COLOR_BTNFACE + 1);
    FillRect(hdc, &rc, back);

    video_rect(&rc);
    black = (HBRUSH)GetStockObject(BLACK_BRUSH);
    FillRect(hdc, &rc, black);

    if (!g_loaded || g_av.width <= 0 || g_av.height <= 0) {
        const char* text;

        text = "No video. Open an AVI file with Video player.";
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(200, 200, 200));
        TextOutA(hdc, 20, 20, text, lstrlenA(text));
        return;
    }
    sw = PL_W * 100 / g_av.width;
    sh = PL_AREA * 100 / g_av.height;
    if (sh < sw) {
        sw = sh;
    }
    w = g_av.width * sw / 100;
    h = g_av.height * sw / 100;
    if (w < 1) {
        w = 1;
    }
    if (h < 1) {
        h = 1;
    }
    x = (PL_W - w) / 2;
    y = (PL_AREA - h) / 2;
    avip_draw(&g_av, hdc, x, y, w, h);
}

static void make_button(const char* text, int x, int w, int id) {
    HWND ctl;

    ctl = CreateWindowExA(
        0, "BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        x, PL_BTN_Y, w, 28, g_wnd, (HMENU)(UINT_PTR)id, NULL, NULL);
    if (ctl != NULL) {
        SendMessageA(ctl, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
                     0);
    }
}

static LRESULT CALLBACK player_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                    LPARAM lparam) {
    switch (msg) {
        case WM_COMMAND:
            switch (LOWORD(wparam)) {
                case ID_PLAY:
                    do_play();
                    return 0;
                case ID_PAUSE:
                    do_pause();
                    return 0;
                case ID_STOP:
                    do_stop();
                    return 0;
                case ID_PREV:
                    move_file(0);
                    return 0;
                case ID_NEXT:
                    move_file(1);
                    return 0;
                case ID_BACK:
                    seek_frames(-5 * g_av.fps);
                    return 0;
                case ID_FWD:
                    seek_frames(5 * g_av.fps);
                    return 0;
                case ID_LOOP:
                    g_loop = SendMessageA((HWND)lparam, BM_GETCHECK, 0, 0) ==
                                     BST_CHECKED
                                 ? 1
                                 : 0;
                    return 0;
                case ID_EXIT:
                case IDCANCEL:
                    DestroyWindow(hwnd);
                    return 0;
                default:
                    break;
            }
            return 0;
        case WM_TIMER:
            if (wparam == PL_TIMER) {
                on_timer();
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
            if (wparam == VK_SPACE) {
                if (g_playing) {
                    do_pause();
                } else {
                    do_play();
                }
            } else if (wparam == VK_LEFT) {
                seek_frames(-5 * g_av.fps);
            } else if (wparam == VK_RIGHT) {
                seek_frames(5 * g_av.fps);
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

    wc.style = 0;
    wc.lpfnWndProc = player_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = PL_CLASS;
    if (RegisterClassA(&wc)) {
        return 1;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

void player_show(HWND owner, const char* path) {
    HINSTANCE hinst;
    MSG msg;
    RECT rc;
    HWND ctl;
    int i;
    int w;
    int h;
    int x;
    int y;

    hinst = GetModuleHandleA(NULL);
    if (!register_class(hinst)) {
        return;
    }
    if (!filelist_open(&g_list, path, g_exts, 1)) {
        return;
    }
    g_owner = owner;
    g_loaded = 0;
    g_playing = 0;
    g_paused = 0;
    g_loop = 0;
    g_path[0] = 0;
    memset(&g_av, 0, sizeof(g_av));

    rc.left = 0;
    rc.top = 0;
    rc.right = PL_W;
    rc.bottom = PL_H;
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
    g_wnd = CreateWindowExA(0, PL_CLASS, "LegacyShot Player",
                            WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, w, h,
                            owner, NULL, hinst, NULL);
    if (g_wnd == NULL) {
        return;
    }

    g_bar = CreateWindowExA(0, "msctls_progress32", "", WS_CHILD | WS_VISIBLE,
                            12, PL_BAR_Y, PL_W - 24, 16, g_wnd,
                            (HMENU)(UINT_PTR)ID_BAR, hinst, NULL);
    make_button("Play", 12, 62, ID_PLAY);
    make_button("Pause", 78, 62, ID_PAUSE);
    make_button("Stop", 144, 62, ID_STOP);
    make_button("Previous", 210, 62, ID_PREV);
    make_button("Next", 276, 62, ID_NEXT);
    make_button("Backward 5s", 342, 70, ID_BACK);
    make_button("Onward 5s", 416, 70, ID_FWD);
    ctl = CreateWindowExA(0, "BUTTON", "Loop",
                          WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                          492, PL_BTN_Y + 5, 110, 20, g_wnd,
                          (HMENU)(UINT_PTR)ID_LOOP, NULL, NULL);
    if (ctl != NULL) {
        SendMessageA(ctl, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
                     0);
    }
    g_pause = GetDlgItem(g_wnd, ID_PAUSE);

    for (i = ID_PLAY; i <= ID_FWD; ++i) {
        ctl = GetDlgItem(g_wnd, i);
        if (ctl != NULL) {
            EnableWindow(ctl, FALSE);
        }
    }

    if (filelist_path(&g_list, g_path, (int)sizeof(g_path))) {
        load_file(g_path);
    }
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
    stop_playback();
    avip_close(&g_av);
    if (owner != NULL) {
        EnableWindow(owner, TRUE);
        SetActiveWindow(owner);
    }
}
