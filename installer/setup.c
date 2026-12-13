/* LegacyShot setup. It copies the program, writes the settings and makes
   shortcuts. The program file is inside this exe as a resource. The code
   is built for 386, so it also starts on a 486 or an old Pentium. */
#include <windows.h>

#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string.h>

#include "version.h"

#define IDR_PAYLOAD 1
#define IDR_PICTURE 2
#define IDR_VIDEO 3

#define LS_PATH 400
#define LS_SHORT 300

static int quiet;

static void fail(const char* text) {
    MessageBoxA(NULL, text, "LegacyShot Setup", MB_OK | MB_ICONERROR);
    ExitProcess(1);
}

static void inform(const char* text) {
    if (!quiet) {
        MessageBoxA(NULL, text, "LegacyShot Setup", MB_OK | MB_ICONINFORMATION);
    }
}

/* Ask a yes or no question. In quiet mode the answer is yes. */
static int ask(const char* text) {
    if (quiet) {
        return 1;
    }
    return MessageBoxA(NULL, text, "LegacyShot Setup",
                       MB_YESNO | MB_ICONQUESTION) == IDYES;
}

/* Read a file that is stored in this exe. Return 0 when it is gone. */
static int get_resource(int id, const unsigned char** data, DWORD* size) {
    HRSRC res;
    HGLOBAL mem;

    res = FindResourceA(NULL, MAKEINTRESOURCEA(id), RT_RCDATA);
    if (res == NULL) {
        return 0;
    }
    *size = SizeofResource(NULL, res);
    mem = LoadResource(NULL, res);
    if (mem == NULL) {
        return 0;
    }
    *data = (const unsigned char*)LockResource(mem);
    return *data != NULL && *size > 0;
}

/* Ask the shell for a folder such as Program Files or the Start menu. */
static int shell_folder(int id, char* out, int size) {
    LPITEMIDLIST pidl;

    out[0] = 0;
    if (SHGetSpecialFolderLocation(NULL, id, &pidl) != S_OK) {
        return 0;
    }
    if (!SHGetPathFromIDListA(pidl, out)) {
        CoTaskMemFree(pidl);
        out[0] = 0;
        return 0;
    }
    CoTaskMemFree(pidl);
    out[size - 1] = 0;
    return 1;
}

/* The folder where the program goes. */
static void install_dir(char* out, int size) {
    char base[LS_SHORT];
    DWORD n;

    if (shell_folder(CSIDL_PROGRAM_FILES, base, (int)sizeof(base))) {
        wsprintfA(out, "%s\\LegacyShot", base);
        return;
    }
    n = GetEnvironmentVariableA("ProgramFiles", base, (DWORD)sizeof(base));
    if (n > 0 && n < (DWORD)sizeof(base)) {
        wsprintfA(out, "%s\\LegacyShot", base);
        return;
    }
    lstrcpynA(out, "C:\\Program Files\\LegacyShot", size);
}

/* The Start menu folder of this user. out is empty when it fails. */
static void menu_dir(char* out, int size) {
    char base[LS_SHORT];

    if (!shell_folder(CSIDL_PROGRAMS, base, (int)sizeof(base))) {
        out[0] = 0;
        return;
    }
    wsprintfA(out, "%s\\LegacyShot", base);
    out[size - 1] = 0;
}

/* Make one folder. An existing folder is fine. */
static int make_dir(const char* path) {
    if (!CreateDirectoryA(path, NULL)) {
        return GetLastError() == ERROR_ALREADY_EXISTS;
    }
    return 1;
}

/* Write a whole buffer to a new file. Return 1 on success. */
static int write_file(const char* path, const unsigned char* data, DWORD size) {
    HANDLE file;
    DWORD done;
    DWORD left;
    int ok;

    SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
    file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }
    ok = 1;
    left = size;
    while (left > 0) {
        done = 0;
        if (!WriteFile(file, data, left, &done, NULL) || done == 0) {
            ok = 0;
            break;
        }
        data += done;
        left -= done;
    }
    CloseHandle(file);
    return ok;
}

/* Ask a running copy to exit, and wait a moment. */
static void stop_app(const char* dir) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char cmd[LS_PATH + 40];

    wsprintfA(cmd, "\"%s\\LegacyShot.exe\" /quit", dir);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 5000);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    Sleep(300);
}

static void reg_str(const char* sub, const char* name, const char* value) {
    HKEY key;

    if (RegCreateKeyExA(HKEY_CURRENT_USER, sub, 0, "", 0, KEY_WRITE, NULL, &key,
                        NULL) == ERROR_SUCCESS) {
        RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value,
                       (DWORD)lstrlenA(value) + 1);
        RegCloseKey(key);
    }
}

static void reg_dword(const char* sub, const char* name, DWORD value) {
    HKEY key;

    if (RegCreateKeyExA(HKEY_CURRENT_USER, sub, 0, "", 0, KEY_WRITE, NULL, &key,
                        NULL) == ERROR_SUCCESS) {
        RegSetValueExA(key, name, 0, REG_DWORD, (const BYTE*)&value,
                       (DWORD)sizeof(value));
        RegCloseKey(key);
    }
}

/* Delete a key and all the keys below it. */
static void reg_del_tree(const char* sub) {
    HKEY key;
    char child[256];
    char path[LS_PATH];
    DWORD size;

    if (RegOpenKeyExA(HKEY_CURRENT_USER, sub, 0, KEY_READ | KEY_WRITE, &key) !=
        ERROR_SUCCESS) {
        return;
    }
    /* Always take the first child: a deleted child moves the next one up. */
    for (;;) {
        size = (DWORD)sizeof(child);
        if (RegEnumKeyExA(key, 0, child, &size, NULL, NULL, NULL, NULL) !=
            ERROR_SUCCESS) {
            break;
        }
        wsprintfA(path, "%s\\%s", sub, child);
        reg_del_tree(path);
    }
    RegCloseKey(key);
    RegDeleteKeyA(HKEY_CURRENT_USER, sub);
}

static void reg_del_value(const char* sub, const char* name) {
    HKEY key;

    if (RegOpenKeyExA(HKEY_CURRENT_USER, sub, 0, KEY_WRITE, &key) ==
        ERROR_SUCCESS) {
        RegDeleteValueA(key, name);
        RegCloseKey(key);
    }
}

/* Make one shortcut file with the shell link object. */
static int save_link(const char* lnk, const char* target, const char* workdir,
                     const char* args) {
    static const GUID clsid = {
        0x00021401, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
    static const GUID iid_link = {
        0x000214EE, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
    static const GUID iid_persist = {
        0x0000010B, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
    IShellLinkA* link;
    IPersistFile* file;
    WCHAR wide[LS_PATH];
    int ok;

    ok = 0;
    if (CoCreateInstance(&clsid, NULL, CLSCTX_INPROC_SERVER, &iid_link,
                         (void**)&link) != S_OK) {
        return 0;
    }
    link->lpVtbl->SetPath(link, target);
    link->lpVtbl->SetWorkingDirectory(link, workdir);
    link->lpVtbl->SetIconLocation(link, target, 0);
    if (args != NULL) {
        link->lpVtbl->SetArguments(link, args);
    }
    if (link->lpVtbl->QueryInterface(link, &iid_persist, (void**)&file) ==
        S_OK) {
        MultiByteToWideChar(CP_ACP, 0, lnk, -1, wide, LS_PATH);
        ok = file->lpVtbl->Save(file, wide, TRUE) == S_OK;
        file->lpVtbl->Release(file);
    }
    link->lpVtbl->Release(link);
    return ok;
}

/* Start menu group with the program and the uninstaller. */
static void make_shortcuts(const char* dir) {
    char menu[LS_SHORT];
    char group[LS_PATH];
    char exe[LS_PATH];
    char uninst[LS_PATH];
    char lnk[LS_PATH];

    menu_dir(menu, (int)sizeof(menu));
    if (menu[0] == 0) {
        return;
    }
    wsprintfA(group, "%s", menu);
    make_dir(group);
    wsprintfA(exe, "%s\\LegacyShot.exe", dir);
    wsprintfA(uninst, "%s\\uninstall.exe", dir);
    wsprintfA(lnk, "%s\\LegacyShot.lnk", group);
    save_link(lnk, exe, dir, NULL);
    wsprintfA(lnk, "%s\\Uninstall LegacyShot.lnk", group);
    save_link(lnk, uninst, dir, "/uninstall");
}

static void remove_shortcuts(void) {
    char menu[LS_SHORT];
    char group[LS_PATH];
    char lnk[LS_PATH];

    menu_dir(menu, (int)sizeof(menu));
    if (menu[0] == 0) {
        return;
    }
    wsprintfA(group, "%s", menu);
    wsprintfA(lnk, "%s\\LegacyShot.lnk", group);
    DeleteFileA(lnk);
    wsprintfA(lnk, "%s\\Uninstall LegacyShot.lnk", group);
    DeleteFileA(lnk);
    RemoveDirectoryA(group);
}

/* Write the file types, the uninstall entry and the Start menu links. */
static void write_registry(const char* dir) {
    char exe[LS_PATH];
    char uninst[LS_PATH];
    char ico[LS_PATH];
    char cmd[LS_PATH + 40];

    wsprintfA(exe, "%s\\LegacyShot.exe", dir);
    wsprintfA(uninst, "%s\\uninstall.exe", dir);
    wsprintfA(cmd, "\"%s\" \"%%1\"", exe);

    reg_str("Software\\LegacyShot", "InstallDir", dir);

    /* The picture and video icons, so the shell shows a different icon
       for each file type. */
    wsprintfA(ico, "%s\\picture.ico", dir);
    reg_str("Software\\Classes\\LegacyShot.Picture", "", "Picture");
    reg_str("Software\\Classes\\LegacyShot.Picture\\DefaultIcon", "", ico);
    reg_str("Software\\Classes\\LegacyShot.Picture\\shell\\open\\command", "",
            cmd);
    wsprintfA(ico, "%s\\video.ico", dir);
    reg_str("Software\\Classes\\LegacyShot.Video", "", "Video");
    reg_str("Software\\Classes\\LegacyShot.Video\\DefaultIcon", "", ico);
    reg_str("Software\\Classes\\LegacyShot.Video\\shell\\open\\command", "",
            cmd);
    reg_str("Software\\Classes\\Applications\\LegacyShot.exe",
            "FriendlyAppName", "LegacyShot");
    reg_str(
        "Software\\Classes\\Applications\\LegacyShot.exe\\shell\\open\\"
        "command",
        "", cmd);
    reg_str("Software\\Classes\\Applications\\LegacyShot.exe\\SupportedTypes",
            ".bmp", "");
    reg_str("Software\\Classes\\Applications\\LegacyShot.exe\\SupportedTypes",
            ".png", "");
    reg_str("Software\\Classes\\Applications\\LegacyShot.exe\\SupportedTypes",
            ".gif", "");
    reg_str("Software\\Classes\\Applications\\LegacyShot.exe\\SupportedTypes",
            ".jpg", "");
    reg_str("Software\\Classes\\Applications\\LegacyShot.exe\\SupportedTypes",
            ".jpeg", "");
    reg_str("Software\\Classes\\Applications\\LegacyShot.exe\\SupportedTypes",
            ".avi", "");
    reg_str("Software\\Classes\\.bmp\\OpenWithProgids", "LegacyShot.Picture",
            "");
    reg_str("Software\\Classes\\.png\\OpenWithProgids", "LegacyShot.Picture",
            "");
    reg_str("Software\\Classes\\.gif\\OpenWithProgids", "LegacyShot.Picture",
            "");
    reg_str("Software\\Classes\\.jpg\\OpenWithProgids", "LegacyShot.Picture",
            "");
    reg_str("Software\\Classes\\.jpeg\\OpenWithProgids", "LegacyShot.Picture",
            "");
    reg_str("Software\\Classes\\.avi\\OpenWithProgids", "LegacyShot.Video", "");

    reg_str(
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
        "LegacyShot",
        "DisplayName", "LegacyShot");
    reg_str(
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
        "LegacyShot",
        "DisplayVersion", LS_VERSION);
    reg_str(
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
        "LegacyShot",
        "Publisher", "LegacyShot");
    reg_str(
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
        "LegacyShot",
        "DisplayIcon", exe);
    wsprintfA(cmd, "\"%s\" /uninstall", uninst);
    reg_str(
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
        "LegacyShot",
        "UninstallString", cmd);
    reg_dword(
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
        "LegacyShot",
        "NoModify", 1);
    reg_dword(
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
        "LegacyShot",
        "NoRepair", 1);
}

static void remove_registry(void) {
    reg_del_tree("Software\\Classes\\LegacyShot.Picture");
    reg_del_tree("Software\\Classes\\LegacyShot.Video");
    reg_del_tree("Software\\Classes\\Applications\\LegacyShot.exe");
    reg_del_value("Software\\Classes\\.bmp\\OpenWithProgids",
                  "LegacyShot.Picture");
    reg_del_value("Software\\Classes\\.png\\OpenWithProgids",
                  "LegacyShot.Picture");
    reg_del_value("Software\\Classes\\.gif\\OpenWithProgids",
                  "LegacyShot.Picture");
    reg_del_value("Software\\Classes\\.jpg\\OpenWithProgids",
                  "LegacyShot.Picture");
    reg_del_value("Software\\Classes\\.jpeg\\OpenWithProgids",
                  "LegacyShot.Picture");
    reg_del_value("Software\\Classes\\.avi\\OpenWithProgids",
                  "LegacyShot.Video");
    reg_del_value("Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                  "LegacyShot");
    reg_del_tree("Software\\LegacyShot");
    reg_del_tree(
        "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
        "LegacyShot");
}

/* Delete the running setup file. Some systems hold it until a restart. */
static void remove_self(const char* path) {
    typedef BOOL(WINAPI * ls_delay_fn)(LPCSTR, LPCSTR, DWORD);
    HMODULE lib;
    FARPROC proc;
    ls_delay_fn late;

    if (DeleteFileA(path)) {
        return;
    }
    lib = GetModuleHandleA("kernel32.dll");
    if (lib == NULL) {
        return;
    }
    proc = GetProcAddress(lib, "MoveFileExA");
    if (proc == NULL) {
        return;
    }
    late = NULL;
    memcpy(&late, &proc, sizeof(late));
    if (late != NULL) {
        late(path, NULL, 4); /* MOVEFILE_DELAY_UNTIL_REBOOT */
    }
}

static int do_uninstall(void) {
    char dir[LS_PATH];
    char path[LS_PATH];
    char text[LS_PATH + 160];
    DWORD attr;
    int i;

    if (!ask("Remove LegacyShot and its settings?")) {
        return 0;
    }
    install_dir(dir, (int)sizeof(dir));
    stop_app(dir);

    wsprintfA(path, "%s\\LegacyShot.exe", dir);
    SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
    for (i = 0; i < 10; ++i) {
        DeleteFileA(path);
        attr = GetFileAttributesA(path);
        if (attr == 0xFFFFFFFFUL) {
            break;
        }
        Sleep(300);
    }
    wsprintfA(path, "%s\\picture.ico", dir);
    DeleteFileA(path);
    wsprintfA(path, "%s\\video.ico", dir);
    DeleteFileA(path);
    remove_shortcuts();
    remove_registry();
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);

    wsprintfA(path, "%s\\uninstall.exe", dir);
    attr = GetFileAttributesA(path);
    if (attr != 0xFFFFFFFFUL) {
        remove_self(path);
    }
    RemoveDirectoryA(dir);
    wsprintfA(text,
              "LegacyShot is removed.\n\n"
              "If the folder %s is still there, delete it after the next "
              "restart.",
              dir);
    inform(text);
    return 0;
}

static int do_install(void) {
    const unsigned char* data;
    DWORD size;
    char dir[LS_PATH];
    char exe[LS_PATH];
    char ico[LS_PATH];
    char uninst[LS_PATH];
    char self[LS_PATH];
    char text[300];
    int yes;

    if (!get_resource(IDR_PAYLOAD, &data, &size)) {
        fail("The setup file is damaged. Download it again.");
        return 0;
    }
    install_dir(dir, (int)sizeof(dir));
    wsprintfA(text,
              "Install LegacyShot %s?\n\n"
              "The program goes into:\n%s",
              LS_VERSION, dir);
    if (!ask(text)) {
        return 0;
    }

    stop_app(dir);
    if (!make_dir(dir)) {
        fail(
            "Could not make the program folder. Run the setup again as an "
            "administrator.");
        return 0;
    }
    wsprintfA(exe, "%s\\LegacyShot.exe", dir);
    if (!write_file(exe, data, size)) {
        fail(
            "Could not write the program file. Check the free space, or run "
            "the setup again as an administrator.");
        return 0;
    }
    if (get_resource(IDR_PICTURE, &data, &size)) {
        wsprintfA(ico, "%s\\picture.ico", dir);
        write_file(ico, data, size);
    }
    if (get_resource(IDR_VIDEO, &data, &size)) {
        wsprintfA(ico, "%s\\video.ico", dir);
        write_file(ico, data, size);
    }
    GetModuleFileNameA(NULL, self, (DWORD)sizeof(self));
    wsprintfA(uninst, "%s\\uninstall.exe", dir);
    CopyFileA(self, uninst, FALSE);

    write_registry(dir);
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
    CoInitialize(NULL);
    make_shortcuts(dir);
    CoUninitialize();

    yes = ask("LegacyShot is installed. Start it now?");
    if (yes && !quiet) {
        ShellExecuteA(NULL, "open", exe, NULL, dir, SW_SHOWNORMAL);
    }
    return 0;
}

/* Return 1 when the command line holds the switch, such as /uninstall. */
static int has_arg(const char* arg) {
    char cmd[512];
    char word[40];
    int i;
    int j;

    lstrcpynA(cmd, GetCommandLineA(), (int)sizeof(cmd));
    for (i = 0; cmd[i] != 0; ++i) {
        if (cmd[i] != '/' && cmd[i] != '-') {
            continue;
        }
        j = 0;
        while (cmd[i + j] != 0 && cmd[i + j] != ' ' &&
               j < (int)sizeof(word) - 1) {
            word[j] = cmd[i + j];
            ++j;
        }
        word[j] = 0;
        if (lstrcmpiA(word, arg) == 0) {
            return 1;
        }
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nShowCmd) {
    (void)hInstance;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nShowCmd;

    quiet = has_arg("/quiet") || has_arg("-quiet");
    if (has_arg("/uninstall") || has_arg("-uninstall")) {
        return do_uninstall();
    }
    return do_install();
}
