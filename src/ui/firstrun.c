/* First run setup. The user picks a profile for this computer and the
   program copies the matching values into the settings. */
#include "ui/firstrun.h"

#include <string.h>

#include <windows.h>

#include "platform/platform.h"
#include "util/registry.h"

#define FR_CLASS "LegacyShotFirstRun"
#define FR_ID_COMBO 200
#define FR_ID_DONE 201
#define FR_ID_TEXT 202
#define FR_ID_DESC 203

#define FR_W 460
#define FR_H 250

#define FR_MIN 0
#define FR_DEF 1
#define FR_MAX 2
#define FR_AUTO 3

static HWND g_dlg;
static HWND g_combo;
static struct ls_settings* g_out;
static int g_result;

static const char* g_names[4] = {"Minimized", "Default", "Maximized",
                                 "Let LegacyShot choose"};

static const char* g_desc[4] = {
    "Minimal configuration for your system, but the output for screenshots "
    "and videos is poor quality.",
    "Recommended configuration for your system; screenshots and videos are of "
    "good enough quality, from Windows 95 up to XP.",
    "High-quality screenshots and videos. Just don't fry your computer, "
    "though.",
    "Setup will try to configure LegacyShot settings depending on your "
    "hardware; "
    "Your RAM, storage, CPU type, etc."};

/* Set the small and cheap values. */
static void profile_min(struct ls_settings* s) {
    s->format = LS_FORMAT_PNG;
    s->png_depth = 8;
    s->png_level = 9;
    s->bmp_depth = 24;
    s->jpeg_quality = 50;
    s->jpeg_gray = 1;
    s->dither = 1;
    s->rec_codec = 0;
    s->rec_quality = 40;
    s->rec_fps = 5;
    s->rec_scale = 50;
    s->rec_split_mb = 500;
}

/* Set the values that suit 95 up to XP. */
static void profile_default(struct ls_settings* s) {
    s->format = LS_FORMAT_PNG;
    s->png_depth = 24;
    s->png_level = 6;
    s->bmp_depth = 24;
    s->jpeg_quality = 85;
    s->jpeg_gray = 0;
    s->dither = 0;
    s->rec_codec = 0;
    s->rec_quality = 75;
    s->rec_fps = 10;
    s->rec_scale = 100;
    s->rec_split_mb = 1800;
}

/* Set the best values. */
static void profile_max(struct ls_settings* s) {
    s->format = LS_FORMAT_PNG;
    s->png_depth = 24;
    s->png_level = 1;
    s->bmp_depth = 24;
    s->jpeg_quality = 100;
    s->jpeg_gray = 0;
    s->dither = 0;
    s->rec_codec = 0;
    s->rec_quality = 100;
    s->rec_fps = 30;
    s->rec_scale = 100;
    s->rec_split_mb = 1800;
}

/* Total memory in MB. */
static int ram_mb(void) {
    MEMORYSTATUS ms;

    memset(&ms, 0, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatus(&ms);
    return (int)(ms.dwTotalPhys / (1024UL * 1024UL));
}

/* CPU speed in MHz from the registry, or 0 when the system hides it. */
static int cpu_mhz(void) {
    DWORD value;

    value = 0;
    if (reg_read_dword(HKEY_LOCAL_MACHINE,
                       "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                       "~MHz", &value)) {
        return (int)value;
    }
    return 0;
}

/* Colour depth of the screen, in bits for each pixel. */
static int screen_bpp(void) {
    HDC dc;
    int bits;

    dc = GetDC(NULL);
    if (dc == NULL) {
        return 8;
    }
    bits = GetDeviceCaps(dc, BITSPIXEL) * GetDeviceCaps(dc, PLANES);
    ReleaseDC(NULL, dc);
    return bits;
}

/* Pick a profile from the hardware. A weak machine gets less work. */
static void profile_auto(struct ls_settings* s) {
    int ram;
    int mhz;
    int bits;

    ram = ram_mb();
    mhz = cpu_mhz();
    bits = screen_bpp();

    profile_default(s);
    if (ram >= 256 && (mhz == 0 || mhz >= 800)) {
        s->png_level = 2;
        s->jpeg_quality = 95;
        s->rec_fps = 20;
        s->rec_quality = 90;
    } else if (ram >= 128 && mhz >= 500) {
        s->png_level = 4;
        s->jpeg_quality = 90;
        s->rec_fps = 15;
        s->rec_quality = 85;
    } else if (ram < 64 || (mhz != 0 && mhz < 200) || bits <= 8) {
        profile_min(s);
    }
}

/* Apply one profile to the settings. */
static void apply_profile(struct ls_settings* s, int choice) {
    switch (choice) {
        case FR_MIN:
            profile_min(s);
            break;
        case FR_MAX:
            profile_max(s);
            break;
        case FR_AUTO:
            profile_auto(s);
            break;
        default:
            profile_default(s);
            break;
    }
}

/* True for 95, 98, ME and NT 4. These systems record video slowly. */
static int os_is_old(void) {
    return platform_os()->major <= 4;
}

/* Warn about the Maximized choice on an old system. */
static void warn_max(void) {
    if (!os_is_old()) {
        return;
    }
    MessageBoxA(
        g_dlg,
        "WARNING: This might reduce your system's performance with a high "
        "chance\n"
        "of system crashing, and potentially damaging the hard disk.\n\n"
        "It is recommended not to use this option, especially on this Windows "
        "version.",
        "LegacyShot", MB_OK | MB_ICONWARNING);
}

/* Show the description of the chosen profile. */
static void update_desc(int choice) {
    HWND desc;

    if (choice < 0 || choice > FR_AUTO) {
        return;
    }
    desc = GetDlgItem(g_dlg, FR_ID_DESC);
    if (desc != NULL) {
        SetWindowTextA(desc, g_desc[choice]);
    }
}

/* Window procedure of the setup window. */
static LRESULT CALLBACK firstrun_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                      LPARAM lparam) {
    int sel;

    switch (msg) {
        case WM_COMMAND:
            switch (LOWORD(wparam)) {
                case FR_ID_DONE:
                    sel = (int)SendMessageA(g_combo, CB_GETCURSEL, 0, 0);
                    apply_profile(g_out, sel);
                    g_result = 1;
                    DestroyWindow(hwnd);
                    return 0;
                case FR_ID_COMBO:
                    if (HIWORD(wparam) == CBN_SELCHANGE) {
                        sel = (int)SendMessageA(g_combo, CB_GETCURSEL, 0, 0);
                        update_desc(sel);
                        if (sel == FR_MAX) {
                            warn_max();
                        }
                    }
                    return 0;
                default:
                    break;
            }
            return 0;
        case WM_CLOSE:
            g_result = 0;
            DestroyWindow(hwnd);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* Register the setup window class. */
static int register_class(HINSTANCE hinst) {
    WNDCLASSA wc;

    wc.style = 0;
    wc.lpfnWndProc = firstrun_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = FR_CLASS;
    if (RegisterClassA(&wc)) {
        return 1;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

/* Create one child control of the setup window. */
static HWND make_child(const char* cls, const char* text, DWORD style, int x,
                       int y, int w, int h, int id) {
    HWND child;
    HFONT font;

    child = CreateWindowExA(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y,
                            w, h, g_dlg, (HMENU)(UINT_PTR)id, NULL, NULL);
    font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    if (child != NULL && font != NULL) {
        SendMessageA(child, WM_SETFONT, (WPARAM)font, 0);
    }
    return child;
}

/* Put the window in the middle of the screen. */
static void center_window(HWND hwnd, int w, int h) {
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
    SetWindowPos(hwnd, HWND_TOP, x, y, w, h, SWP_NOACTIVATE);
}

/* Show the setup window and wait for Done or Close. */
int firstrun_show(HWND owner, struct ls_settings* s) {
    HINSTANCE hinst;
    MSG msg;
    RECT rc;
    int w;
    int h;

    hinst = GetModuleHandleA(NULL);
    if (!register_class(hinst)) {
        return 0;
    }

    g_out = s;
    g_result = 0;
    rc.left = 0;
    rc.top = 0;
    rc.right = FR_W;
    rc.bottom = FR_H;
    AdjustWindowRectEx(&rc, WS_POPUP | WS_CAPTION | WS_SYSMENU, FALSE, 0);
    w = rc.right - rc.left;
    h = rc.bottom - rc.top;

    g_dlg = CreateWindowExA(0, FR_CLASS, "LegacyShot Setup",
                            WS_POPUP | WS_CAPTION | WS_SYSMENU, 0, 0, w, h,
                            owner, NULL, hinst, NULL);
    if (g_dlg == NULL) {
        return 0;
    }

    make_child("STATIC",
               "Let's finish the remaining setup for LegacyShot.\r\n"
               "Select your best preference option for your system:",
               SS_LEFT, 16, 14, FR_W - 32, 40, FR_ID_TEXT);
    g_combo =
        make_child("COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                   16, 60, FR_W - 32, 150, FR_ID_COMBO);
    make_child("STATIC", "", SS_LEFT, 16, 96, FR_W - 32, 96, FR_ID_DESC);
    make_child("BUTTON", "Done", BS_DEFPUSHBUTTON | WS_TABSTOP, FR_W - 96,
               FR_H - 46, 80, 26, FR_ID_DONE);

    if (g_combo == NULL) {
        DestroyWindow(g_dlg);
        return 0;
    }
    {
        int i;

        for (i = 0; i < 4; ++i) {
            SendMessageA(g_combo, CB_ADDSTRING, 0, (LPARAM)g_names[i]);
        }
    }
    SendMessageA(g_combo, CB_SETCURSEL, FR_DEF, 0);
    update_desc(FR_DEF);

    center_window(g_dlg, w, h);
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
        if (!IsDialogMessageA(g_dlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    if (owner != NULL) {
        EnableWindow(owner, TRUE);
        SetActiveWindow(owner);
    }
    if (g_result) {
        settings_save(s);
    }
    return g_result;
}
