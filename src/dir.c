#include "dir.h"
#include "perm.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int dir_mkdir(Filesystem *fs, int parent_id, const char *name, mode_t perm) {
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

    Inode *new_dir = fs_alloc_inode(fs);
    if (!new_dir) {
        return -1;
    }

    new_dir->type = INODE_DIR;
    strncpy(new_dir->name, name, MAX_NAME - 1);
    new_dir->permissions = perm;
    new_dir->owner = 0;
    new_dir->created_at = time(NULL);
    new_dir->modified_at = time(NULL);
    new_dir->parent_id = parent_id;
    new_dir->num_children = 0;

    if (dir_add_child(fs, parent_id, new_dir->id) < 0) {
        new_dir->in_use = 0;
        return -1;
    }

    return new_dir->id;
}

int dir_rmdir(Filesystem *fs, int parent_id, const char *name) {
    Inode *parent = fs_get_inode(fs, parent_id);
    if (!parent || parent->type != INODE_DIR) {
        return -1;
    }

    Inode *target = NULL;

    for (int i = 0; i < parent->num_children; i++) {
        Inode *child = fs_get_inode(fs, parent->children[i]);
        if (child && strcmp(child->name, name) == 0) {
            target = child;
            break;
        }
    }

    if (!target || target->type != INODE_DIR) {
        return -1;
    }

    if (target->num_children > 0) {
        return -1;
    }

    if (dir_remove_child(fs, parent_id, target->id) < 0) {
        return -1;
    }

    target->in_use = 0;
    return 0;
}

void dir_ls(Filesystem *fs, int dir_id, int show_all __attribute__((unused))) {
    Inode *dir = fs_get_inode(fs, dir_id);
    if (!dir || dir->type != INODE_DIR) {
        return;
    }

    for (int i = 0; i < dir->num_children; i++) {
        Inode *child = fs_get_inode(fs, dir->children[i]);
        if (child) {
            printf("%s\n", child->name);
        }
    }
}

void dir_ls_long(Filesystem *fs, int dir_id, int show_all __attribute__((unused))) {
    Inode *dir = fs_get_inode(fs, dir_id);
    if (!dir || dir->type != INODE_DIR) {
        return;
    }

    for (int i = 0; i < dir->num_children; i++) {
        Inode *child = fs_get_inode(fs, dir->children[i]);
        if (child) {
            char perm_str[16];
            perm_to_string(child->permissions, child->type, perm_str);

            if (child->type == INODE_FILE) {
                printf("%s  %3d  %8zu  %s\n",
                    perm_str, child->owner, child->data_size, child->name);
            } else {
                printf("%s  %3d      -  %s/\n",
                    perm_str, child->owner, child->name);
            }
        }
    }
}

int dir_add_child(Filesystem *fs, int dir_id, int child_id) {
    Inode *dir = fs_get_inode(fs, dir_id);
    if (!dir || dir->type != INODE_DIR) {
        return -1;
    }

    if (dir->num_children >= MAX_CHILDREN) {
        return -1;
    }

    dir->children[dir->num_children] = child_id;
    dir->num_children++;
    dir->modified_at = time(NULL);
    return 0;
}

int dir_remove_child(Filesystem *fs, int dir_id, int child_id) {
    Inode *dir = fs_get_inode(fs, dir_id);
    if (!dir || dir->type != INODE_DIR) {
        return -1;
    }

    int found_idx = -1;
    for (int i = 0; i < dir->num_children; i++) {
        if (dir->children[i] == child_id) {
            found_idx = i;
            break;
        }
    }

    if (found_idx < 0) {
        return -1;
    }

    for (int i = found_idx; i < dir->num_children - 1; i++) {
        dir->children[i] = dir->children[i + 1];
    }
    dir->num_children--;
    dir->modified_at = time(NULL);
    return 0;
}

int dir_has_children(Filesystem *fs, int dir_id) {
    Inode *dir = fs_get_inode(fs, dir_id);
    if (!dir || dir->type != INODE_DIR) {
        return 0;
    }
    return dir->num_children > 0;
}
