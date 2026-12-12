/* Global hotkeys. Stored as MOD flags in the high word, VK in the low word. */
#include "core/hotkeys.h"

#include "core/app.h"
#include "ui/cc.h"

static const char* g_names[LS_HOTKEY_COUNT] = {"Capture region",
                                               "Capture window",
                                               "Capture full screen",
                                               "Record",
                                               "Pause",
                                               "Resume",
                                               "Stop"};

static const UINT g_commands[LS_HOTKEY_COUNT] = {LS_CMD_CAPTURE_REGION,
                                                 LS_CMD_CAPTURE_WINDOW,
                                                 LS_CMD_CAPTURE_SCREEN,
                                                 LS_CMD_RECORD,
                                                 LS_CMD_PAUSE,
                                                 LS_CMD_RESUME,
                                                 LS_CMD_STOP};

/* Return the menu command of an action. */
UINT hotkey_command(int index) {
    if (index < 0 || index >= LS_HOTKEY_COUNT) {
        return 0;
    }
    return g_commands[index];
}

/* Return the name of an action. */
const char* hotkey_name(int index) {
    if (index < 0 || index >= LS_HOTKEY_COUNT) {
        return "";
    }
    return g_names[index];
}

/* Fill the default keys. */
void hotkey_defaults(DWORD* keys) {
    int i;

    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        keys[i] = ((DWORD)MOD_CONTROL | (DWORD)MOD_SHIFT) << 16;
        keys[i] |= (DWORD)(VK_F1 + i);
    }
}

/* Build the Windows modifier flags of a key. */
static UINT key_mods(DWORD key) {
    UINT mods;
    DWORD raw;

    mods = 0;
    raw = (key >> 16) & 0x0F;
    if ((raw & MOD_CONTROL) != 0) {
        mods |= MOD_CONTROL;
    }
    if ((raw & MOD_SHIFT) != 0) {
        mods |= MOD_SHIFT;
    }
    if ((raw & MOD_ALT) != 0) {
        mods |= MOD_ALT;
    }
    return mods;
}

/* Register all hotkeys on the window. */
int hotkeys_register_all(HWND hwnd, const DWORD* keys, DWORD* failed_mask) {
    int i;
    DWORD mask;

    mask = 0;
    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        UINT vk;
        UINT mods;

        UnregisterHotKey(hwnd, i);
        vk = (UINT)(keys[i] & 0xFF);
        mods = key_mods(keys[i]);
        if (vk == 0) {
            continue;
        }
        if (!RegisterHotKey(hwnd, i, mods, vk)) {
            mask |= (DWORD)1 << i;
        }
    }
    if (failed_mask != NULL) {
        *failed_mask = mask;
    }
    return mask == 0;
}

/* Remove all hotkeys from the window. */
void hotkeys_unregister_all(HWND hwnd) {
    int i;

    for (i = 0; i < LS_HOTKEY_COUNT; ++i) {
        UnregisterHotKey(hwnd, i);
    }
}

/* Write a key as text. */
void hotkey_text(DWORD key, char* buf, int size) {
    char name[64];
    UINT vk;
    UINT sc;
    DWORD mods;

    buf[0] = 0;
    mods = (key >> 16) & 0x0F;
    if ((mods & MOD_CONTROL) != 0) {
        lstrcatA(buf, "Ctrl+");
    }
    if ((mods & MOD_ALT) != 0) {
        lstrcatA(buf, "Alt+");
    }
    if ((mods & MOD_SHIFT) != 0) {
        lstrcatA(buf, "Shift+");
    }
    vk = (UINT)(key & 0xFF);
    if (vk == 0) {
        lstrcatA(buf, "none");
        return;
    }
    name[0] = 0;
    sc = MapVirtualKeyA(vk, 0);
    if (sc != 0) {
        GetKeyNameTextA((LONG)(sc << 16), name, (int)sizeof(name));
    }
    if (name[0] == 0) {
        wsprintfA(name, "VK %u", vk);
    }
    lstrcatA(buf, name);
    (void)size;
}

/* Unpack a hotkey control value. */
DWORD hotkey_from_control(LPARAM value) {
    UINT vk;
    UINT flags;
    DWORD out;

    vk = (UINT)(value & 0xFF);
    flags = (UINT)((value >> 8) & 0xFF);
    out = ((DWORD)vk) & 0xFF;
    if ((flags & LS_HOTKEYF_CONTROL) != 0) {
        out |= ((DWORD)MOD_CONTROL) << 16;
    }
    if ((flags & LS_HOTKEYF_SHIFT) != 0) {
        out |= ((DWORD)MOD_SHIFT) << 16;
    }
    if ((flags & LS_HOTKEYF_ALT) != 0) {
        out |= ((DWORD)MOD_ALT) << 16;
    }
    return out;
}

/* Pack a key for the hotkey control. */
LPARAM hotkey_to_control(DWORD key) {
    LPARAM value;
    DWORD mods;

    value = (LPARAM)(key & 0xFF);
    mods = (key >> 16) & 0x0F;
    if ((mods & MOD_CONTROL) != 0) {
        value |= (LPARAM)LS_HOTKEYF_CONTROL << 8;
    }
    if ((mods & MOD_SHIFT) != 0) {
        value |= (LPARAM)LS_HOTKEYF_SHIFT << 8;
    }
    if ((mods & MOD_ALT) != 0) {
        value |= (LPARAM)LS_HOTKEYF_ALT << 8;
    }
    return value;
}
