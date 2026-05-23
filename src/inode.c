#include "inode.h"
#include <string.h>
#include <stdlib.h>
#include <time.h>

Inode* inode_create(int id, InodeType type, const char *name, mode_t perm, int parent_id) {
    Inode *inode = (Inode*)malloc(sizeof(Inode));
    if (!inode) return NULL;

    memset(inode, 0, sizeof(Inode));
    inode->id = id;
    inode->type = type;
    strncpy(inode->name, name, MAX_NAME - 1);
    inode->permissions = perm;
    inode->owner = 0;
    inode->created_at = time(NULL);
    inode->modified_at = time(NULL);
    inode->parent_id = parent_id;
    inode->in_use = 1;

    if (type == INODE_DIR) {
        inode->num_children = 0;
    } else {
        inode->data_size = 0;
    }

    return inode;
}

void inode_free(Inode *inode) {
    if (inode) {
        free(inode);
    }
}
