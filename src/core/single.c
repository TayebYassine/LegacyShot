/* Single instance guard. */
#include "core/single.h"

#include "core/app.h"

#define LS_MUTEX_NAME "LegacyShot.SingleInstance"
#define LS_OLD_WAIT_MS 5000

static HANDLE g_mutex;

/* Return 1 if another instance holds the mutex. */
int single_check_other(void) {
    DWORD err;

    g_mutex = CreateMutexA(NULL, FALSE, LS_MUTEX_NAME);
    err = GetLastError();
    if (g_mutex != NULL && err == ERROR_ALREADY_EXISTS) {
        return 1;
    }
    return 0;
}

/* Ask if the old instance may stop. */
static int ask_user(void) {
    int rc;

    rc = MessageBoxA(
        NULL,
        "LegacyShot is already running. Do you want to terminate the current "
        "process and start it again?",
        "LegacyShot", MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND);
    return rc == IDYES;
}

/* The other instance may still be starting up. */
static HWND find_old_window(void) {
    int i;
    HWND hwnd;

    for (i = 0; i < 20; ++i) {
        hwnd = FindWindowA(LS_CLASS_NAME, NULL);
        if (hwnd != NULL) {
            return hwnd;
        }
        Sleep(100);
    }
    return NULL;
}

/* Ask the old instance to exit. */
static void stop_old(void) {
    HWND hwnd;
    DWORD pid;
    HANDLE proc;
    DWORD wait;

    hwnd = find_old_window();
    if (hwnd == NULL) {
        return;
    }
    PostMessageA(hwnd, LS_WM_SHUTDOWN, 0, 0);

    pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0) {
        return;
    }
    proc = OpenProcess(SYNCHRONIZE | PROCESS_TERMINATE, FALSE, pid);
    if (proc == NULL) {
        return;
    }
    wait = WaitForSingleObject(proc, LS_OLD_WAIT_MS);
    if (wait != WAIT_OBJECT_0) {
        TerminateProcess(proc, 1);
        WaitForSingleObject(proc, 2000);
    }
    CloseHandle(proc);
}

/* The old instance may still hold the mutex for a moment. */
static void wait_for_mutex(void) {
    int i;
    DWORD wait;

    for (i = 0; i < 20; ++i) {
        wait = WaitForSingleObject(g_mutex, 100);
        if (wait == WAIT_OBJECT_0) {
            ReleaseMutex(g_mutex);
            return;
        }
    }
}

/* Stop the old instance and take the mutex. */
int single_reclaim(void) {
    if (!ask_user()) {
        return 0;
    }
    stop_old();
    wait_for_mutex();
    return 1;
}
