/* A list of files in one folder, for the viewer and the player. */
#ifndef LS_FILELIST_H
#define LS_FILELIST_H

#define LS_FILELIST_MAX 200
#define LS_FILELIST_NAME 64
#define LS_FILELIST_DIR 260

struct ls_filelist {
    char folder[LS_FILELIST_DIR];
    char names[LS_FILELIST_MAX][LS_FILELIST_NAME];
    int count;
    int cur;
};

/* Fill the list from the folder of path. exts has the file endings to
   keep, with the dot. Return 1 on success. */
int filelist_open(struct ls_filelist* l, const char* path,
                  const char* const* exts, int ext_count);

/* Path of the current file into out. Return 1 on success. */
int filelist_path(const struct ls_filelist* l, char* out, int size);

/* Move to the next or part file. The list wraps around. */
void filelist_next(struct ls_filelist* l);
void filelist_prev(struct ls_filelist* l);

#endif
