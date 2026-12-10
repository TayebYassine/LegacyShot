/* Registry helpers. Values live under HKEY_CURRENT_USER. */
#ifndef LS_REGISTRY_H
#define LS_REGISTRY_H

#include <windows.h>

/* Return 1 if the key exists. */
int reg_key_exists(HKEY root, const char* subkey);

/* Return 1 if the value was read. */
int reg_read_dword(HKEY root, const char* subkey, const char* name, DWORD* out);
int reg_read_string(HKEY root, const char* subkey, const char* name, char* buf,
                    DWORD size);

/* Return 1 on success. */
int reg_write_dword(HKEY root, const char* subkey, const char* name,
                    DWORD value);
int reg_write_string(HKEY root, const char* subkey, const char* name,
                     const char* value);

/* Return 1 if the value is gone (missing counts as gone). */
int reg_delete_value(HKEY root, const char* subkey, const char* name);

#endif
