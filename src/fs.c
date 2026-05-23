#define _POSIX_C_SOURCE 200809L
#include "fs.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

void fs_init(Filesystem *fs, const char *name) {
    memset(fs, 0, sizeof(Filesystem));
    strncpy(fs->fs_name, name, sizeof(fs->fs_name) - 1);
    fs->next_id = 0;

    /* Create root directory */
    Inode *root = &fs->inodes[0];
    root->id = 0;
    root->type = INODE_DIR;
    strcpy(root->name, "/");
    root->permissions = 0755;
    root->owner = 0;
    root->created_at = time(NULL);
    root->modified_at = time(NULL);
    root->parent_id = -1;
    root->num_children = 0;
    root->in_use = 1;

    fs->root_id = 0;
    fs->next_id = 1;
}

Inode* fs_alloc_inode(Filesystem *fs) {
    if (fs->next_id >= MAX_INODES) {
        return NULL;
    }

    for (int i = 0; i < MAX_INODES; i++) {
        if (!fs->inodes[i].in_use) {
            fs->inodes[i].id = i;
            fs->inodes[i].in_use = 1;
            if (i >= fs->next_id) {
                fs->next_id = i + 1;
            }
            return &fs->inodes[i];
        }
    }
    return NULL;
}

Inode* fs_get_inode(Filesystem *fs, int id) {
    if (id < 0 || id >= MAX_INODES) {
        return NULL;
    }
    if (!fs->inodes[id].in_use) {
        return NULL;
    }
    return &fs->inodes[id];
}

static int is_absolute_path(const char *path) {
    return path && path[0] == '/';
}

static char** split_path(const char *path, int *count) {
    char *dup = strdup(path);
    if (!dup) return NULL;

    char **parts = (char**)malloc(sizeof(char*) * 64);
    if (!parts) {
        free(dup);
        return NULL;
    }

    int idx = 0;
    char *saveptr;
    char *token = strtok_r(dup, "/", &saveptr);

    while (token && idx < 64) {
        if (strlen(token) > 0) {
            parts[idx] = strdup(token);
            idx++;
        }
        token = strtok_r(NULL, "/", &saveptr);
    }

    free(dup);
    *count = idx;
    return parts;
}

static void free_path_parts(char **parts, int count) {
    for (int i = 0; i < count; i++) {
        free(parts[i]);
    }
    free(parts);
}

Inode* fs_find_by_path(Filesystem *fs, const char *path) {
    if (!path || strlen(path) == 0) {
        return NULL;
    }

    if (strcmp(path, "/") == 0) {
        return &fs->inodes[fs->root_id];
    }

    int count = 0;
    char **parts = split_path(path, &count);
    if (!parts || count == 0) {
        if (parts) free_path_parts(parts, count);
        return NULL;
    }

    Inode *current = &fs->inodes[fs->root_id];

    for (int i = 0; i < count; i++) {
        if (current->type != INODE_DIR) {
            free_path_parts(parts, count);
            return NULL;
        }

        Inode *found = NULL;
        for (int j = 0; j < current->num_children; j++) {
            int child_id = current->children[j];
            Inode *child = fs_get_inode(fs, child_id);
            if (child && strcmp(child->name, parts[i]) == 0) {
                found = child;
                break;
            }
        }

        if (!found) {
            free_path_parts(parts, count);
            return NULL;
        }

        current = found;
    }

    free_path_parts(parts, count);
    return current;
}

Inode* fs_find_by_path_relative(Filesystem *fs, int cwd_id, const char *path) {
    if (!path || strlen(path) == 0) {
        return NULL;
    }

    if (is_absolute_path(path)) {
        return fs_find_by_path(fs, path);
    }

    Inode *cwd = fs_get_inode(fs, cwd_id);
    if (!cwd || cwd->type != INODE_DIR) {
        return NULL;
    }

    int count = 0;
    char **parts = split_path(path, &count);
    if (!parts || count == 0) {
        if (parts) free_path_parts(parts, count);
        return NULL;
    }

    Inode *current = cwd;

    for (int i = 0; i < count; i++) {
        if (current->type != INODE_DIR) {
            free_path_parts(parts, count);
            return NULL;
        }

        Inode *found = NULL;
        for (int j = 0; j < current->num_children; j++) {
            int child_id = current->children[j];
            Inode *child = fs_get_inode(fs, child_id);
            if (child && strcmp(child->name, parts[i]) == 0) {
                found = child;
                break;
            }
        }

        if (!found) {
            free_path_parts(parts, count);
            return NULL;
        }

        current = found;
    }

    free_path_parts(parts, count);
    return current;
}

void fs_print_tree(Filesystem *fs, int inode_id, int depth) {
    Inode *inode = fs_get_inode(fs, inode_id);
    if (!inode) return;

    for (int i = 0; i < depth; i++) {
        printf("  ");
    }

    if (inode->type == INODE_DIR) {
        printf("[%s/]\n", inode->name);
        for (int i = 0; i < inode->num_children; i++) {
            fs_print_tree(fs, inode->children[i], depth + 1);
        }
    } else {
        printf("%s (%zu bytes)\n", inode->name, inode->data_size);
    }
}

static char* get_parent_path(const char *path) {
    char *dup = strdup(path);
    if (!dup) return NULL;

    int len = strlen(dup);
    if (len > 0 && dup[len - 1] == '/') {
        dup[len - 1] = '\0';
        len--;
    }

    int last_slash = -1;
    for (int i = len - 1; i >= 0; i--) {
        if (dup[i] == '/') {
            last_slash = i;
            break;
        }
    }

    if (last_slash == 0) {
        free(dup);
        return strdup("/");
    } else if (last_slash > 0) {
        dup[last_slash] = '\0';
        char *result = strdup(dup);
        free(dup);
        return result;
    }

    free(dup);
    return NULL;
}

static char* get_basename(const char *path) {
    char *dup = strdup(path);
    if (!dup) return NULL;

    int len = strlen(dup);
    if (len > 0 && dup[len - 1] == '/') {
        dup[len - 1] = '\0';
        len--;
    }

    int last_slash = -1;
    for (int i = len - 1; i >= 0; i--) {
        if (dup[i] == '/') {
            last_slash = i;
            break;
        }
    }

    char *result;
    if (last_slash < 0) {
        result = strdup(dup);
    } else {
        result = strdup(&dup[last_slash + 1]);
    }

    free(dup);
    return result;
}

Inode* fs_find_parent_by_path(Filesystem *fs, const char *path) {
    char *parent_path = get_parent_path(path);
    if (!parent_path) return NULL;

    Inode *parent = fs_find_by_path(fs, parent_path);
    free(parent_path);
    return parent;
}

Inode* fs_find_parent_by_path_relative(Filesystem *fs, int cwd_id, const char *path) {
    char *parent_path = get_parent_path(path);
    if (!parent_path) return NULL;

    Inode *parent = fs_find_by_path_relative(fs, cwd_id, parent_path);
    free(parent_path);
    return parent;
}

char* fs_get_basename(const char *path) {
    return get_basename(path);
}

void fs_build_path(Filesystem *fs, int inode_id, char *out, size_t max_len) {
    Inode *inode = fs_get_inode(fs, inode_id);
    if (!inode) {
        out[0] = '\0';
        return;
    }

    if (inode_id == fs->root_id) {
        snprintf(out, max_len, "/");
        return;
    }

    char path[MAX_PATH] = "";
    Inode *current = inode;

    while (current && current->id != fs->root_id) {
        char temp[MAX_PATH];
        snprintf(temp, sizeof(temp), "/%s%s", current->name, path);
        strncpy(path, temp, sizeof(path) - 1);
        current = fs_get_inode(fs, current->parent_id);
    }

    if (path[0] == '\0') {
        path[0] = '/';
        path[1] = '\0';
    }

    strncpy(out, path, max_len - 1);
    out[max_len - 1] = '\0';
}
