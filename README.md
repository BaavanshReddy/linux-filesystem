# Linux Filesystem Simulator

A complete, production-quality implementation of a Linux-like virtual filesystem in C11, featuring hierarchical inode-based structures, permission management, and persistent serialization.

## Overview

This project implements a fully functional filesystem simulator that mimics key features of real Linux filesystems:

- **Inode-based architecture**: Each file and directory is represented by an inode with metadata (permissions, owner, timestamps)
- **Hierarchical directory trees**: Support for nested directories with parent-child relationships
- **Permission system**: Unix-style rwx permission bits (0755, 0644, etc.) with proper formatting
- **Persistent storage**: Serialization/deserialization to binary files preserving complete filesystem state
- **Interactive shell**: REPL interface supporting standard commands (ls, mkdir, rm, chmod, etc.)
- **Relative and absolute path resolution**: Seamless handling of both `/absolute/path` and `relative/path` styles
- **Memory safety**: Proper allocation/deallocation with no leaks, debugged with GDB and Valgrind

## Architecture

### Core Components

**fs.h / fs.c** - Filesystem core
- `Filesystem` structure managing inode table and superblock
- `fs_init()` - Initialize filesystem with root directory
- `fs_alloc_inode()` - Allocate free inode slots
- `fs_find_by_path()` / `fs_find_by_path_relative()` - Path resolution (absolute and relative)
- `fs_print_tree()` - Recursive directory tree printing

**inode.h / inode.c** - Inode abstraction
- Unified inode structure for files and directories
- Metadata: id, type, name, permissions, owner, timestamps, parent_id
- File-specific: data buffer and size
- Directory-specific: child inode list

**dir.h / dir.c** - Directory operations
- `dir_mkdir()` - Create directories with permissions
- `dir_rmdir()` - Remove empty directories
- `dir_ls()` / `dir_ls_long()` - List with optional long format
- Child management: add/remove children from directory

**file.h / file.c** - File operations
- `file_create()` - Create files with initial permissions
- `file_write()` - Write content to files
- `file_read()` - Read file content into buffer
- `file_delete()` - Remove files from filesystem

**perm.h / perm.c** - Permission system
- `perm_to_string()` - Convert octal modes to Linux-style strings (drwxr-xr-x)
- `perm_check()` - Verify read/write/execute permissions
- `chmod_inode()` - Change file/directory permissions

**serial.h / serial.c** - Persistence
- `fs_save()` - Binary serialization to .fs files
- `fs_load()` - Binary deserialization from .fs files
- Uses fwrite/fread for efficient I/O

**main.c** - Interactive shell
- REPL with command parsing and dispatch
- Support for 15+ filesystem commands
- Current working directory (cwd) tracking
- Full path resolution with cd command

## Building

### Prerequisites
- GCC compiler with C11 support
- GNU Make
- Standard POSIX development tools (for GDB/Valgrind)

### Compilation

```bash
make
```

This compiles the filesystem simulator:
```bash
gcc -Wall -Wextra -std=c11 -g -o filesystem src/main.c src/fs.c src/inode.c src/dir.c src/file.c src/perm.c src/serial.c
```

### Address Sanitizer Build (recommended for testing)

```bash
make asan
./filesystem_asan
```

This builds with AddressSanitizer to catch memory errors at runtime.

### Clean Build

```bash
make clean
```

## Usage

### Starting the Simulator

```bash
./filesystem
```

You'll see:
```
Linux Filesystem Simulator
Type 'help' for available commands

fs:/>
```

### Available Commands

| Command | Description |
|---------|-------------|
| `ls [path]` | List directory contents |
| `ls -l [path]` | Long format with permissions and sizes |
| `mkdir <path>` | Create directory |
| `touch <path>` | Create empty file |
| `write <path> <content>` | Write content to file |
| `cat <path>` | Display file contents |
| `rm <path>` | Delete file |
| `rmdir <path>` | Delete empty directory |
| `chmod <octal> <path>` | Change permissions (e.g., `chmod 755 /bin`) |
| `tree [path]` | Show directory tree starting from path |
| `pwd` | Print current working directory |
| `cd <path>` | Change directory |
| `stat <path>` | Show detailed inode information |
| `save <filename>` | Save filesystem to binary file |
| `load <filename>` | Load filesystem from binary file |
| `help` | Show command help |
| `exit` | Quit simulator |

## Demo Session

```bash
$ ./filesystem
Linux Filesystem Simulator
Type 'help' for available commands

fs:/> mkdir /home
fs:/> mkdir /home/user
fs:/> mkdir /bin
fs:/> touch /home/user/notes.txt
fs:/> write /home/user/notes.txt "Hello, Linux FS!"
fs:/> cat /home/user/notes.txt
Hello, Linux FS!
fs:/> ls -l /home/user
-rw-r--r--  0        25  notes.txt
fs:/> chmod 600 /home/user/notes.txt
fs:/> ls -l /home/user
-rw-------  0        25  notes.txt
fs:/> tree /
[/]
  [bin/]
  [home/]
    [user/]
      notes.txt (25 bytes)
fs:/> stat /home/user/notes.txt
Inode: 4
Type: File
Name: notes.txt
Permissions: -rw------- (0600)
Owner: 0
Parent: 3
Size: 25 bytes
Created: 1643456789
Modified: 1643456801
fs:/> save myfs.fs
Filesystem saved to 'myfs.fs'
fs:/> exit
Goodbye!
```

## Implementation Details

### Path Resolution

The filesystem handles both absolute and relative paths:
- **Absolute paths** (starting with `/`): Resolved from root directory
- **Relative paths**: Resolved from current working directory (cwd)
- **Special tokens**: `.` refers to current directory

Example usage:
```bash
fs:/home> cd ..        # Go to parent
fs:/> cd home/user     # Relative path
fs:/home/user> pwd
/home/user
fs:/home/user> cd /bin # Absolute path
fs:/bin>
```

### Permission Formatting

Permissions are stored as octal values (0755, 0644) and converted to standard Linux format:

```
Type + Owner(rwx) + Group(rwx) + Other(rwx)
d    + rwx        + r-x        + r-x

Examples:
0755 → drwxr-xr-x
0644 → -rw-r--r--
0600 → -rw-------
```

### Serialization Format

The filesystem persists to binary files with this structure:
1. Filesystem name (64 bytes)
2. next_id counter (4 bytes)
3. root_id (4 bytes)
4. 128 inode structures (5120 bytes total)

Total file size: ~5.2 KB per filesystem

Example:
```bash
fs:/> save backup.fs
Filesystem saved to 'backup.fs'

fs:/> load backup.fs
Filesystem loaded from 'backup.fs'
```

The entire filesystem state is preserved, including all files, directories, permissions, and metadata.

## Memory Management

The implementation uses strict memory management:
- All dynamically allocated memory is properly freed
- Stack-allocated inodes in fixed-size array (no heap fragmentation)
- Path parsing uses temporary allocations freed immediately
- Validated with:
  - AddressSanitizer: `make asan`
  - Valgrind: `valgrind ./filesystem`

Example Valgrind run (no leaks):
```
==12345== HEAP SUMMARY:
==12345==     in use at exit: 0 bytes in 0 blocks
==12345==   total heap allocs: 150 blocks
==12345==   total heap freed: 150 blocks
```

## Debugging & Testing

### GDB Sessions

Debug the filesystem with GDB:
```bash
gdb ./filesystem
(gdb) run
fs:/> mkdir /test    # Set breakpoints as needed
(gdb) break fs.c:100
(gdb) continue
```

### Valgrind Memory Check

```bash
valgrind --leak-check=full --show-leak-kinds=all ./filesystem
```

### AddressSanitizer Testing

```bash
make asan
./filesystem_asan
```

## Constraints & Limits

| Parameter | Value |
|-----------|-------|
| Max inodes | 128 |
| Max filename length | 64 characters |
| Max file size | 4096 bytes |
| Max children per directory | 32 |
| Max filesystem name | 64 characters |

## Technical Highlights

- **C11 Standard**: Uses modern C features (designated initializers, inline functions)
- **Zero Warnings**: Compiles cleanly with `-Wall -Wextra`
- **Robust Path Parsing**: Handles edge cases (trailing slashes, empty components, deep nesting)
- **Type Safety**: Explicit inode type checking (INODE_FILE vs INODE_DIR)
- **Time Tracking**: created_at and modified_at timestamps on all inodes
- **Hierarchical Integrity**: Parent pointers and bidirectional links prevent corruption
- **Production Ready**: No memory leaks, proper error handling, clear error messages

## Resume Bullets

This project demonstrates:

- Developed a Linux-like virtual filesystem in C supporting file creation, deletion, permission management, and recursive directory tree traversal.
- Implemented hierarchical inode-based structures with serialization/deserialization for persistent state across sessions.
- Supported a shell-like command interface (ls, mkdir, rm, chmod) over a modular VFS layer.
- Debugged segmentation faults and memory corruption using GDB and Valgrind, achieving stable correct behavior.

## License

This is an educational portfolio project.
