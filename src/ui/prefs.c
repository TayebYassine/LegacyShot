/* Preferences dialog with a tab control and three pages. */
#include "ui/prefs.h"

#include <string.h>

#include <windows.h>

#include <shlobj.h>

#include "app/app.h"
#include "app/autostart.h"
#include "media/codec.h"
#include "app/hotkeys.h"
#include "app/settings.h"
#include "ui/cc.h"
#include "util/strnum.h"

#define PP_CLASS "LegacyShotPrefs"

#define ID_TAB 100
#define ID_DEFAULT 200
#define ID_APPLY 201
#define ID_CLOSE 202

#define ID_START 300
#define ID_HOTKEY 301
#define ID_STATUS 320

#define ID_FOLDER 400
#define ID_BROWSE 401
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
#define ID_RSND 511
#define ID_RCOPYVID 512
#define ID_RCOPYPATH 513
#define ID_ROPENFOLDER 514
#define ID_RDELAY 510

#define PP_WIDTH 470
#define PP_HEIGHT 360

/* One grid for the page controls. Labels and fields use fixed columns. */
#define COL_LABEL 20
#define COL_LABEL_W 105
#define COL_FIELD 132
#define COL_FIELD_W 115
#define COL_NUM_W 60
#define COL_CHECK 258
#define COL_CHECK_W 197
#define ROW_TOP 50
#define ROW_STEP 28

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

typedef HRESULT(WINAPI* ls_theme_fn)(HWND, LPCWSTR, LPCWSTR);

static const WCHAR g_no_theme[1] = {0};

/* XP themes give the tab page a light colour. The labels then show as
   boxes. The classic page is flat, so every control matches. */
static void tab_classic_theme(HWND tab) {
    HMODULE lib;
    FARPROC proc;
    ls_theme_fn fn;

    fn = NULL;
    lib = LoadLibraryA("uxtheme.dll");
    if (lib == NULL) {
        return;
    }
    proc = GetProcAddress(lib, "SetWindowTheme");
    if (proc != NULL) {
        memcpy(&fn, &proc, sizeof(fn));
    }
    if (fn != NULL) {
        fn(tab, g_no_theme, g_no_theme);
    }
    /* The library stays loaded while the control exists. */
}

/* Create one child control and keep it in the page list. */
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

/* Create a static label. */
static HWND mk_label(int page, const char* text, int x, int y, int w) {
    return mk(page, "STATIC", text, SS_LEFT, x, y, w, 16, 0);
}

/* Labels sit two pixels lower, so the text lines up with the fields. */
static HWND mk_row_label(int page, const char* text, int y) {
    return mk_label(page, text, COL_LABEL, y + 2, COL_LABEL_W);
}

/* Create an edit field. */
static HWND mk_edit(int page, int x, int y, int w, int id) {
    return mk(page, "EDIT", "", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, x, y,
              w, 20, id);
}

/* Create a check box. */
static HWND mk_check(int page, const char* text, int x, int y, int w, int id) {
    return mk(page, "BUTTON", text, BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, 18,
              id);
}

/* Create a drop-down list. */
static HWND mk_combo(int page, int x, int y, int w, int h, int id) {
    return mk(page, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
              x, y, w, h, id);
}

/* Add one item to a drop-down list. */
static void combo_add(HWND combo, const char* text) {
    SendMessageA(combo, CB_ADDSTRING, 0, (LPARAM)text);
}

/* Create the controls of the General tab. */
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

/* Create the controls of the Screenshot tab. */
static void create_screenshot(void) {
    HWND combo;
    int y;

    y = ROW_TOP;
    mk_row_label(1, "Folder:", y);
    mk_edit(1, COL_FIELD, y, 180, ID_FOLDER);
    mk(1, "BUTTON", "Browse", BS_PUSHBUTTON | WS_TABSTOP, 320, y - 1, 72, 24,
       ID_BROWSE);

    y += ROW_STEP;
    mk_row_label(1, "Format:", y);
    combo = mk_combo(1, COL_FIELD, y, COL_FIELD_W, 200, ID_FORMAT);
    combo_add(combo, "BMP");
    combo_add(combo, "PNG");
    combo_add(combo, "GIF");
    combo_add(combo, "JPEG");

    y += ROW_STEP;
    mk_row_label(1, "BMP colors:", y);
    combo = mk_combo(1, COL_FIELD, y, COL_FIELD_W, 150, ID_BMPCOL);
    combo_add(combo, "24-bit");
    combo_add(combo, "256 colors");
    combo_add(combo, "16 colors");
    combo_add(combo, "2 colors");

    y += ROW_STEP;
    mk_row_label(1, "PNG colors:", y);
    combo = mk_combo(1, COL_FIELD, y, COL_FIELD_W, 120, ID_PNGCOL);
    combo_add(combo, "24-bit");
    combo_add(combo, "256 colors");

    y += ROW_STEP;
    mk_row_label(1, "PNG level 0-9:", y);
    mk_edit(1, COL_FIELD, y, COL_NUM_W, ID_PNGLEVEL);

    y += ROW_STEP;
    mk_row_label(1, "JPEG quality 1-100:", y);
    mk_edit(1, COL_FIELD, y, COL_NUM_W, ID_JPEGQ);

    y += ROW_STEP;
    mk_row_label(1, "Delay 0-10 s:", y);
    mk_edit(1, COL_FIELD, y, COL_NUM_W, ID_DELAY);

    /* Check boxes start below the folder row, or they cover Browse. */
    y = ROW_TOP + ROW_STEP;
    mk_check(1, "Grayscale JPEG", COL_CHECK, y, COL_CHECK_W, ID_GRAY);
    y += 22;
    mk_check(1, "Dither palettes", COL_CHECK, y, COL_CHECK_W, ID_DITHER);
    y += 22;
    mk_check(1, "Copy image to clipboard", COL_CHECK, y, COL_CHECK_W,
             ID_COPYIMG);
    y += 22;
    mk_check(1, "Copy file path to clipboard", COL_CHECK, y, COL_CHECK_W,
             ID_COPYPATH);
    y += 22;
    mk_check(1, "Include mouse cursor", COL_CHECK, y, COL_CHECK_W, ID_CURSOR);
    y += 22;
    mk_check(1, "Open folder after saving", COL_CHECK, y, COL_CHECK_W,
             ID_OPENFOLDER);
}

/* Add the installed codecs to a list. */
static void codec_add_all(HWND combo) {
    int i;

    for (i = 0; i < codec_count(); ++i) {
        combo_add(combo, codec_name(i));
    }
}

/* Create the controls of the Record tab. */
static void create_record(void) {
    HWND combo;
    int y;

    y = ROW_TOP;
    mk_row_label(2, "Folder:", y);
    mk_edit(2, COL_FIELD, y, 180, ID_RFOLDER);
    mk(2, "BUTTON", "Browse", BS_PUSHBUTTON | WS_TABSTOP, 320, y - 1, 72, 24,
       ID_RBROWSE);

    y += ROW_STEP;
    mk_row_label(2, "Format:", y);
    combo = mk_combo(2, COL_FIELD, y, COL_FIELD_W, 100, ID_RFORMAT);
    combo_add(combo, "AVI");

    y += ROW_STEP;
    mk_row_label(2, "Codec:", y);
    combo = mk_combo(2, COL_FIELD, y, 180, 200, ID_RCODEC);
    combo_add(combo, "Full frames (uncompressed)");
    codec_add_all(combo);

    y += ROW_STEP;
    mk_row_label(2, "Quality 0-100:", y);
    mk_edit(2, COL_FIELD, y, COL_NUM_W, ID_RQUALITY);

    y += ROW_STEP;
    mk_row_label(2, "FPS 1-30:", y);
    mk_edit(2, COL_FIELD, y, COL_NUM_W, ID_RFPS);

    y += ROW_STEP;
    mk_row_label(2, "Scale:", y);
    combo = mk_combo(2, COL_FIELD, y, COL_FIELD_W, 120, ID_RSCALE);
    combo_add(combo, "100%");
    combo_add(combo, "75%");
    combo_add(combo, "50%");

    y += ROW_STEP;
    mk_row_label(2, "Split size MB:", y);
    mk_edit(2, COL_FIELD, y, COL_NUM_W, ID_RSPLIT);

    y += ROW_STEP;
    mk_row_label(2, "Delay 0-10 s:", y);
    mk_edit(2, COL_FIELD, y, COL_NUM_W, ID_RDELAY);

    /* The check boxes use the right column, so they fit beside the rows.
       They start below the codec list, which is wider than the field column. */
    y = ROW_TOP + 3 * ROW_STEP;
    mk_check(2, "Include mouse cursor", COL_CHECK, y, COL_CHECK_W, ID_RCURSOR);
    y += 24;
    mk_check(2, "Capture sound", COL_CHECK, y, COL_CHECK_W, ID_RSND);
    y += 24;
    mk_check(2, "Copy video to clipboard", COL_CHECK, y, COL_CHECK_W,
             ID_RCOPYVID);
    y += 24;
    mk_check(2, "Copy video path to clipboard", COL_CHECK, y, COL_CHECK_W,
             ID_RCOPYPATH);
    y += 24;
    mk_check(2, "Open folder after saving", COL_CHECK, y, COL_CHECK_W,
             ID_ROPENFOLDER);
}

/* Show the controls of one tab. */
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

/* Set the state of a check box. */
static void set_check(HWND dlg, int id, int value) {
    HWND ctl;

    ctl = GetDlgItem(dlg, id);
    if (ctl != NULL) {
        SendMessageA(ctl, BM_SETCHECK, value ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}

/* Read the state of a check box. */
static int get_check(HWND dlg, int id) {
    HWND ctl;

    ctl = GetDlgItem(dlg, id);
    if (ctl == NULL) {
        return 0;
    }
    return SendMessageA(ctl, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

/* Set the text of a control. */
static void set_text(HWND dlg, int id, const char* text) {
    SetDlgItemTextA(dlg, id, text);
}

/* Write a number into a control. */
static void set_int(HWND dlg, int id, int value) {
    char buf[32];

    int_to_str(value, buf, (int)sizeof(buf));
    SetDlgItemTextA(dlg, id, buf);
}

/* Read the number that the user typed, before any range check. */
static int raw_int(HWND dlg, int id, int fallback) {
    char buf[32];

    buf[0] = 0;
    GetDlgItemTextA(dlg, id, buf, (int)sizeof(buf));
    return str_to_int(buf, fallback);
}

/* Read a number from a control and keep it in range. */
static int get_int(HWND dlg, int id, int fallback, int low, int high) {
    int value;

    value = raw_int(dlg, id, fallback);
    if (value < low) {
        value = low;
    }
    if (value > high) {
        value = high;
    }
    return value;
}

/* Add one line to the warning text when a value is out of range. */
static void warn_range(HWND dlg, int id, const char* label, int low, int high,
                       int fallback, char* msg, int size) {
    char line[160];
    int value;

    value = raw_int(dlg, id, fallback);
    if (value >= low && value <= high) {
        return;
    }
    if (lstrlenA(msg) + 120 > size) {
        return;
    }
    wsprintfA(line, "%s must be %d to %d. %d is not allowed.\r\n", label, low,
              high, value);
    lstrcatA(msg, line);
}

/* Check every number field of the window. Return 1 when all are fine. */
static int check_numbers(void) {
    char msg[600];
    char text[900];

    msg[0] = 0;
    warn_range(g_dlg, ID_PNGLEVEL, "PNG level", 0, 9, g_work.png_level, msg,
               (int)sizeof(msg));
    warn_range(g_dlg, ID_JPEGQ, "JPEG quality", 1, 100, g_work.jpeg_quality,
               msg, (int)sizeof(msg));
    warn_range(g_dlg, ID_DELAY, "Screenshot delay (s)", 0, 10,
               g_work.capture_delay, msg, (int)sizeof(msg));
    warn_range(g_dlg, ID_RQUALITY, "Video quality", 0, 100, g_work.rec_quality,
               msg, (int)sizeof(msg));
    warn_range(g_dlg, ID_RFPS, "Video FPS", 1, 30, g_work.rec_fps, msg,
               (int)sizeof(msg));
    warn_range(g_dlg, ID_RSPLIT, "Split size (MB)", 1, 1800,
               g_work.rec_split_mb, msg, (int)sizeof(msg));
    warn_range(g_dlg, ID_RDELAY, "Recording delay (s)", 0, 10, g_work.rec_delay,
               msg, (int)sizeof(msg));
    if (msg[0] == 0) {
        return 1;
    }
    wsprintfA(text,
              "Some values are not valid:\r\n\r\n%s\r\nUse the nearest "
              "allowed value?",
              msg);
    return MessageBoxA(g_dlg, text, "LegacyShot", MB_YESNO | MB_ICONWARNING) ==
           IDYES;
}

/* Fill the General tab from the settings. */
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

/* Fill the Screenshot tab from the settings. */
static void load_screenshot(const struct ls_settings* s) {
    int i;

    set_text(g_dlg, ID_FOLDER, s->output_folder);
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
    set_check(g_dlg, ID_OPENFOLDER, s->open_folder);
}

/* Fill the Record tab from the settings. */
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
    set_int(g_dlg, ID_RDELAY, s->rec_delay);
    set_check(g_dlg, ID_RCURSOR, s->rec_cursor);
    set_check(g_dlg, ID_RSND, s->rec_sound);
    set_check(g_dlg, ID_RCOPYVID, s->rec_copy_video);
    set_check(g_dlg, ID_RCOPYPATH, s->rec_copy_path);
    set_check(g_dlg, ID_ROPENFOLDER, s->rec_open_folder);
}

/* Read the General tab into the settings. */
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

/* Read the Screenshot tab into the settings. */
static void read_screenshot(struct ls_settings* s) {
    int index;

    GetDlgItemTextA(g_dlg, ID_FOLDER, s->output_folder, LS_FOLDER_MAX);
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
    s->open_folder = get_check(g_dlg, ID_OPENFOLDER);
}

/* Read the Record tab into the settings. */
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
    s->rec_delay = get_int(g_dlg, ID_RDELAY, s->rec_delay, 0, 10);
    s->rec_cursor = get_check(g_dlg, ID_RCURSOR);
    s->rec_sound = get_check(g_dlg, ID_RSND);
    s->rec_copy_video = get_check(g_dlg, ID_RCOPYVID);
    s->rec_copy_path = get_check(g_dlg, ID_RCOPYPATH);
    s->rec_open_folder = get_check(g_dlg, ID_ROPENFOLDER);
}

/* Show which hotkey failed to register. */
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

/* Save the settings and apply them. */
static void do_apply(void) {
    DWORD mask;

    if (!check_numbers()) {
        return;
    }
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

/* Reset the current tab to the defaults. */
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

/* Ask for a folder and put it in a field. */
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

/* Window procedure of the Preferences window. */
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
                case ID_CLOSE:
                case IDCLOSE:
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

/* Register the Preferences window class. */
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

/* Add one tab page. */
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

/* PP_WIDTH and PP_HEIGHT are the client size. Add frame and caption. */
static void center_window(HWND hwnd) {
    RECT rc;
    int w;
    int h;
    int x;
    int y;

    rc.left = 0;
    rc.top = 0;
    rc.right = PP_WIDTH;
    rc.bottom = PP_HEIGHT;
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
    SetWindowPos(hwnd, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}

/* Open the Preferences window. */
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
    tab_classic_theme(g_tab);

    create_general();
    create_screenshot();
    create_record();
    /* Page -1 keeps these out of g_ctl, so they need WS_VISIBLE here. */
    mk(-1, "BUTTON", "Reset", BS_PUSHBUTTON | WS_TABSTOP | WS_VISIBLE, 20, 322,
       80, 26, ID_DEFAULT);
    mk(-1, "BUTTON", "Apply", BS_DEFPUSHBUTTON | WS_TABSTOP | WS_VISIBLE, 296,
       322, 76, 26, ID_APPLY);
    mk(-1, "BUTTON", "Close", BS_PUSHBUTTON | WS_TABSTOP | WS_VISIBLE, 380, 322,
       76, 26, ID_CLOSE);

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
