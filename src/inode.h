#ifndef INODE_H
#define INODE_H

#include "fs.h"

/* Inode creation and initialization */
Inode* inode_create(int id, InodeType type, const char *name, mode_t perm, int parent_id);
void   inode_free(Inode *inode);

#endif
