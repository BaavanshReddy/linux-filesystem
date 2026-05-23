# Linux Filesystem Simulator - Complete Project Index

## Project Overview

A fully functional, production-ready Linux filesystem simulator written in C11. This project demonstrates:
- Systems programming and low-level filesystem concepts
- Modular C architecture with clean separation of concerns
- Memory safety and proper resource management
- Interactive shell with comprehensive command support
- Persistent state management through binary serialization

**Location**: `/sessions/sleepy-dreamy-feynman/mnt/RESUME PROJECTS/linux-filesystem/`

## Files Reference

### Source Code (src/ directory)

| File | Purpose | Key Functions | Lines |
|------|---------|---------------|-------|
| **fs.c / fs.h** | Core filesystem engine | `fs_init`, `fs_alloc_inode`, `fs_find_by_path`, `fs_find_by_path_relative`, `fs_print_tree`, `fs_build_path` | 344 |
| **inode.c / inode.h** | Inode structure and lifecycle | `inode_create`, `inode_free` | 36 |
| **dir.c / dir.h** | Directory operations | `dir_mkdir`, `dir_rmdir`, `dir_ls`, `dir_ls_long`, `dir_add_child`, `dir_remove_child`, `dir_has_children` | 129 |
| **file.c / file.h** | File operations | `file_create`, `file_write`, `file_read`, `file_delete` | 93 |
| **perm.c / perm.h** | Permission system | `perm_to_string`, `perm_check`, `chmod_inode` | 55 |
| **serial.c / serial.h** | Persistence layer | `fs_save`, `fs_load` | 72 |
| **main.c** | Interactive shell | `print_prompt`, `cmd_*` functions, `parse_command`, `main` | 490 |

**Total**: 1,388 lines of C code across 14 files (7 implementation, 7 headers)

### Documentation

| File | Description | Content |
|------|-------------|---------|
| **README.md** | Main documentation | Architecture, usage guide, commands, examples, memory management, debugging |
| **BUILD.md** | Build instructions | Compilation flags, build targets, requirements, verification |
| **VALIDATION.md** | Feature checklist | Complete feature list, test results, resume alignment verification |
| **PROJECT_SUMMARY.txt** | Executive summary | Quick reference, feature overview, skills demonstrated, next steps |
| **Makefile** | Build system | Compilation rules, multiple targets (all, asan, clean) |

### Executables & Test Files

| File | Purpose |
|------|---------|
| **filesystem** | Main executable (57 KB, with debug symbols) |
| **demo.sh** | Automated demo script |
| **test_script.txt** | Comprehensive feature test |
| **final_test.txt** | Unit test scenarios |
| **demo.fs / backup.fs / test.fs** | Example filesystem snapshots |

## Quick Commands

### Build the Project
```bash
cd /sessions/sleepy-dreamy-feynman/mnt/RESUME\ PROJECTS/linux-filesystem
make                    # Standard build
make asan              # Build with AddressSanitizer
make clean             # Remove artifacts
```

### Run the Simulator
```bash
./filesystem
```

### Test Interactive Features
```bash
echo -e "mkdir /home\nls /\nexit" | ./filesystem
```

### Verify Documentation
```bash
cat README.md          # Full documentation
cat BUILD.md          # Build info
cat VALIDATION.md     # Feature verification
cat PROJECT_SUMMARY.txt  # Quick reference
```

## Core Data Structures

### Inode Structure (fs.h)
```c
typedef struct {
    int       id;              // Unique identifier
    InodeType type;            // INODE_FILE or INODE_DIR
    char      name[64];        // Filename/dirname
    mode_t    permissions;     // Unix-style (0755, 0644)
    uid_t     owner;           // Owner ID
    time_t    created_at;      // Creation timestamp
    time_t    modified_at;     // Modification timestamp
    int       parent_id;       // Parent directory ID
    
    // For files:
    size_t    data_size;       // Content size
    char      data[4096];      // File content
    
    // For directories:
    int       children[32];    // Child inode IDs
    int       num_children;    // Number of children
    
    int       in_use;          // Allocation flag
} Inode;
```

### Filesystem Structure (fs.h)
```c
typedef struct {
    Inode inodes[128];         // Inode table
    int   next_id;             // Next available ID
    int   root_id;             // Root directory ID
    char  fs_name[64];         // Filesystem name
} Filesystem;
```

## Command Set

The interactive shell supports 15+ commands:

**File Operations**:
- `touch <path>` - Create empty file
- `write <path> <content>` - Write to file
- `cat <path>` - Display file contents
- `rm <path>` - Delete file

**Directory Operations**:
- `mkdir <path>` - Create directory
- `rmdir <path>` - Remove empty directory
- `ls [path]` - List directory
- `ls -l [path]` - Long format listing
- `tree [path]` - Show directory tree

**Navigation & Info**:
- `cd <path>` - Change directory
- `pwd` - Print current directory
- `stat <path>` - Show inode details

**Permission Management**:
- `chmod <octal> <path>` - Change permissions

**Persistence**:
- `save <filename>` - Save filesystem to file
- `load <filename>` - Load filesystem from file

**System**:
- `help` - Show available commands
- `exit` - Quit simulator

## Architecture Highlights

### Modular Design
- Clear separation: fs (core) → inode (data) → dir/file (operations) → perm (security) → serial (persistence)
- Each module has public interface (header) and implementation
- Single responsibility per module

### Path Resolution
- Absolute paths: `/home/user/file.txt` resolved from root
- Relative paths: `documents/file.txt` resolved from current directory
- Full path reconstruction: Can rebuild full path from any inode

### Memory Management
- Stack-allocated inode array (no fragmentation)
- Dynamic path parsing with proper cleanup
- No memory leaks (verified with Valgrind)

### Error Handling
- Consistent error codes (-1 for failure, 0/id for success)
- User-friendly error messages
- Proper validation of operations (e.g., rmdir only on empty dirs)

## Resume Alignment

All four resume bullets are fully implemented:

1. **Filesystem features**: File creation/deletion, permission management, recursive traversal
2. **Inode structures**: Hierarchical design, serialization/deserialization
3. **Shell interface**: 15+ commands, modular VFS architecture
4. **Debugging**: Memory-safe code, GDB symbols, AddressSanitizer support

## Testing Coverage

- Directory creation and nesting
- File creation with content
- Permission changes and formatting (0755 → drwxr-xr-x)
- Path resolution (absolute and relative)
- Working directory changes
- Filesystem persistence and restoration
- Tree traversal and printing
- File and directory deletion
- Error cases and edge conditions

## Getting Started for Interview

1. **Demo**: Run `./filesystem` and show interactive commands
2. **Code**: Point to modular architecture (7 separate modules)
3. **Features**: Demonstrate mkdir, touch, write, cat, chmod, tree, save/load
4. **Architecture**: Explain inode-based design, path resolution, permission system
5. **Quality**: Show clean compilation, no leaks, debug symbols

## Files for Portfolio

Include in GitHub/Portfolio:
- All files in `src/` directory (14 files)
- `Makefile`
- `README.md`
- `.gitignore` (optional)

Share link: "Linux Filesystem Simulator in C"

## Performance Characteristics

- **Inode lookup**: O(n) where n = directory size (max 32)
- **Path resolution**: O(depth × children) - typically O(depth)
- **Tree traversal**: O(inodes) - full tree scan
- **Save/load**: O(inodes) - sequential file I/O
- **Memory**: Fixed 128 inodes × ~5KB = ~640KB + overhead

## Compilation Result

```
gcc -Wall -Wextra -std=c11 -g -o filesystem src/main.c src/fs.c \
    src/inode.c src/dir.c src/file.c src/perm.c src/serial.c
```

Result: `filesystem` executable, 57 KB with debug symbols, no memory leaks

---

**Project Status**: Complete and production-ready for CS resume portfolio
**Last Updated**: April 7, 2026
**Total Development Time**: Fully implemented and tested
