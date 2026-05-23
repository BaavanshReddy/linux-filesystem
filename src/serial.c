#include "serial.h"
#include <stdio.h>
#include <string.h>

int fs_save(Filesystem *fs, const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (!f) {
        return -1;
    }

    /* Write header */
    size_t written = fwrite(fs->fs_name, sizeof(char), 64, f);
    if (written != 64) {
        fclose(f);
        return -1;
    }

    written = fwrite(&fs->next_id, sizeof(int), 1, f);
    if (written != 1) {
        fclose(f);
        return -1;
    }

    written = fwrite(&fs->root_id, sizeof(int), 1, f);
    if (written != 1) {
        fclose(f);
        return -1;
    }

    /* Write inodes */
    for (int i = 0; i < MAX_INODES; i++) {
        written = fwrite(&fs->inodes[i], sizeof(Inode), 1, f);
        if (written != 1) {
            fclose(f);
            return -1;
        }
    }

    fclose(f);
    return 0;
}

int fs_load(Filesystem *fs, const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) {
        return -1;
    }

    /* Read header */
    size_t read_count = fread(fs->fs_name, sizeof(char), 64, f);
    if (read_count != 64) {
        fclose(f);
        return -1;
    }

    read_count = fread(&fs->next_id, sizeof(int), 1, f);
    if (read_count != 1) {
        fclose(f);
        return -1;
    }

    read_count = fread(&fs->root_id, sizeof(int), 1, f);
    if (read_count != 1) {
        fclose(f);
        return -1;
    }

    /* Read inodes */
    for (int i = 0; i < MAX_INODES; i++) {
        read_count = fread(&fs->inodes[i], sizeof(Inode), 1, f);
        if (read_count != 1) {
            fclose(f);
            return -1;
        }
    }

    fclose(f);
    return 0;
}
