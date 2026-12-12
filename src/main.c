/* LegacyShot main window and message loop. */
#include <windows.h>

#include <shellapi.h>

#include "core/app.h"
#include "resource.h"
#include "core/autostart.h"
#include "core/capture.h"
#include "core/hotkeys.h"
#include "core/menu.h"
#include "core/record.h"
#include "core/save.h"
#include "core/settings.h"
#include "core/single.h"
#include "core/state.h"
#include "core/tray.h"
#include "platform/platform.h"
#include "ui/about.h"
#include "ui/cc.h"
#include "ui/filedlg.h"
#include "ui/player.h"
#include "ui/prefs.h"
#include "ui/viewer.h"
#include "util/clipboard.h"

static HWND g_hwnd;
static struct ls_settings g_settings;

static const char g_pic_filter[] =
    "Pictures\0*.bmp;*.png;*.gif;*.jpg;*.jpeg\0All files\0*.*\0";
static const char g_avi_filter[] = "AVI video\0*.avi\0All files\0*.*\0";

static void wait_delay(void) {
    if (g_settings.capture_delay > 0) {
        Sleep((DWORD)g_settings.capture_delay * 1000);
    }
}

static void open_output_folder(void) {
    if (g_settings.output_folder[0] == 0) {
        return;
    }
    ShellExecuteA(NULL, "open", g_settings.output_folder, NULL, NULL,
                  SW_SHOWNORMAL);
}

static void finish_capture(struct ls_image* img) {
    char path[400];
    int ok;

    path[0] = 0;
    ok = save_screenshot(img, &g_settings, path, (int)sizeof(path));
    if (ok) {
        if (g_settings.copy_image) {
            clipboard_set_dib(g_hwnd, img);
        }
        if (g_settings.copy_path) {
            clipboard_set_text(g_hwnd, path);
        }
        if (g_settings.play_sound) {
            MessageBeep(MB_OK);
        }
        if (g_settings.open_folder) {
            open_output_folder();
        }
    }
    image_free(img);
    if (!ok) {
        MessageBoxA(g_hwnd, "Could not save the screenshot.", "LegacyShot",
                    MB_OK | MB_ICONWARNING);
    }
}

static void cmd_capture_screen(void) {
    struct ls_image img;

    wait_delay();
    if (capture_full_screen(&img)) {
        finish_capture(&img);
    }
}

static void cmd_capture_region(void) {
    struct ls_image img;

    wait_delay();
    if (capture_region(&img)) {
        finish_capture(&img);
    }
}

static void cmd_capture_window(void) {
    struct ls_image img;

    wait_delay();
    if (capture_window(g_hwnd, &img)) {
        finish_capture(&img);
    }
}

static void cmd_viewer(void) {
    char path[400];

    path[0] = 0;
    if (!filedlg_open(g_hwnd, "Open picture", g_settings.output_folder,
                      g_pic_filter, path, (int)sizeof(path))) {
        return;
    }
    viewer_show(g_hwnd, path);
}

static void cmd_player(void) {
    char path[400];

    path[0] = 0;
    if (!filedlg_open(g_hwnd, "Open AVI video", g_settings.rec_folder,
                      g_avi_filter, path, (int)sizeof(path))) {
        return;
    }
    player_show(g_hwnd, path);
}

static void handle_command(HWND hwnd, UINT id) {
    switch (id) {
        case LS_CMD_QUIT:
            PostMessageA(hwnd, WM_CLOSE, 0, 0);
            break;
        case LS_CMD_CAPTURE_SCREEN:
            cmd_capture_screen();
            break;
        case LS_CMD_CAPTURE_REGION:
            cmd_capture_region();
            break;
        case LS_CMD_CAPTURE_WINDOW:
            cmd_capture_window();
            break;
        case LS_CMD_PREFS:
            prefs_show(hwnd, &g_settings);
            capture_set_include_cursor(g_settings.include_cursor);
            break;
        case LS_CMD_VIEWER:
            cmd_viewer();
            break;
        case LS_CMD_PLAYER:
            cmd_player();
            break;
        case LS_CMD_RECORD:
            record_start(hwnd, &g_settings);
            break;
        case LS_CMD_PAUSE:
            record_pause();
            break;
        case LS_CMD_RESUME:
            record_resume();
            break;
        case LS_CMD_STOP:
            record_stop();
            break;
        case LS_CMD_ABOUT:
            about_show(hwnd);
            break;
        default:
            break;
    }
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                 LPARAM lparam) {
    if (tray_is_taskbar_message(msg)) {
        tray_create(hwnd);
        if (state_get()->recording) {
            tray_set_recording(hwnd, 1);
        }
        return 0;
    }

    switch (msg) {
        case WM_CREATE:
            tray_create(hwnd);
            return 0;
        case WM_COMMAND:
            handle_command(hwnd, (UINT)LOWORD(wparam));
            return 0;
        case WM_HOTKEY:
            handle_command(hwnd, hotkey_command((int)wparam));
            return 0;
        case WM_TIMER:
            if (wparam == LS_REC_TIMER) {
                record_tick();
            }
            return 0;
        case LS_WM_TRAY:
            if (lparam == WM_RBUTTONUP) {
                menu_show(hwnd);
            } else if (lparam == WM_LBUTTONDBLCLK) {
                handle_command(hwnd, LS_CMD_PREFS);
            }
            return 0;
        case LS_WM_SHUTDOWN:
            PostMessageA(hwnd, WM_CLOSE, 0, 0);
            return 0;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            record_stop();
            hotkeys_unregister_all(hwnd);
            tray_destroy(hwnd);
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* First run: use defaults, save them, and set the Run entry. */
static void load_settings(void) {
    int first_run;

    first_run = !settings_load(&g_settings);
    if (first_run) {
        settings_defaults(&g_settings);
        settings_save(&g_settings);
    }
    if (g_settings.start_with_windows) {
        if (!autostart_is_enabled()) {
            autostart_enable();
        }
    } else {
        autostart_disable();
    }
}

/* Return 1 when the command line has the /quit switch. */
static int has_quit_switch(void) {
    char cmd[256];
    int i;

    lstrcpynA(cmd, GetCommandLineA(), (int)sizeof(cmd));
    for (i = 0; cmd[i] != 0; ++i) {
        if (cmd[i] != '/' && cmd[i] != '-') {
            continue;
        }
        if ((cmd[i + 1] == 'q' || cmd[i + 1] == 'Q') &&
            (cmd[i + 2] == 'u' || cmd[i + 2] == 'U') &&
            (cmd[i + 3] == 'i' || cmd[i + 3] == 'I') &&
            (cmd[i + 4] == 't' || cmd[i + 4] == 'T')) {
            return 1;
        }
    }
    return 0;
}

int ls_app_run(HINSTANCE hinst) {
    WNDCLASSA wc;
    MSG msg;

    platform_init();
    state_init();
    ls_init_common_controls();

    if (has_quit_switch()) {
        HWND other;

        other = FindWindowA(LS_CLASS_NAME, NULL);
        if (other != NULL) {
            PostMessageA(other, LS_WM_SHUTDOWN, 0, 0);
        }
        return 0;
    }

    if (single_check_other()) {
        if (!single_reclaim()) {
            return 0;
        }
    }

    wc.style = 0;
    wc.lpfnWndProc = wnd_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = LoadIconA(hinst, MAKEINTRESOURCEA(IDI_APP));
    wc.hCursor = NULL;
    wc.hbrBackground = NULL;
    wc.lpszMenuName = NULL;
    wc.lpszClassName = LS_CLASS_NAME;
    if (!RegisterClassA(&wc)) {
        return 1;
    }

    g_hwnd = CreateWindowExA(0, LS_CLASS_NAME, "LegacyShot", 0, 0, 0, 0, 0,
                             NULL, NULL, hinst, NULL);
    if (g_hwnd == NULL) {
        return 1;
    }

    load_settings();
    capture_set_include_cursor(g_settings.include_cursor);
    hotkeys_register_all(g_hwnd, g_settings.hotkeys, NULL);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nShowCmd) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nShowCmd;
    return ls_app_run(hInstance);
}
