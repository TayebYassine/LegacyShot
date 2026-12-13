/* LegacyShot main window and message loop. */
#include <windows.h>

#include <shellapi.h>

#include "app/app.h"
#include "resource.h"
#include "app/autostart.h"
#include "capture/capture.h"
#include "app/hotkeys.h"
#include "ui/menu.h"
#include "media/record.h"
#include "capture/save.h"
#include "app/settings.h"
#include "app/single.h"
#include "app/state.h"
#include "ui/tray.h"
#include "platform/platform.h"
#include "ui/about.h"
#include "ui/cc.h"
#include "ui/filedlg.h"
#include "ui/firstrun.h"
#include "ui/notice.h"
#include "ui/player.h"
#include "ui/prefs.h"
#include "ui/viewer.h"
#include "util/clipboard.h"

/* Timer for the first run balloon. */
#define LS_FIRST_TIMER 2

static HWND g_hwnd;
static struct ls_settings g_settings;
static int g_busy;

static const char g_pic_filter[] =
    "Pictures\0*.bmp;*.png;*.gif;*.jpg;*.jpeg\0All files\0*.*\0";
static const char g_avi_filter[] = "AVI video\0*.avi\0All files\0*.*\0";

/* Run the message loop for the given time. */
static void pump_wait(DWORD ms) {
    MSG msg;
    DWORD end;

    end = GetTickCount() + ms;
    while ((long)(GetTickCount() - end) < 0) {
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                PostQuitMessage((int)msg.wParam);
                return;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        Sleep(10);
    }
}

/* Write the countdown text for the given number of seconds. */
static void delay_text(char* text, int recording, int seconds) {
    if (recording) {
        wsprintfA(text, "Recording will start in... (%ds)", seconds);
    } else {
        wsprintfA(text, "Taking a screenshot in... (%ds)", seconds);
    }
}

/* Wait the delay from Preferences, then half a second more. With a delay,
   a notice window counts the seconds down. The menu needs that time to
   leave the screen. g_busy keeps a message from starting a second shot. */
static void wait_delay(int recording) {
    char text[128];
    int delay;
    int left;

    if (g_busy) {
        return;
    }
    g_busy = 1;
    delay = recording ? g_settings.rec_delay : g_settings.capture_delay;
    if (delay < 0) {
        delay = 0;
    }
    if (delay > 0) {
        delay_text(text, recording, delay);
        notice_show(text);
        for (left = delay - 1; left > 0; left--) {
            pump_wait(1000UL);
            delay_text(text, recording, left);
            notice_set_text(text);
        }
        pump_wait(1000UL);
        notice_hide();
    }
    pump_wait(500UL);
    g_busy = 0;
}

/* True when path ends with ext, and ignores case. */
static int has_ext(const char* path, const char* ext) {
    int n;
    int m;

    n = lstrlenA(path);
    m = lstrlenA(ext);
    if (m > n) {
        return 0;
    }
    return lstrcmpiA(path + n - m, ext) == 0;
}

/* Open one file from the command line. */
static void open_path(const char* path) {
    if (has_ext(path, ".bmp") || has_ext(path, ".png") ||
        has_ext(path, ".gif") || has_ext(path, ".jpg") ||
        has_ext(path, ".jpeg")) {
        viewer_show(NULL, path);
    } else if (has_ext(path, ".avi")) {
        player_show(NULL, path);
    } else {
        MessageBoxA(NULL, "Unsupported file format, cannot open the file.",
                    "LegacyShot", MB_OK | MB_ICONWARNING);
    }
}

/* Copy the first file path from the command line. The program name comes
   first. A path in quotes may hold spaces. Return 1 on success. */
static int arg_path(char* out, int size) {
    const char* p;
    int n;

    p = GetCommandLineA();
    if (p == NULL) {
        return 0;
    }
    if (*p == '"') {
        ++p;
        while (*p != 0 && *p != '"') {
            ++p;
        }
    } else {
        while (*p != 0 && *p != ' ' && *p != '\t') {
            ++p;
        }
    }
    if (*p == '"') {
        ++p;
    }
    while (*p == ' ' || *p == '\t') {
        ++p;
    }
    if (*p == 0 || *p == '/' || *p == '-') {
        return 0;
    }
    n = 0;
    if (*p == '"') {
        ++p;
        while (*p != 0 && *p != '"' && n < size - 1) {
            out[n++] = *p++;
        }
    } else {
        while (*p != 0 && *p != ' ' && *p != '\t' && n < size - 1) {
            out[n++] = *p++;
        }
    }
    out[n] = 0;
    return n > 0;
}

/* Open the output folder in Explorer. */
static void open_output_folder(void) {
    if (g_settings.output_folder[0] == 0) {
        return;
    }
    ShellExecuteA(NULL, "open", g_settings.output_folder, NULL, NULL,
                  SW_SHOWNORMAL);
}

/* Open the folder of a file and select the file. Old shells without the
   /select switch just open the folder. */
static void reveal_file(const char* path) {
    char arg[460];
    char folder[400];
    int i;
    int cut;
    HINSTANCE r;

    if (path == NULL || path[0] == 0) {
        return;
    }
    wsprintfA(arg, "/select,\"%s\"", path);
    r = ShellExecuteA(NULL, "open", "explorer.exe", arg, NULL, SW_SHOWNORMAL);
    if ((INT_PTR)r > 32) {
        return;
    }
    lstrcpynA(folder, path, (int)sizeof(folder));
    cut = -1;
    for (i = 0; folder[i] != 0; ++i) {
        if (folder[i] == '\\') {
            cut = i;
        }
    }
    if (cut > 0) {
        folder[cut] = 0;
        ShellExecuteA(NULL, "open", folder, NULL, NULL, SW_SHOWNORMAL);
    }
}

/* Save a screenshot and tell the user. */
static void finish_capture(struct ls_image* img) {
    char path[400];
    char text[300];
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
        if (g_settings.open_folder) {
            open_output_folder();
        }
        /* A click on the balloon selects the file in its folder. */
        wsprintfA(text, "Screenshot saved at: %s", path);
        tray_balloon(g_hwnd, text, path);
    }
    image_free(img);
    if (!ok) {
        MessageBoxA(g_hwnd, "Could not save the screenshot.", "LegacyShot",
                    MB_OK | MB_ICONWARNING);
    }
}

/* Capture the whole screen after the delay. */
static void cmd_capture_screen(void) {
    struct ls_image img;

    wait_delay(0);
    if (capture_full_screen(&img)) {
        finish_capture(&img);
    }
}

/* Capture a dragged region after the delay. */
static void cmd_capture_region(void) {
    struct ls_image img;

    wait_delay(0);
    if (capture_region(&img)) {
        finish_capture(&img);
    }
}

/* Ask which window, then capture it after the delay. */
static void cmd_capture_window(void) {
    struct ls_image img;
    HWND target;

    target = NULL;
    if (!capture_ask_window(g_hwnd, &target)) {
        return;
    }
    wait_delay(0);
    if (capture_window(target, &img)) {
        finish_capture(&img);
    }
}

/* Repeat the last capture after the delay. */
static void cmd_repeat_capture(void) {
    struct ls_image img;

    wait_delay(0);
    if (capture_last(&img)) {
        finish_capture(&img);
    }
}

/* Open the picture viewer. */
static void cmd_viewer(void) {
    char path[400];

    path[0] = 0;
    if (!filedlg_open(g_hwnd, "Open picture", g_settings.output_folder,
                      g_pic_filter, path, (int)sizeof(path))) {
        return;
    }
    viewer_show(g_hwnd, path);
}

/* Open the AVI player. */
static void cmd_player(void) {
    char path[400];

    path[0] = 0;
    if (!filedlg_open(g_hwnd, "Open AVI video", g_settings.rec_folder,
                      g_avi_filter, path, (int)sizeof(path))) {
        return;
    }
    player_show(g_hwnd, path);
}

/* Run one menu command. */
static void handle_command(HWND hwnd, UINT id) {
    /* A command that needs the delay first must not start twice. */
    if (g_busy) {
        return;
    }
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
        case LS_CMD_REPEAT:
            cmd_repeat_capture();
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
            wait_delay(1);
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

/* Main window procedure. */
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
            } else if (wparam == LS_FIRST_TIMER) {
                KillTimer(hwnd, LS_FIRST_TIMER);
                tray_balloon(hwnd,
                             "Thank you for using LegacyShot! To get started, "
                             "right-click on this camera icon.",
                             NULL);
            }
            return 0;
        case LS_WM_TRAY:
            switch (LOWORD(lparam)) {
                case WM_RBUTTONUP:
                    menu_show(hwnd);
                    break;
                case WM_LBUTTONDBLCLK:
                    handle_command(hwnd, LS_CMD_PREFS);
                    break;
                case LS_NIN_BALLOONUSERCLICK:
                    reveal_file(tray_balloon_target());
                    break;
                default:
                    break;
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

/* First run: use defaults, save them, and set the Run entry. Return 1 on
   the first run. */
static int load_settings(void) {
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
    return first_run;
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

/* Create the main window and run the message loop. */
int ls_app_run(HINSTANCE hinst) {
    WNDCLASSA wc;
    MSG msg;
    char path[400];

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

    /* A file path opens a viewer or a player window. No tray, no single
       instance check, so many files can be open at the same time. */
    if (arg_path(path, (int)sizeof(path))) {
        open_path(path);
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

    if (load_settings()) {
        /* Ask for the profile first, then greet the user. The timer starts
           after the window closes, so the balloon comes last. */
        firstrun_show(g_hwnd, &g_settings);
        /* Let the tray settle before the balloon comes. */
        SetTimer(g_hwnd, LS_FIRST_TIMER, 1200, NULL);
    }
    capture_set_include_cursor(g_settings.include_cursor);
    hotkeys_register_all(g_hwnd, g_settings.hotkeys, NULL);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}

/* Program entry point. */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nShowCmd) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nShowCmd;
    return ls_app_run(hInstance);
}
