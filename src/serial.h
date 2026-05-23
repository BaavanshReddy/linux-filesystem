#ifndef SERIAL_H
#define SERIAL_H

#include "fs.h"

/* Serialization */
int fs_save(Filesystem *fs, const char *filename);
int fs_load(Filesystem *fs, const char *filename);

#endif
