#ifndef FS_H
#define FS_H

#include <time.h>
#include <sys/types.h>

#define MAX_INODES   128
#define MAX_NAME     64
#define MAX_DATA     4096
#define MAX_CHILDREN 32
#define MAX_PATH     256

typedef enum {
    INODE_FILE,
    INODE_DIR
} InodeType;

typedef struct {
    int       id;
    InodeType type;
    char      name[MAX_NAME];
    mode_t    permissions;
    uid_t     owner;
    time_t    created_at;
    time_t    modified_at;
    int       parent_id;

    /* For files */
    size_t    data_size;
    char      data[MAX_DATA];

    /* For directories */
    int       children[MAX_CHILDREN];
    int       num_children;

    int       in_use;
} Inode;

typedef struct {
    Inode inodes[MAX_INODES];
    int   next_id;
    int   root_id;
    char  fs_name[64];
} Filesystem;

/* Initialization */
void fs_init(Filesystem *fs, const char *name);

/* Inode allocation and lookup */
Inode* fs_alloc_inode(Filesystem *fs);
Inode* fs_get_inode(Filesystem *fs, int id);

/* Path resolution */
Inode* fs_find_by_path(Filesystem *fs, const char *path);
Inode* fs_find_by_path_relative(Filesystem *fs, int cwd_id, const char *path);

/* Tree printing */
void fs_print_tree(Filesystem *fs, int inode_id, int depth);

/* Helper functions for main.c */
Inode* fs_find_parent_by_path(Filesystem *fs, const char *path);
Inode* fs_find_parent_by_path_relative(Filesystem *fs, int cwd_id, const char *path);
char* fs_get_basename(const char *path);
void fs_build_path(Filesystem *fs, int inode_id, char *out, size_t max_len);

#endif
