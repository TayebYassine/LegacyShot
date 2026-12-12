/* Load comctl32 without a link time dependency. */
#include "ui/cc.h"

#include <string.h>

#include <windows.h>

/* Load comctl32 and register its classes. */
void ls_init_common_controls(void) {
    HMODULE lib;
    void(WINAPI * fn)(void);
    FARPROC proc;

    lib = LoadLibraryA("comctl32.dll");
    if (lib == NULL) {
        return;
    }
    fn = NULL;
    proc = GetProcAddress(lib, "InitCommonControls");
    if (proc != NULL) {
        memcpy(&fn, &proc, sizeof(fn));
    }
    if (fn != NULL) {
        fn();
    }
    /* The library must stay loaded while our controls exist. */
}
