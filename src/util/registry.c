/* Registry helpers. */
#include "util/registry.h"

/* Open a key for reading or writing. */
static int reg_open(HKEY root, const char* subkey, REGSAM access, HKEY* out) {
    HKEY key;

    if (RegOpenKeyExA(root, subkey, 0, access, &key) != ERROR_SUCCESS) {
        return 0;
    }
    *out = key;
    return 1;
}

/* Return 1 if the key exists. */
int reg_key_exists(HKEY root, const char* subkey) {
    HKEY key;

    if (!reg_open(root, subkey, KEY_READ, &key)) {
        return 0;
    }
    RegCloseKey(key);
    return 1;
}

/* Read a number value. */
int reg_read_dword(HKEY root, const char* subkey, const char* name,
                   DWORD* out) {
    HKEY key;
    DWORD type;
    DWORD size;
    DWORD data;
    LONG rc;

    if (!reg_open(root, subkey, KEY_READ, &key)) {
        return 0;
    }
    type = 0;
    size = (DWORD)sizeof(data);
    rc = RegQueryValueExA(key, name, NULL, &type, (LPBYTE)&data, &size);
    RegCloseKey(key);
    if (rc != ERROR_SUCCESS || type != REG_DWORD || size != sizeof(data)) {
        return 0;
    }
    *out = data;
    return 1;
}

/* Read a string value. */
int reg_read_string(HKEY root, const char* subkey, const char* name, char* buf,
                    DWORD size) {
    HKEY key;
    DWORD type;
    DWORD len;
    LONG rc;

    if (!reg_open(root, subkey, KEY_READ, &key)) {
        return 0;
    }
    type = 0;
    len = size;
    rc = RegQueryValueExA(key, name, NULL, &type, (LPBYTE)buf, &len);
    RegCloseKey(key);
    if (rc != ERROR_SUCCESS || type != REG_SZ || len < 2) {
        return 0;
    }
    buf[size - 1] = 0;
    return 1;
}

/* Write a number value. */
int reg_write_dword(HKEY root, const char* subkey, const char* name,
                    DWORD value) {
    HKEY key;
    DWORD disp;
    LONG rc;

    rc = RegCreateKeyExA(root, subkey, 0, "", 0, KEY_WRITE, NULL, &key, &disp);
    if (rc != ERROR_SUCCESS) {
        return 0;
    }
    rc = RegSetValueExA(key, name, 0, REG_DWORD, (const BYTE*)&value,
                        (DWORD)sizeof(value));
    RegCloseKey(key);
    return rc == ERROR_SUCCESS;
}

/* Write a string value. */
int reg_write_string(HKEY root, const char* subkey, const char* name,
                     const char* value) {
    HKEY key;
    DWORD disp;
    DWORD len;
    LONG rc;

    rc = RegCreateKeyExA(root, subkey, 0, "", 0, KEY_WRITE, NULL, &key, &disp);
    if (rc != ERROR_SUCCESS) {
        return 0;
    }
    len = (DWORD)lstrlenA(value) + 1;
    rc = RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value, len);
    RegCloseKey(key);
    return rc == ERROR_SUCCESS;
}

/* Delete one value. */
int reg_delete_value(HKEY root, const char* subkey, const char* name) {
    HKEY key;
    LONG rc;

    if (!reg_open(root, subkey, KEY_SET_VALUE, &key)) {
        return 1;
    }
    rc = RegDeleteValueA(key, name);
    RegCloseKey(key);
    return rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND;
}
