/* Startup for the 64-bit build. No C runtime is linked. */
#include <windows.h>

int ls_app_run(HINSTANCE hinst);

/* 64-bit entry point without the C runtime. */
void ls_startup(void) {
    HINSTANCE hinst;
    int code;

    hinst = GetModuleHandleA(NULL);
    code = ls_app_run(hinst);
    ExitProcess((UINT)code);
}
