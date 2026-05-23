#include "perm.h"
#include <stdio.h>
#include <string.h>

void perm_to_string(mode_t perm, InodeType type, char *out) {
    char *p = out;

    /* Type indicator */
    if (type == INODE_DIR) {
        *p++ = 'd';
    } else {
        *p++ = '-';
    }

    /* Owner permissions */
    *p++ = (perm & 0400) ? 'r' : '-';
    *p++ = (perm & 0200) ? 'w' : '-';
    *p++ = (perm & 0100) ? 'x' : '-';

    /* Group permissions */
    *p++ = (perm & 0040) ? 'r' : '-';
    *p++ = (perm & 0020) ? 'w' : '-';
    *p++ = (perm & 0010) ? 'x' : '-';

    /* Other permissions */
    *p++ = (perm & 0004) ? 'r' : '-';
    *p++ = (perm & 0002) ? 'w' : '-';
    *p++ = (perm & 0001) ? 'x' : '-';

    *p = '\0';
}

int perm_check(Inode *inode, int op) {
    if (!inode) return 0;

    /* Simple check: owner can always read/write/exec own files */
    mode_t perm = inode->permissions;

    if (op == PERM_READ) {
        return (perm & 0400) != 0;
    } else if (op == PERM_WRITE) {
        return (perm & 0200) != 0;
    } else if (op == PERM_EXEC) {
        return (perm & 0100) != 0;
    }

    return 0;
}

int chmod_inode(Filesystem *fs, int inode_id, mode_t new_perm) {
    Inode *inode = fs_get_inode(fs, inode_id);
    if (!inode) {
        return -1;
    }

    inode->permissions = new_perm & 0777;
    inode->modified_at = time(NULL);
    return 0;
}
