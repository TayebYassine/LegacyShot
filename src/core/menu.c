/* Tray menu. Items are greyed out by the app state. */
#include "core/menu.h"

#include "core/app.h"
#include "core/capture.h"
#include "core/state.h"

/* Add one menu item. */
static void add_item(HMENU menu, UINT id, const char* text) {
    AppendMenuA(menu, MF_STRING, id, text);
}

/* Add a separator line. */
static void add_separator(HMENU menu) {
    AppendMenuA(menu, MF_SEPARATOR, 0, NULL);
}

/* Set the check mark of a menu item. */
static void set_on(HMENU menu, UINT id, int enabled) {
    EnableMenuItem(menu, id, MF_BYCOMMAND | (enabled ? MF_ENABLED : MF_GRAYED));
}

/* Build and show the tray menu. */
void menu_show(HWND hwnd) {
    HMENU menu;
    POINT pt;
    struct ls_state* st;

    st = state_get();
    menu = CreatePopupMenu();
    if (menu == NULL) {
        return;
    }

    add_item(menu, LS_CMD_CAPTURE_REGION, "Capture region");
    add_item(menu, LS_CMD_CAPTURE_WINDOW, "Capture window");
    add_item(menu, LS_CMD_CAPTURE_SCREEN, "Capture full screen");
    add_item(menu, LS_CMD_REPEAT, "Repeat last capture");
    add_separator(menu);
    add_item(menu, LS_CMD_RECORD, "Record");
    add_item(menu, LS_CMD_PAUSE, "Pause");
    add_item(menu, LS_CMD_RESUME, "Resume");
    add_item(menu, LS_CMD_STOP, "Stop");
    add_separator(menu);
    add_item(menu, LS_CMD_PREFS, "Preferences");
    add_separator(menu);
    add_item(menu, LS_CMD_VIEWER, "Picture viewer...");
    add_item(menu, LS_CMD_PLAYER, "Video player...");
    add_separator(menu);
    add_item(menu, LS_CMD_ABOUT, "About");
    add_item(menu, LS_CMD_QUIT, "Quit");

    set_on(menu, LS_CMD_REPEAT, capture_has_last());
    set_on(menu, LS_CMD_RECORD, !st->recording);
    set_on(menu, LS_CMD_PAUSE, st->recording && !st->paused);
    set_on(menu, LS_CMD_RESUME, st->recording && st->paused);
    set_on(menu, LS_CMD_STOP, st->recording);

    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd,
                   NULL);
    PostMessageA(hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}
