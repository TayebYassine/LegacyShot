/* A list of files in one folder, sorted by name. */
#include "util/filelist.h"

#include <string.h>

#include <windows.h>

#include "util/paths.h"

/* Return 1 if the name has one of the endings. */
static int has_ext(const char* name, const char* const* exts, int count) {
    int len;
    int i;

    len = lstrlenA(name);
    for (i = 0; i < count; ++i) {
        int el;

        el = lstrlenA(exts[i]);
        if (len > el && lstrcmpiA(name + len - el, exts[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Sort the names in simple order. */
static void sort_names(struct ls_filelist* l) {
    int i;
    int j;
    char tmp[LS_FILELIST_NAME];

    for (i = 1; i < l->count; ++i) {
        lstrcpynA(tmp, l->names[i], LS_FILELIST_NAME);
        j = i - 1;
        while (j >= 0 && lstrcmpiA(l->names[j], tmp) > 0) {
            lstrcpynA(l->names[j + 1], l->names[j], LS_FILELIST_NAME);
            --j;
        }
        lstrcpynA(l->names[j + 1], tmp, LS_FILELIST_NAME);
    }
}

/* Split a full path into folder and file name. */
static void split_path(const char* path, char* folder, int folder_size,
                       char* name, int name_size) {
    int i;
    int cut;

    cut = -1;
    for (i = 0; path[i] != 0; ++i) {
        if (path[i] == '\\' || path[i] == '/') {
            cut = i;
        }
    }
    if (cut < 0) {
        folder[0] = 0;
        lstrcpynA(name, path, name_size);
        return;
    }
    if (cut > folder_size - 2) {
        cut = folder_size - 2;
    }
    memcpy(folder, path, (unsigned long)cut);
    folder[cut] = 0;
    lstrcpynA(name, path + cut + 1, name_size);
}

/* Add one name when there is room. */
static void add_name(struct ls_filelist* l, const char* name) {
    if (l->count >= LS_FILELIST_MAX) {
        return;
    }
    lstrcpynA(l->names[l->count], name, LS_FILELIST_NAME);
    ++l->count;
}

/* Read the folder and keep the files with the endings. */
int filelist_open(struct ls_filelist* l, const char* path,
                  const char* const* exts, int ext_count) {
    WIN32_FIND_DATAA fd;
    HANDLE find;
    char file[LS_FILELIST_NAME];
    char mask[LS_FILELIST_DIR + 8];
    int i;

    memset(l, 0, sizeof(*l));
    split_path(path, l->folder, LS_FILELIST_DIR, file, LS_FILELIST_NAME);
    if (!paths_join(mask, (int)sizeof(mask), l->folder, "*.*")) {
        return 0;
    }
    find = FindFirstFileA(mask, &fd);
    if (find == INVALID_HANDLE_VALUE) {
        add_name(l, file);
        return 1;
    }
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            continue;
        }
        if (!has_ext(fd.cFileName, exts, ext_count)) {
            continue;
        }
        add_name(l, fd.cFileName);
    } while (FindNextFileA(find, &fd));
    FindClose(find);

    sort_names(l);
    l->cur = 0;
    for (i = 0; i < l->count; ++i) {
        if (lstrcmpiA(l->names[i], file) == 0) {
            l->cur = i;
            return 1;
        }
    }
    /* The opened file is not in the list. Add it. */
    if (file[0] != 0) {
        int at;

        at = l->count;
        add_name(l, file);
        if (l->count != at) {
            sort_names(l);
            for (i = 0; i < l->count; ++i) {
                if (lstrcmpiA(l->names[i], file) == 0) {
                    l->cur = i;
                    break;
                }
            }
        }
    }
    return 1;
}

/* Build the full path of the current file. */
int filelist_path(const struct ls_filelist* l, char* out, int size) {
    if (l->count <= 0) {
        return 0;
    }
    return paths_join(out, size, l->folder, l->names[l->cur]);
}

/* Move to the next file, with wrap. */
void filelist_next(struct ls_filelist* l) {
    if (l->count <= 0) {
        return;
    }
    l->cur = (l->cur + 1) % l->count;
}

/* Move to the previous file, with wrap. */
void filelist_prev(struct ls_filelist* l) {
    if (l->count <= 0) {
        return;
    }
    l->cur = (l->cur + l->count - 1) % l->count;
}
