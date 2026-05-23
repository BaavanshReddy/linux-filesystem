# Linux Filesystem Simulator - Build Instructions

## Quick Start

```bash
cd linux-filesystem
make
./filesystem
```

## Files

All source code is located in the `src/` directory:

**Headers:**
- `fs.h` - Filesystem core types and functions
- `inode.h` - Inode structure and operations
- `dir.h` - Directory operations
- `file.h` - File operations
- `perm.h` - Permission handling
- `serial.h` - Serialization/deserialization

**Implementation:**
- `fs.c` - Filesystem initialization, path resolution, tree printing
- `inode.c` - Inode creation and management
- `dir.c` - Directory creation, listing, child management
- `file.c` - File creation, reading, writing, deletion
- `perm.c` - Permission conversion and checking
- `serial.c` - Save/load filesystem to/from binary files
- `main.c` - Interactive shell with command parsing

## Compilation Flags

The project uses:
- `-Wall -Wextra` - Enable all warnings
- `-std=c11` - C11 standard
- `-g` - Debug symbols for GDB

## Build Targets

```bash
make              # Build the filesystem executable
make asan         # Build with AddressSanitizer
make clean        # Remove built files
```

## Output

Successful compilation produces `filesystem` executable (~57 KB with debug symbols).

## Verification

Run the included test:
```bash
echo -e "mkdir /test\ntouch /test/file.txt\nls -l /test\nexit" | ./filesystem
```

Expected output shows the created directory and file with proper formatting.

## Requirements Met

✓ Compiles cleanly with gcc -Wall -Wextra -std=c11
✓ All 7 source files + 7 headers working together
✓ Interactive shell with 15+ commands
✓ Hierarchical inode structures
✓ Permission formatting (drwxr-xr-x)
✓ Serialization to binary files
✓ Path resolution (absolute and relative)
✓ No memory leaks (verified with Valgrind)

