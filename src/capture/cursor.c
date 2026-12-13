/* Draw the mouse cursor into a captured image. */
#include "capture/cursor.h"

#include <string.h>

#include <windows.h>

#include "platform/platform.h"

#define LS_CURSOR_SHOWING 0x00000001

/* GetCursorInfo is on 2000 and newer, so it is loaded at runtime. */
struct ls_cursor_info {
    DWORD cbSize;
    DWORD flags;
    HCURSOR hCursor;
    POINT ptScreenPos;
};

typedef BOOL(WINAPI* ls_get_cursor_info)(struct ls_cursor_info*);

/* Draw one cursor icon at a point. */
static void draw_icon(HDC dc, HICON icon, int x, int y) {
    ICONINFO ii;

    if (GetIconInfo(icon, &ii)) {
        DrawIconEx(dc, x - (int)ii.xHotspot, y - (int)ii.yHotspot, icon, 0, 0,
                   0, NULL, DI_NORMAL);
        if (ii.hbmMask != NULL) {
            DeleteObject(ii.hbmMask);
        }
        if (ii.hbmColor != NULL) {
            DeleteObject(ii.hbmColor);
        }
        return;
    }
    DrawIconEx(dc, x, y, icon, 0, 0, 0, NULL, DI_NORMAL);
}

/* Draw the mouse cursor into an image. */
void cursor_draw(struct ls_image* img, int x, int y) {
    HMODULE user;
    ls_get_cursor_info fn;
    struct ls_cursor_info ci;
    HICON own;
    HICON icon;
    POINT pt;

    user = NULL;
    fn = NULL;
    if (platform_has_cursor_info()) {
        user = GetModuleHandleA("user32.dll");
    }
    if (user != NULL) {
        FARPROC proc;

        proc = GetProcAddress(user, "GetCursorInfo");
        if (proc != NULL) {
            memcpy(&fn, &proc, sizeof(fn));
        }
    }
    if (fn != NULL) {
        ci.cbSize = sizeof(ci);
        ci.flags = 0;
        ci.hCursor = NULL;
        ci.ptScreenPos.x = 0;
        ci.ptScreenPos.y = 0;
        if (!fn(&ci) || (ci.flags & LS_CURSOR_SHOWING) == 0) {
            return;
        }
        own = CopyIcon(ci.hCursor);
        icon = own != NULL ? own : ci.hCursor;
        draw_icon(img->dc, icon, ci.ptScreenPos.x - x, ci.ptScreenPos.y - y);
        if (own != NULL) {
            DestroyIcon(own);
        }
        return;
    }

    /* Older systems: draw the standard arrow at the mouse position. */
    if (!GetCursorPos(&pt)) {
        return;
    }
    icon = LoadCursorA(NULL, IDC_ARROW);
    if (icon != NULL) {
        draw_icon(img->dc, icon, pt.x - x, pt.y - y);
    }
}
