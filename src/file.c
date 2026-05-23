#include "file.h"
#include "dir.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

int file_create(Filesystem *fs, int parent_id, const char *name, mode_t perm) {
    Inode *parent = fs_get_inode(fs, parent_id);
    if (!parent || parent->type != INODE_DIR) {
        return -1;
    }

    /* Check if name already exists */
    for (int i = 0; i < parent->num_children; i++) {
        Inode *child = fs_get_inode(fs, parent->children[i]);
        if (child && strcmp(child->name, name) == 0) {
            return -1;
        }
    }

    Inode *new_file = fs_alloc_inode(fs);
    if (!new_file) {
        return -1;
    }

    new_file->type = INODE_FILE;
    strncpy(new_file->name, name, MAX_NAME - 1);
    new_file->permissions = perm;
    new_file->owner = 0;
    new_file->created_at = time(NULL);
    new_file->modified_at = time(NULL);
    new_file->parent_id = parent_id;
    new_file->data_size = 0;
    memset(new_file->data, 0, MAX_DATA);

    if (dir_add_child(fs, parent_id, new_file->id) < 0) {
        new_file->in_use = 0;
        return -1;
    }

    return new_file->id;
}

int file_write(Filesystem *fs, int inode_id, const char *data, size_t len) {
    Inode *inode = fs_get_inode(fs, inode_id);
    if (!inode || inode->type != INODE_FILE) {
        return -1;
    }

    if (len > MAX_DATA) {
        len = MAX_DATA;
    }

    memcpy(inode->data, data, len);
    inode->data_size = len;
    inode->modified_at = time(NULL);
    return len;
}

int file_read(Filesystem *fs, int inode_id, char *buf, size_t max_len) {
    Inode *inode = fs_get_inode(fs, inode_id);
    if (!inode || inode->type != INODE_FILE) {
        return -1;
    }

    size_t to_read = inode->data_size < max_len ? inode->data_size : max_len;
    memcpy(buf, inode->data, to_read);
    buf[to_read] = '\0';
    return to_read;
}

int file_delete(Filesystem *fs, int parent_id, const char *name) {
    Inode *parent = fs_get_inode(fs, parent_id);
    if (!parent || parent->type != INODE_DIR) {
        return -1;
    }

    Inode *target = NULL;
    int target_id = -1;

    for (int i = 0; i < parent->num_children; i++) {
        Inode *child = fs_get_inode(fs, parent->children[i]);
        if (child && strcmp(child->name, name) == 0) {
            target = child;
            target_id = child->id;
            break;
        }
    }

    if (!target || target->type != INODE_FILE) {
        return -1;
    }

    if (dir_remove_child(fs, parent_id, target_id) < 0) {
        return -1;
    }

    target->in_use = 0;
    memset(target->data, 0, MAX_DATA);
    target->data_size = 0;
    return 0;
}
