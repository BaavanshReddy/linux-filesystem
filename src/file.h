#ifndef FILE_H
#define FILE_H

#include "fs.h"
#include <stddef.h>

/* File operations */
int  file_create(Filesystem *fs, int parent_id, const char *name, mode_t perm);
int  file_write(Filesystem *fs, int inode_id, const char *data, size_t len);
int  file_read(Filesystem *fs, int inode_id, char *buf, size_t max_len);
int  file_delete(Filesystem *fs, int parent_id, const char *name);

#endif
