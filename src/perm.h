#ifndef PERM_H
#define PERM_H

#include "fs.h"

#define PERM_READ  4
#define PERM_WRITE 2
#define PERM_EXEC  1

/* Permission conversion and checking */
void perm_to_string(mode_t perm, InodeType type, char *out);
int  perm_check(Inode *inode, int op);
int  chmod_inode(Filesystem *fs, int inode_id, mode_t new_perm);

#endif
