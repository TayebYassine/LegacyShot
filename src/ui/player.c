/* AVI player. One timer moves the frames. DrawDib draws them. */
#include "ui/player.h"

#include <string.h>

#include <windows.h>

#include "media/avip.h"
#include "media/avap.h"
#include "util/filelist.h"

#define PL_CLASS "LegacyShotPlayer"
#define PL_W 700
#define PL_H 470

/* Smallest client area that still holds the button row. */
#define PL_MIN_W 540
#define PL_MIN_H 260
#define PL_BTN_H 28
#define PL_BTN_GAP 6
#define PL_BTN_ROW 500
#define PL_BAR_H 20
#define PL_TIMER 1
#define LS_VOL_STEP 5

#define PL_STYLE                                                            \
    (WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN | WS_THICKFRAME | \
     WS_MINIMIZEBOX | WS_MAXIMIZEBOX)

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
#define ID_TIME 1211
#define ID_VOL 1212

#define LS_TBM_GETPOS (WM_USER)
#define LS_TBM_SETPOS (WM_USER + 5)
#define LS_TBM_SETRANGE (WM_USER + 6)
#define LS_TBS_HORZ 0x0000
#define LS_TBS_NOTICKS 0x0010

#define LS_TB_THUMBPOSITION 4
#define LS_TB_THUMBTRACK 5
#define LS_TB_ENDTRACK 8

static const char* const g_exts[1] = {".avi"};

static HWND g_wnd;
static HWND g_owner;
static HWND g_bar;
static HWND g_time;
static HWND g_play;
static HWND g_pause;
static HWND g_stop;
static HWND g_prev;
static HWND g_next;
static HWND g_vol;
static HWND g_vollbl;
static HWND g_back;
static HWND g_fwd;
static struct ls_avip g_av;
static struct ls_avap g_ap;
static struct ls_filelist g_list;
static char g_path[400];
static int g_loaded;
static int g_playing;
static int g_paused;
static int g_loop;
static int g_volume = 100;
static int g_pw;
static int g_ph;
static int g_seeking;
static int g_seek_playing;

/* Show the file name and the state in the title. */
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

/* The position and the length, as m:ss / m:ss. */
static void update_time(void) {
    char text[40];
    int pos;
    int total;

    pos = 0;
    total = 0;
    if (g_loaded && g_av.fps > 0 && g_av.frames > 0) {
        pos = g_av.cur / g_av.fps;
        total = (g_av.frames - 1) / g_av.fps + 1;
    }
    wsprintfA(text, "%d:%02d / %d:%02d", pos / 60, pos % 60, total / 60,
              total % 60);
    if (g_time != NULL) {
        SetWindowTextA(g_time, text);
    }
}

/* Update the position bar and the time text. Leave the bar alone while the
   user drags it. */
static void update_pos(void) {
    if (g_bar != NULL && !g_seeking) {
        SendMessageA(g_bar, LS_TBM_SETPOS, TRUE, (LPARAM)g_av.cur);
    }
    update_time();
}

/* Play shows only when stopped. Stop shows only when playing. */
static void update_states(void) {
    EnableWindow(g_play, g_loaded && !g_playing);
    EnableWindow(g_stop, g_loaded && g_playing);
    EnableWindow(g_pause, g_loaded && g_playing);
    EnableWindow(g_prev, g_list.cur > 0);
    EnableWindow(g_next, g_list.count > 0 && g_list.cur < g_list.count - 1);
}

/* Height of the picture area: the window minus the bar row and the buttons. */
static int video_h(void) {
    int h;

    h = g_ph - (PL_BTN_H + 4) - (PL_BAR_H + 8) - 8;
    if (h < 60) {
        h = 60;
    }
    return h;
}

/* Compute where the picture goes in the window. */
static void video_rect(RECT* rc) {
    rc->left = 0;
    rc->top = 0;
    rc->right = g_pw;
    rc->bottom = video_h();
}

/* Draw the current frame with letterbox. */
static void draw_video(HDC hdc) {
    int w;
    int h;
    int x;
    int y;
    int sw;
    int sh;

    if (!g_loaded || g_av.width <= 0 || g_av.height <= 0) {
        return;
    }
    sw = g_pw * 100 / g_av.width;
    sh = video_h() * 100 / g_av.height;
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
    x = (g_pw - w) / 2;
    y = (video_h() - h) / 2;
    avip_draw(&g_av, hdc, x, y, w, h);
}

/* Draw the frame on the window now, with no erase in between. This stops
   the video area from flashing black. */
static void redraw_video(void) {
    HDC dc;

    dc = GetDC(g_wnd);
    if (dc == NULL) {
        return;
    }
    draw_video(dc);
    ReleaseDC(g_wnd, dc);
}

/* Stop the sound and the frame timer. */
static void stop_playback(void) {
    g_seeking = 0;
    g_seek_playing = 0;
    KillTimer(g_wnd, PL_TIMER);
    avap_stop(&g_ap);
    g_playing = 0;
    g_paused = 0;
    if (g_pause != NULL) {
        SetWindowTextA(g_pause, "Pause");
    }
    update_states();
}

/* Open an AVI and show its first frame. */
static void load_file(const char* path) {
    stop_playback();
    avip_close(&g_av);
    avap_close(&g_ap);
    g_loaded = 0;
    if (g_vol != NULL) {
        EnableWindow(g_vol, FALSE);
    }
    if (!avip_open(&g_av, path)) {
        MessageBoxA(g_wnd, "This AVI file could not be opened.", "LegacyShot",
                    MB_OK | MB_ICONWARNING);
        update_states();
        InvalidateRect(g_wnd, NULL, FALSE);
        return;
    }
    lstrcpynA(g_path, path, (int)sizeof(g_path));
    g_loaded = 1;
    avap_open(&g_ap, path);
    avap_volume(&g_ap, g_volume);
    if (g_vol != NULL) {
        EnableWindow(g_vol, g_ap.has_audio);
    }
    SendMessageA(g_bar, LS_TBM_SETRANGE, TRUE,
                 MAKELPARAM(0, g_av.frames > 1 ? g_av.frames - 1 : 0));
    update_pos();
    update_title();
    EnableWindow(GetDlgItem(g_wnd, ID_BACK), TRUE);
    EnableWindow(GetDlgItem(g_wnd, ID_FWD), TRUE);
    update_states();
    redraw_video();
}

/* Load the next or previous file in the folder. */
static void move_file(int forward) {
    if (forward) {
        if (g_list.cur >= g_list.count - 1) {
            return;
        }
        filelist_next(&g_list);
    } else {
        if (g_list.cur <= 0) {
            return;
        }
        filelist_prev(&g_list);
    }
    if (filelist_path(&g_list, g_path, (int)sizeof(g_path))) {
        load_file(g_path);
    }
}

/* Start the frame timer at the file rate. */
static void start_timer(void) {
    int interval;

    interval = 1000 / (g_av.fps > 0 ? g_av.fps : 10);
    if (interval < 10) {
        interval = 10;
    }
    SetTimer(g_wnd, PL_TIMER, (UINT)interval, NULL);
}

/* Start or continue playback. */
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
    avap_start(&g_ap, g_av.cur * 1000 / (g_av.fps > 0 ? g_av.fps : 10));
    SetWindowTextA(g_pause, "Pause");
    update_states();
}

/* Pause playback. */
static void do_pause(void) {
    if (!g_loaded || !g_playing) {
        return;
    }
    if (!g_paused) {
        KillTimer(g_wnd, PL_TIMER);
        avap_stop(&g_ap);
        g_paused = 1;
        SetWindowTextA(g_pause, "Resume");
    } else {
        g_paused = 0;
        start_timer();
        avap_start(&g_ap, g_av.cur * 1000 / (g_av.fps > 0 ? g_av.fps : 10));
        SetWindowTextA(g_pause, "Pause");
    }
    update_states();
}

/* Go back to the first frame. */
static void do_stop(void) {
    stop_playback();
    if (g_loaded && avip_read(&g_av, 0)) {
        update_pos();
        redraw_video();
    }
}

/* Move to the frame of a slider position. */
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
        if (g_playing && !g_paused) {
            avap_start(&g_ap, g_av.cur * 1000 / (g_av.fps > 0 ? g_av.fps : 10));
        }
    }
}

/* Advance one frame and draw it. */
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
    avap_pump(&g_ap, g_av.cur * 1000 / (g_av.fps > 0 ? g_av.fps : 10));
    update_pos();
    redraw_video();
}

/* Paint the picture area. */
static void paint_area(HDC hdc) {
    RECT rc;
    HBRUSH back;
    HBRUSH black;

    rc.left = 0;
    rc.top = 0;
    rc.right = g_pw;
    rc.bottom = g_ph;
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
    draw_video(hdc);
}

/* Create one player button. layout_player() moves it in place later. */
static void make_button(const char* text, int w, int id) {
    HWND ctl;

    ctl = CreateWindowExA(
        0, "BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, w, PL_BTN_H, g_wnd, (HMENU)(UINT_PTR)id, NULL, NULL);
    if (ctl != NULL) {
        SendMessageA(ctl, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
                     0);
    }
}

/* Move one button and return the x of the next one. */
static int place_btn(HWND ctl, int x, int y, int w) {
    if (ctl != NULL) {
        MoveWindow(ctl, x, y, w, PL_BTN_H, TRUE);
    }
    return x + w + PL_BTN_GAP;
}

/* Put the controls in place for the current window size. */
static void layout_player(void) {
    RECT rc;
    HWND ctl;
    int x;
    int y;
    int bar_w;

    if (g_wnd == NULL) {
        return;
    }
    GetClientRect(g_wnd, &rc);
    g_pw = (int)rc.right;
    g_ph = (int)rc.bottom;

    /* Bar row: time, position bar, "Vol" and the volume slider. */
    y = g_ph - (PL_BTN_H + 4) - (PL_BAR_H + 8);
    if (y < 30) {
        y = 30;
    }
    bar_w = g_pw - 230;
    if (bar_w < 80) {
        bar_w = 80;
    }
    if (g_time != NULL) {
        MoveWindow(g_time, 8, y + 2, 96, 16, TRUE);
    }
    if (g_bar != NULL) {
        MoveWindow(g_bar, 108, y, bar_w - 20, PL_BAR_H, TRUE);
    }
    if (g_vollbl != NULL) {
        MoveWindow(g_vollbl, g_pw - 134, y + 2, 26, 16, TRUE);
    }
    if (g_vol != NULL) {
        MoveWindow(g_vol, g_pw - 104, y, 96, PL_BAR_H, TRUE);
    }

    /* Button row, centred on the width. */
    x = (g_pw - PL_BTN_ROW) / 2;
    if (x < 8) {
        x = 8;
    }
    y = g_ph - PL_BTN_H - 4;
    if (y < 58) {
        y = 58;
    }
    x = place_btn(g_play, x, y, 54);
    x = place_btn(g_pause, x, y, 54);
    x = place_btn(g_stop, x, y, 54);
    x = place_btn(g_prev, x, y, 54);
    x = place_btn(g_next, x, y, 54);
    x = place_btn(g_back, x, y, 62);
    x = place_btn(g_fwd, x, y, 62);
    ctl = GetDlgItem(g_wnd, ID_LOOP);
    if (ctl != NULL) {
        MoveWindow(ctl, x, y + 4, 64, 20, TRUE);
    }
}

/* Fill the work area of the screen: the screen without the taskbar. */
static void work_area(RECT* wa) {
    wa->left = 0;
    wa->top = 0;
    wa->right = GetSystemMetrics(SM_CXSCREEN);
    wa->bottom = GetSystemMetrics(SM_CYSCREEN);
    SystemParametersInfoA(SPI_GETWORKAREA, 0, wa, 0);
}

/* Return the smallest window size that still holds the controls. */
static void min_size(int* w, int* h) {
    RECT rc;

    rc.left = 0;
    rc.top = 0;
    rc.right = PL_MIN_W;
    rc.bottom = PL_MIN_H;
    AdjustWindowRectEx(&rc, PL_STYLE, FALSE, 0);
    *w = (int)(rc.right - rc.left);
    *h = (int)(rc.bottom - rc.top);
}

/* Set the volume from 0 to 100. The slider and the sound follow. */
static void set_volume(int percent) {
    if (percent < 0) {
        percent = 0;
    }
    if (percent > 100) {
        percent = 100;
    }
    g_volume = percent;
    if (g_vol != NULL) {
        SendMessageA(g_vol, LS_TBM_SETPOS, TRUE, (LPARAM)g_volume);
    }
    avap_volume(&g_ap, g_volume);
}

/* Use a key here and return 1. IsDialogMessageA() takes the arrow keys for
   focus moves over the buttons, so the message loop asks this first. */
static int player_key(WPARAM vk) {
    int step;

    step = 5 * (g_av.fps > 0 ? g_av.fps : 10);
    switch (vk) {
        case VK_LEFT:
            seek_frames(-step);
            return 1;
        case VK_RIGHT:
            seek_frames(step);
            return 1;
        case VK_SPACE:
            if (g_playing) {
                do_pause();
            } else {
                do_play();
            }
            return 1;
        case VK_UP:
            set_volume(g_volume + LS_VOL_STEP);
            return 1;
        case VK_DOWN:
            set_volume(g_volume - LS_VOL_STEP);
            return 1;
        case VK_HOME:
            seek_frames(-g_av.frames);
            return 1;
        case VK_END:
            seek_frames(g_av.frames);
            return 1;
        default:
            break;
    }
    return 0;
}

/* The user took the position bar. Stop the timer for the drag. */
static void seek_begin(void) {
    if (g_seeking) {
        return;
    }
    g_seeking = 1;
    g_seek_playing = g_playing && !g_paused;
    if (g_seek_playing) {
        KillTimer(g_wnd, PL_TIMER);
        avap_stop(&g_ap);
    }
}

/* Jump to the place the bar shows, and play on when it played. */
static void seek_to_bar(void) {
    int pos;
    int restart;

    if (!g_loaded || g_bar == NULL) {
        return;
    }
    restart = g_seeking && g_seek_playing;
    g_seeking = 0;
    pos = (int)SendMessageA(g_bar, LS_TBM_GETPOS, 0, 0);
    seek_frames(pos - g_av.cur);
    if (restart) {
        start_timer();
        avap_start(&g_ap, g_av.cur * 1000 / (g_av.fps > 0 ? g_av.fps : 10));
    }
    g_seek_playing = 0;
}

/* Window procedure of the player. */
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
        case WM_HSCROLL:
            if ((HWND)lparam == g_vol) {
                set_volume((int)SendMessageA(g_vol, LS_TBM_GETPOS, 0, 0));
            } else if ((HWND)lparam == g_bar) {
                if (LOWORD(wparam) == LS_TB_THUMBTRACK) {
                    seek_begin();
                } else {
                    seek_to_bar();
                }
            }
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
            work_area(&wa);
            mm->ptMaxSize.x = (LONG)(wa.right - wa.left);
            mm->ptMaxSize.y = (LONG)(wa.bottom - wa.top);
            mm->ptMaxPosition.x = (LONG)wa.left;
            mm->ptMaxPosition.y = (LONG)wa.top;
            return 0;
        }
        case WM_SIZE:
            /* The first WM_SIZE comes before the controls exist. */
            if (wparam != SIZE_MINIMIZED && g_time != NULL) {
                layout_player();
                InvalidateRect(hwnd, NULL, FALSE);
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
        case WM_DESTROY:
            /* Stop the sound and the frame timer while the window still
               exists, not after it is gone. */
            stop_playback();
            return 0;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* Register the player window class. */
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

/* Open the player window. */
void player_show(HWND owner, const char* path) {
    HINSTANCE hinst;
    MSG msg;
    RECT rc;
    RECT wa;
    HWND ctl;
    int i;
    int w;
    int h;
    int x;
    int y;
    int cw;
    int ch;
    int mw;
    int mh;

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
    memset(&g_ap, 0, sizeof(g_ap));

    /* The default size must fit the screen of this computer. A 640x480
       screen gets a window smaller than 700x470. */
    work_area(&wa);
    cw = PL_W;
    ch = PL_H;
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
    AdjustWindowRectEx(&rc, PL_STYLE, FALSE, 0);
    w = (int)(rc.right - rc.left);
    h = (int)(rc.bottom - rc.top);
    if (w < mw) {
        w = mw;
    }
    if (h < mh) {
        h = mh;
    }
    x = (int)wa.left + ((int)(wa.right - wa.left) - w) / 2;
    y = (int)wa.top + ((int)(wa.bottom - wa.top) - h) / 2;
    if (x < (int)wa.left) {
        x = (int)wa.left;
    }
    if (y < (int)wa.top) {
        y = (int)wa.top;
    }
    /* WS_EX_APPWINDOW gives a minimized player a taskbar button. */
    g_wnd = CreateWindowExA(WS_EX_APPWINDOW, PL_CLASS, "LegacyShot Player",
                            PL_STYLE, x, y, w, h, owner, NULL, hinst, NULL);
    if (g_wnd == NULL) {
        return;
    }

    g_time = CreateWindowExA(0, "STATIC", "0:00 / 0:00",
                             WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 96, 16,
                             g_wnd, NULL, hinst, NULL);
    if (g_time != NULL) {
        SendMessageA(g_time, WM_SETFONT,
                     (WPARAM)GetStockObject(DEFAULT_GUI_FONT), 0);
    }
    /* A trackbar holds the position, so the user can drag it. A progress
       bar cannot be dragged. */
    g_bar = CreateWindowExA(
        0, "msctls_trackbar32", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LS_TBS_HORZ | LS_TBS_NOTICKS, 0, 0,
        100, PL_BAR_H, g_wnd, (HMENU)(UINT_PTR)ID_BAR, hinst, NULL);
    make_button("Play", 54, ID_PLAY);
    make_button("Pause", 54, ID_PAUSE);
    make_button("Stop", 54, ID_STOP);
    make_button("Previous", 54, ID_PREV);
    make_button("Next", 54, ID_NEXT);
    make_button("Backward 5s", 62, ID_BACK);
    make_button("Onward 5s", 62, ID_FWD);
    ctl =
        CreateWindowExA(0, "BUTTON", "Loop",
                        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0,
                        0, 64, 20, g_wnd, (HMENU)(UINT_PTR)ID_LOOP, NULL, NULL);
    if (ctl != NULL) {
        SendMessageA(ctl, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
                     0);
    }
    g_vollbl =
        CreateWindowExA(0, "STATIC", "Vol", WS_CHILD | WS_VISIBLE | SS_LEFT, 0,
                        0, 26, 16, g_wnd, NULL, hinst, NULL);
    if (g_vollbl != NULL) {
        SendMessageA(g_vollbl, WM_SETFONT,
                     (WPARAM)GetStockObject(DEFAULT_GUI_FONT), 0);
    }
    /* The slider is off until a file with a sound stream loads. */
    g_vol = CreateWindowExA(
        0, "msctls_trackbar32", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | LS_TBS_HORZ | LS_TBS_NOTICKS, 0, 0,
        96, PL_BAR_H, g_wnd, (HMENU)(UINT_PTR)ID_VOL, hinst, NULL);
    if (g_vol != NULL) {
        SendMessageA(g_vol, LS_TBM_SETRANGE, TRUE, MAKELONG(0, 100));
        SendMessageA(g_vol, LS_TBM_SETPOS, TRUE, (LPARAM)g_volume);
        EnableWindow(g_vol, FALSE);
    }
    g_play = GetDlgItem(g_wnd, ID_PLAY);
    g_pause = GetDlgItem(g_wnd, ID_PAUSE);
    g_stop = GetDlgItem(g_wnd, ID_STOP);
    g_prev = GetDlgItem(g_wnd, ID_PREV);
    g_next = GetDlgItem(g_wnd, ID_NEXT);
    g_back = GetDlgItem(g_wnd, ID_BACK);
    g_fwd = GetDlgItem(g_wnd, ID_FWD);

    for (i = ID_PLAY; i <= ID_FWD; ++i) {
        ctl = GetDlgItem(g_wnd, i);
        if (ctl != NULL) {
            EnableWindow(ctl, FALSE);
        }
    }

    layout_player();
    if (filelist_path(&g_list, g_path, (int)sizeof(g_path))) {
        load_file(g_path);
    }
    if (owner != NULL) {
        EnableWindow(owner, FALSE);
    }
    ShowWindow(g_wnd, SW_SHOWNORMAL);
    SetFocus(g_wnd);

    while (IsWindow(g_wnd)) {
        int delta;

        if (GetMessageA(&msg, NULL, 0, 0) <= 0) {
            if (msg.message == WM_QUIT) {
                PostQuitMessage((int)msg.wParam);
            }
            break;
        }
        if (msg.message == WM_MOUSEWHEEL) {
            /* The wheel sets the volume. It goes to the window with the
               focus, often a button, so catch it here. */
            delta = GET_WHEEL_DELTA_WPARAM(msg.wParam);
            if (g_loaded && g_ap.has_audio) {
                set_volume(g_volume + (delta > 0 ? LS_VOL_STEP : -LS_VOL_STEP));
            }
            continue;
        }
        if (msg.message == WM_KEYDOWN && player_key(msg.wParam)) {
            continue;
        }
        if (!IsDialogMessageA(g_wnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    g_bar = NULL;
    g_time = NULL;
    g_play = NULL;
    g_pause = NULL;
    g_stop = NULL;
    g_prev = NULL;
    g_next = NULL;
    g_vol = NULL;
    g_vollbl = NULL;
    g_back = NULL;
    g_fwd = NULL;
    stop_playback();
    avap_close(&g_ap);
    avip_close(&g_av);
    if (owner != NULL) {
        EnableWindow(owner, TRUE);
        SetActiveWindow(owner);
    }
}
