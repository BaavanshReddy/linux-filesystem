#ifndef DIR_H
#define DIR_H

#include "fs.h"

/* Directory operations */
int  dir_mkdir(Filesystem *fs, int parent_id, const char *name, mode_t perm);
int  dir_rmdir(Filesystem *fs, int parent_id, const char *name);
void dir_ls(Filesystem *fs, int dir_id, int show_all);
void dir_ls_long(Filesystem *fs, int dir_id, int show_all);

/* Child management */
int  dir_add_child(Filesystem *fs, int dir_id, int child_id);
int  dir_remove_child(Filesystem *fs, int dir_id, int child_id);
int  dir_has_children(Filesystem *fs, int dir_id);

#endif
