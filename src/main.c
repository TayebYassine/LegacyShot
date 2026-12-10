/* LegacyShot main window and message loop. */
#include <windows.h>

#include "core/tray.h"
#include "platform/platform.h"

#define LS_CLASS_NAME "LegacyShotMain"
#define LS_CMD_QUIT 100

static HWND g_hwnd;

static void show_menu(HWND hwnd) {
    HMENU menu;
    POINT pt;

    menu = CreatePopupMenu();
    if (menu == NULL) {
        return;
    }
    AppendMenuA(menu, MF_STRING, LS_CMD_QUIT, "Quit");
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd,
                   NULL);
    PostMessageA(hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wparam,
                                 LPARAM lparam) {
    switch (msg) {
        case WM_CREATE:
            tray_create(hwnd);
            return 0;
        case WM_COMMAND:
            if (LOWORD(wparam) == LS_CMD_QUIT) {
                PostMessageA(hwnd, WM_CLOSE, 0, 0);
            }
            return 0;
        case LS_WM_TRAY:
            if (lparam == WM_RBUTTONUP) {
                show_menu(hwnd);
            }
            return 0;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            tray_destroy(hwnd);
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

int ls_app_run(HINSTANCE hinst) {
    WNDCLASSA wc;
    MSG msg;

    platform_init();

    wc.style = 0;
    wc.lpfnWndProc = wnd_proc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hinst;
    wc.hIcon = NULL;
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
