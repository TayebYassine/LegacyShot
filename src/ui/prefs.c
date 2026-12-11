/* Preferences dialog with a tab control and three pages. */
#include "ui/prefs.h"

#include <windows.h>

#include <shlobj.h>

#include "core/app.h"
#include "core/autostart.h"
#include "core/codec.h"
#include "core/hotkeys.h"
#include "core/settings.h"
#include "ui/cc.h"
#include "util/strnum.h"

#define PP_CLASS "LegacyShotPrefs"

#define ID_TAB 100
#define ID_DEFAULT 200
#define ID_APPLY 201
#define ID_CANCEL 202

#define ID_START 300
#define ID_HOTKEY 301
#define ID_STATUS 320

#define ID_FOLDER 400
#define ID_BROWSE 401
#define ID_PATTERN 402
#define ID_FORMAT 403
#define ID_BMPCOL 404
#define ID_PNGCOL 405
#define ID_PNGLEVEL 406
#define ID_JPEGQ 407
#define ID_GRAY 408
#define ID_DITHER 409
#define ID_COPYIMG 410
#define ID_COPYPATH 411
#define ID_CURSOR 412
#define ID_SOUND 413
#define ID_OPENFOLDER 414
#define ID_DELAY 415

#define ID_RFOLDER 500
#define ID_RBROWSE 501
#define ID_RFORMAT 502
#define ID_RCODEC 503
#define ID_RQUALITY 504
#define ID_RFPS 505
#define ID_RSCALE 506
#define ID_RSPLIT 507
#define ID_RCURSOR 508
#define ID_RBALLOON 509

#define PP_WIDTH 470
#define PP_HEIGHT 365

static struct ls_settings* g_out;
static struct ls_settings g_work;
static HWND g_dlg;
static HWND g_tab;
static HWND g_status;
static HWND g_owner;
static HWND g_ctl[3][40];
static int g_n[3];
static int g_page;

static int bmp_depths[4] = {24, 8, 4, 1};
static int scales[3] = {100, 75, 50};

static HWND mk(int page, const char* cls, const char* text, DWORD style, int x,
               int y, int w, int h, int id) {
    HWND ctl;
    HFONT font;

    ctl = CreateWindowExA(0, cls, text, WS_CHILD | style, x, y, w, h, g_dlg,
                          (HMENU)(UINT_PTR)id, NULL, NULL);
    if (ctl != NULL) {
        font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        if (font != NULL) {
            SendMessageA(ctl, WM_SETFONT, (WPARAM)font, 0);
        }
        if (page >= 0 && g_n[page] < 40) {
            g_ctl[page][g_n[page]++] = ctl;
        }
    }
    return ctl;
}

static HWND mk_label(int page, const char* text, int x, int y, int w) {
    return mk(page, "STATIC", text, SS_LEFT, x, y, w, 16, 0);
}

static HWND mk_edit(int page, int x, int y, int w, int id) {
    return mk(page, "EDIT", "", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, x, y,
              w, 20, id);
}

static HWND mk_check(int page, const char* text, int x, int y, int w, int id) {
    return mk(page, "BUTTON", text, BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, 18,
              id);
}

static HWND mk_combo(int page, int x, int y, int w, int h, int id) {
    return mk(page, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
              x, y, w, h, id);
}

static void combo_add(HWND combo, const char* text) {
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)text);
}

static void create_general(void) {
    int i;
    HWND hk;

    mk_check(0, "Start LegacyShot with Windows", 20, 52, 300, ID_START);
    mk_label(0, "Hotkeys:", 20, 80, 200);
    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        mk_label(0, hotkey_name(i), 24, 100 + i * 20, 130);
        hk = mk(0, "msctls_hotkey32", "", WS_BORDER | WS_TABSTOP, 160,
                98 + i * 20, 130, 20, ID_HOTKEY + i);
        if (hk != NULL) {
            SendMessageA(
                hk, LS_HKM_SETRULES,
                LS_HKCOMB_NONE | LS_HKCOMB_S | LS_HKCOMB_C | LS_HKCOMB_A,
                MAKELPARAM(LS_HOTKEYF_CONTROL | LS_HOTKEYF_SHIFT, 0));
        }
    }
    g_status = mk(0, "STATIC", "", SS_LEFT, 20, 240, 420, 32, ID_STATUS);
}

static void create_screenshot(void) {
    HWND combo;

    mk_label(1, "Folder:", 20, 54, 60);
    mk_edit(1, 85, 50, 218, ID_FOLDER);
    mk(1, "BUTTON", "Browse", BS_PUSHBUTTON | WS_TABSTOP, 310, 50, 60, 22,
       ID_BROWSE);

    mk_label(1, "Name pattern:", 20, 80, 100);
    mk_edit(1, 120, 76, 120, ID_PATTERN);

    mk_label(1, "Format:", 20, 106, 100);
    combo = mk_combo(1, 120, 102, 120, 200, ID_FORMAT);
    combo_add(combo, "BMP");
    combo_add(combo, "PNG");
    combo_add(combo, "GIF");
    combo_add(combo, "JPEG");

    mk_label(1, "BMP colors:", 20, 132, 100);
    combo = mk_combo(1, 120, 128, 120, 150, ID_BMPCOL);
    combo_add(combo, "24-bit");
    combo_add(combo, "256 colors");
    combo_add(combo, "16 colors");
    combo_add(combo, "2 colors");

    mk_label(1, "PNG colors:", 20, 158, 100);
    combo = mk_combo(1, 120, 154, 120, 120, ID_PNGCOL);
    combo_add(combo, "24-bit");
    combo_add(combo, "256 colors");

    mk_label(1, "PNG level 0-9:", 20, 184, 120);
    mk_edit(1, 140, 180, 40, ID_PNGLEVEL);

    mk_label(1, "JPEG quality 1-100:", 20, 210, 120);
    mk_edit(1, 160, 206, 40, ID_JPEGQ);

    mk_label(1, "Delay 0-10 s:", 20, 242, 120);
    mk_edit(1, 140, 238, 40, ID_DELAY);

    /* Start below the folder row, or the boxes cover the Browse button. */
    mk_check(1, "Grayscale JPEG", 250, 80, 205, ID_GRAY);
    mk_check(1, "Dither palettes", 250, 102, 205, ID_DITHER);
    mk_check(1, "Copy image to clipboard", 250, 124, 205, ID_COPYIMG);
    mk_check(1, "Copy file path to clipboard", 250, 146, 205, ID_COPYPATH);
    mk_check(1, "Include mouse cursor", 250, 168, 205, ID_CURSOR);
    mk_check(1, "Play sound", 250, 190, 205, ID_SOUND);
    mk_check(1, "Open folder after saving", 250, 212, 205, ID_OPENFOLDER);
}

static void codec_add_all(HWND combo) {
    int i;

    for (i = 0; i < codec_count(); ++i) {
        combo_add(combo, codec_name(i));
    }
}

static void create_record(void) {
    HWND combo;

    mk_label(2, "Folder:", 20, 54, 60);
    mk_edit(2, 85, 50, 218, ID_RFOLDER);
    mk(2, "BUTTON", "Browse", BS_PUSHBUTTON | WS_TABSTOP, 310, 50, 60, 22,
       ID_RBROWSE);

    mk_label(2, "Format:", 20, 80, 100);
    combo = mk_combo(2, 120, 76, 110, 100, ID_RFORMAT);
    combo_add(combo, "AVI");

    mk_label(2, "Codec:", 20, 106, 100);
    combo = mk_combo(2, 120, 102, 190, 140, ID_RCODEC);
    combo_add(combo, "Full frames (uncompressed)");
    codec_add_all(combo);

    mk_label(2, "Quality 0-100:", 20, 132, 120);
    mk_edit(2, 140, 128, 40, ID_RQUALITY);

    mk_label(2, "FPS 1-30:", 20, 158, 120);
    mk_edit(2, 140, 154, 40, ID_RFPS);

    mk_label(2, "Scale:", 20, 184, 60);
    combo = mk_combo(2, 80, 180, 90, 120, ID_RSCALE);
    combo_add(combo, "100%");
    combo_add(combo, "75%");
    combo_add(combo, "50%");

    mk_label(2, "Split size MB:", 20, 210, 120);
    mk_edit(2, 140, 206, 50, ID_RSPLIT);

    mk_check(2, "Include mouse cursor", 250, 146, 205, ID_RCURSOR);
    mk_check(2, "Hide tray balloon", 250, 168, 205, ID_RBALLOON);
}

static void show_page(int page) {
    int p;
    int i;

    for (p = 0; p < 3; ++p) {
        for (i = 0; i < g_n[p]; ++i) {
            ShowWindow(g_ctl[p][i], p == page ? SW_SHOW : SW_HIDE);
        }
    }
    g_page = page;
}

static void set_check(HWND dlg, int id, int value) {
    HWND ctl;

    ctl = GetDlgItem(dlg, id);
    if (ctl != NULL) {
        SendMessageA(ctl, BM_SETCHECK, value ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}

static int get_check(HWND dlg, int id) {
    HWND ctl;

    ctl = GetDlgItem(dlg, id);
    if (ctl == NULL) {
        return 0;
    }
    return SendMessageA(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

static void set_text(HWND dlg, int id, const char* text) {
    SetDlgItemTextA(dlg, id, text);
}

static void set_int(HWND dlg, int id, int value) {
    char buf[32];

    int_to_str(value, buf, (int)sizeof(buf));
    SetDlgItemTextA(dlg, id, buf);
}

static int get_int(HWND dlg, int id, int fallback, int low, int high) {
    char buf[32];
    int value;

    buf[0] = 0;
    GetDlgItemTextA(dlg, id, buf, (int)sizeof(buf));
    value = str_to_int(buf, fallback);
    if (value < low) {
        value = low;
    }
    if (value > high) {
        value = high;
    }
    return value;
}

static void load_general(const struct ls_settings* s) {
    int i;
    HWND hk;

    set_check(g_dlg, ID_START, s->start_with_windows);
    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        hk = GetDlgItem(g_dlg, ID_HOTKEY + i);
        if (hk != NULL) {
            SendMessageA(hk, LS_HKM_SETHOTKEY,
                         (WPARAM)hotkey_to_control(s->hotkeys[i]), 0);
        }
    }
}

static void load_screenshot(const struct ls_settings* s) {
    int i;

    set_text(g_dlg, ID_FOLDER, s->output_folder);
    set_text(g_dlg, ID_PATTERN, s->name_pattern);
    SendMessageA(GetDlgItem(g_dlg, ID_FORMAT), CB_SETCURSEL, (WPARAM)s->format,
                 0);
    for (i = 0; i < 4; ++i) {
        if (bmp_depths[i] == s->bmp_depth) {
            SendMessageA(GetDlgItem(g_dlg, ID_BMPCOL), CB_SETCURSEL, (WPARAM)i,
                         0);
        }
    }
    SendMessageA(GetDlgItem(g_dlg, ID_PNGCOL), CB_SETCURSEL,
                 (WPARAM)(s->png_depth >= 24 ? 0 : 1), 0);
    set_int(g_dlg, ID_PNGLEVEL, s->png_level);
    set_int(g_dlg, ID_JPEGQ, s->jpeg_quality);
    set_int(g_dlg, ID_DELAY, s->capture_delay);
    set_check(g_dlg, ID_GRAY, s->jpeg_gray);
    set_check(g_dlg, ID_DITHER, s->dither);
    set_check(g_dlg, ID_COPYIMG, s->copy_image);
    set_check(g_dlg, ID_COPYPATH, s->copy_path);
    set_check(g_dlg, ID_CURSOR, s->include_cursor);
    set_check(g_dlg, ID_SOUND, s->play_sound);
    set_check(g_dlg, ID_OPENFOLDER, s->open_folder);
}

static void load_record(const struct ls_settings* s) {
    int sel;

    set_text(g_dlg, ID_RFOLDER, s->rec_folder);
    SendMessageA(GetDlgItem(g_dlg, ID_RFORMAT), CB_SETCURSEL, 0, 0);
    sel = s->rec_codec;
    if (sel < 0 || sel > codec_count()) {
        sel = 0;
    }
    SendMessageA(GetDlgItem(g_dlg, ID_RCODEC), CB_SETCURSEL, (WPARAM)sel, 0);
    set_int(g_dlg, ID_RQUALITY, s->rec_quality);
    set_int(g_dlg, ID_RFPS, s->rec_fps);
    SendMessageA(GetDlgItem(g_dlg, ID_RSCALE), CB_SETCURSEL,
                 (WPARAM)(s->rec_scale == 100  ? 0
                          : s->rec_scale == 75 ? 1
                                               : 2),
                 0);
    set_int(g_dlg, ID_RSPLIT, s->rec_split_mb);
    set_check(g_dlg, ID_RCURSOR, s->rec_cursor);
    set_check(g_dlg, ID_RBALLOON, s->rec_hide_balloon);
}

static void read_general(struct ls_settings* s) {
    int i;
    HWND hk;

    s->start_with_windows = get_check(g_dlg, ID_START);
    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        hk = GetDlgItem(g_dlg, ID_HOTKEY + i);
        if (hk != NULL) {
            LPARAM value;

            value = (LPARAM)SendMessageA(hk, LS_HKM_GETHOTKEY, 0, 0);
            s->hotkeys[i] = hotkey_from_control(value);
        }
    }
}

static void read_screenshot(struct ls_settings* s) {
    int index;

    GetDlgItemTextA(g_dlg, ID_FOLDER, s->output_folder, LS_FOLDER_MAX);
    GetDlgItemTextA(g_dlg, ID_PATTERN, s->name_pattern, LS_PATTERN_MAX);
    index = (int)SendMessageA(GetDlgItem(g_dlg, ID_FORMAT), CB_GETCURSEL, 0, 0);
    if (index >= 0 && index <= 3) {
        s->format = index;
    }
    index = (int)SendMessageA(GetDlgItem(g_dlg, ID_BMPCOL), CB_GETCURSEL, 0, 0);
    if (index >= 0 && index < 4) {
        s->bmp_depth = bmp_depths[index];
    }
    index = (int)SendMessageA(GetDlgItem(g_dlg, ID_PNGCOL), CB_GETCURSEL, 0, 0);
    s->png_depth = index == 1 ? 8 : 24;
    s->png_level = get_int(g_dlg, ID_PNGLEVEL, s->png_level, 0, 9);
    s->jpeg_quality = get_int(g_dlg, ID_JPEGQ, s->jpeg_quality, 1, 100);
    s->capture_delay = get_int(g_dlg, ID_DELAY, s->capture_delay, 0, 10);
    s->jpeg_gray = get_check(g_dlg, ID_GRAY);
    s->dither = get_check(g_dlg, ID_DITHER);
    s->copy_image = get_check(g_dlg, ID_COPYIMG);
    s->copy_path = get_check(g_dlg, ID_COPYPATH);
    s->include_cursor = get_check(g_dlg, ID_CURSOR);
    s->play_sound = get_check(g_dlg, ID_SOUND);
    s->open_folder = get_check(g_dlg, ID_OPENFOLDER);
}

static void read_record(struct ls_settings* s) {
    int index;

    GetDlgItemTextA(g_dlg, ID_RFOLDER, s->rec_folder, LS_FOLDER_MAX);
    s->rec_quality = get_int(g_dlg, ID_RQUALITY, s->rec_quality, 0, 100);
    s->rec_fps = get_int(g_dlg, ID_RFPS, s->rec_fps, 1, 30);
    index = (int)SendMessageA(GetDlgItem(g_dlg, ID_RSCALE), CB_GETCURSEL, 0, 0);
    if (index >= 0 && index < 3) {
        s->rec_scale = scales[index];
    }
    index = (int)SendMessageA(GetDlgItem(g_dlg, ID_RCODEC), CB_GETCURSEL, 0, 0);
    if (index >= 0 && index <= codec_count()) {
        s->rec_codec = index;
    }
    s->rec_split_mb = get_int(g_dlg, ID_RSPLIT, s->rec_split_mb, 1, 1800);
    s->rec_cursor = get_check(g_dlg, ID_RCURSOR);
    s->rec_hide_balloon = get_check(g_dlg, ID_RBALLOON);
}

static void show_hotkey_status(DWORD mask) {
    char buf[300];
    char key[80];
    int i;

    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        if ((mask & ((DWORD)1 << i)) != 0) {
            hotkey_text(g_work.hotkeys[i], key, (int)sizeof(key));
            wsprintfA(buf, "Hotkey failed: %s uses %s. Pick another key.",
                      hotkey_name(i), key);
            SetWindowTextA(g_status, buf);
            MessageBoxA(g_dlg, buf, "LegacyShot", MB_OK | MB_ICONWARNING);
            return;
        }
    }
    SetWindowTextA(g_status, "");
}

static void do_apply(void) {
    DWORD mask;

    read_general(&g_work);
    read_screenshot(&g_work);
    read_record(&g_work);

    settings_save(&g_work);
    *g_out = g_work;
    if (g_work.start_with_windows) {
        autostart_enable();
    } else {
        autostart_disable();
    }
    hotkeys_register_all(g_owner, g_work.hotkeys, &mask);
    show_hotkey_status(mask);
}

static void do_default(void) {
    struct ls_settings d;

    if (MessageBoxA(g_dlg, "Reset this tab to the default values?",
                    "LegacyShot", MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    settings_defaults(&d);
    if (g_page == 0) {
        load_general(&d);
    } else if (g_page == 1) {
        load_screenshot(&d);
    } else {
        load_record(&d);
    }
    SetWindowTextA(g_status, "Defaults are not saved yet. Press Apply.");
}

static void browse_folder(int id) {
    BROWSEINFOA bi;
    LPITEMIDLIST pidl;
    char path[260];

    path[0] = 0;
    GetDlgItemTextA(g_dlg, id, path, (int)sizeof(path));
    bi.hwndOwner = g_dlg;
    bi.pidlRoot = NULL;
    bi.pszDisplayName = path;
    bi.lpszTitle = "Select a folder";
    bi.ulFlags = BIF_RETURNONLYFSDIRS;
    bi.lpfn = NULL;
    bi.lParam = 0;
    bi.iImage = 0;
    pidl = SHBrowseForFolderA(&bi);
    if (pidl == NULL) {
        return;
    }
    if (SHGetPathFromIDListA(pidl, path)) {
        SetDlgItemTextA(g_dlg, id, path);
    }
    CoTaskMemFree(pidl);
}

static LRESULT CALLBACK prefs_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                   LPARAM lparam) {
    NMHDR* nm;
    int sel;

    switch (msg) {
        case WM_COMMAND:
            switch (LOWORD(wparam)) {
                case ID_APPLY:
                    do_apply();
                    return 0;
                case ID_DEFAULT:
                    do_default();
                    return 0;
                case ID_CANCEL:
                case IDCANCEL:
                    DestroyWindow(hwnd);
                    return 0;
                case ID_BROWSE:
                    browse_folder(ID_FOLDER);
                    return 0;
                case ID_RBROWSE:
                    browse_folder(ID_RFOLDER);
                    return 0;
                default:
                    break;
            }
            return 0;
        case WM_NOTIFY:
            nm = (NMHDR*)lparam;
            if (nm->idFrom == ID_TAB && nm->code == LS_TCN_SELCHANGE) {
                sel = (int)SendMessageA(g_tab, LS_TCM_GETCURSEL, 0, 0);
                if (sel >= 0 && sel < 3) {
                    show_page(sel);
                }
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
    wc.lpfnWndProc = prefs_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = NULL;
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = PP_CLASS;
    if (RegisterClassA(&wc)) {
        return 1;
    }
    return GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

static void add_tab(int index, const char* text) {
    LS_TCITEMA item;

    item.mask = LS_TCIF_TEXT;
    item.dwState = 0;
    item.dwStateMask = 0;
    item.pszText = (char*)text;
    item.cchTextMax = lstrlenA(text) + 1;
    item.iImage = 0;
    item.lParam = 0;
    SendMessageA(g_tab, LS_TCM_INSERTITEMA, (WPARAM)index, (LPARAM)&item);
}

static void center_window(HWND hwnd) {
    int x;
    int y;

    x = (GetSystemMetrics(SM_CXSCREEN) - PP_WIDTH) / 2;
    y = (GetSystemMetrics(SM_CYSCREEN) - PP_HEIGHT) / 2;
    if (x < 0) {
        x = 0;
    }
    if (y < 0) {
        y = 0;
    }
    SetWindowPos(hwnd, NULL, x, y, PP_WIDTH, PP_HEIGHT,
                 SWP_NOZORDER | SWP_NOACTIVATE);
}

void prefs_show(HWND owner, struct ls_settings* s) {
    HINSTANCE hinst;
    MSG msg;
    int i;

    hinst = GetModuleHandleA(NULL);
    if (!register_class(hinst)) {
        return;
    }
    g_out = s;
    g_work = *s;
    g_owner = owner;
    for (i = 0; i < 3; ++i) {
        g_n[i] = 0;
    }
    g_dlg = CreateWindowExA(0, PP_CLASS, "LegacyShot Preferences",
                            WS_POPUP | WS_CAPTION | WS_SYSMENU, 0, 0, PP_WIDTH,
                            PP_HEIGHT, owner, NULL, hinst, NULL);
    if (g_dlg == NULL) {
        return;
    }

    /* WS_CLIPSIBLINGS stops the tab from painting over the page controls. */
    g_tab = CreateWindowExA(
        0, "SysTabControl32", "",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS, 10, 10, 446, 300,
        g_dlg, (HMENU)(UINT_PTR)ID_TAB, hinst, NULL);
    if (g_tab == NULL) {
        DestroyWindow(g_dlg);
        return;
    }
    add_tab(0, "General");
    add_tab(1, "Screenshot");
    add_tab(2, "Record");

    create_general();
    create_screenshot();
    create_record();
    mk(-1, "BUTTON", "Default", BS_PUSHBUTTON | WS_TABSTOP, 20, 322, 80, 26,
       ID_DEFAULT);
    mk(-1, "BUTTON", "Apply", BS_DEFPUSHBUTTON | WS_TABSTOP, 280, 322, 70, 26,
       ID_APPLY);
    mk(-1, "BUTTON", "Cancel", BS_PUSHBUTTON | WS_TABSTOP, 360, 322, 80, 26,
       ID_CANCEL);

    load_general(&g_work);
    load_screenshot(&g_work);
    load_record(&g_work);
    show_page(0);
    SendMessageA(g_tab, LS_TCM_SETCURSEL, 0, 0);

    center_window(g_dlg);
    if (owner != NULL) {
        EnableWindow(owner, FALSE);
    }
    ShowWindow(g_dlg, SW_SHOWNORMAL);
    SetFocus(g_dlg);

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
}
