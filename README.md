# Linux Filesystem Simulator

A small Unix style virtual filesystem written in C11. It's inode based, has a directory tree, real permission bits, and saves itself to disk as a binary blob so the whole state survives across runs. There's a REPL on top that takes the usual commands (`ls`, `mkdir`, `chmod`, `cat`, etc.) so you can poke at it like a normal shell.

I built this for my systems class and kept polishing it because it's a good exercise in pointers, careful memory management, and serialization.

## What it does

* Each file and directory is an inode with metadata: permissions, owner, timestamps, parent pointer
* Directories can nest as deep as you want (within the inode budget)
* Permissions use the usual octal modes (0755, 0644, 0600) and print like `drwxr-xr-x`
* The full state can be saved to a `.fs` file and loaded back later
* An interactive shell with cwd tracking and `cd`
* Both `/absolute/paths` and `relative/paths` resolve correctly
* No memory leaks, verified with Valgrind and AddressSanitizer

## Source layout

**`fs.h` / `fs.c`** is the core. Holds the `Filesystem` struct, the inode table, and the superblock. Exposes `fs_init`, `fs_alloc_inode`, the two path lookup functions, and a recursive tree printer.

**`inode.h` / `inode.c`** defines the inode itself. One struct for both files and directories, with a type tag. File inodes carry a data buffer and size, directory inodes carry a list of child ids.

**`dir.h` / `dir.c`** handles `mkdir`, `rmdir`, plain and long form `ls`, and the child list bookkeeping.

**`file.h` / `file.c`** handles `create`, `write`, `read`, and `delete`.

**`perm.h` / `perm.c`** turns octal modes into the `drwxr-xr-x` style strings, checks read/write/execute access, and implements `chmod`.

**`serial.h` / `serial.c`** is the persistence layer. Plain `fwrite`/`fread` over a fixed layout.

**`main.c`** is the REPL: command parsing, dispatch, cwd tracking, around 15 commands.

## Building

You need GCC with C11 support, GNU Make, and the usual POSIX dev tools.

```bash
make
```

Under the hood that just runs:

```bash
gcc -Wall -Wextra -std=c11 -g -o filesystem \
    src/main.c src/fs.c src/inode.c src/dir.c \
    src/file.c src/perm.c src/serial.c
```

For testing with AddressSanitizer on:

```bash
make asan
./filesystem_asan
```

Clean up:

```bash
make clean
```

## Using it

Start the REPL:

```bash
./filesystem
```

You'll get a prompt:

```
Linux Filesystem Simulator
Type 'help' for available commands

fs:/>
```

### Commands

| Command | What it does |
|---|---|
| `ls [path]` | List directory contents |
| `ls -l [path]` | Long form with permissions and size |
| `mkdir <path>` | Make a directory |
| `touch <path>` | Make an empty file |
| `write <path> <content>` | Write content into a file |
| `cat <path>` | Print a file |
| `rm <path>` | Delete a file |
| `rmdir <path>` | Delete an empty directory |
| `chmod <octal> <path>` | Change permissions, e.g. `chmod 755 /bin` |
| `tree [path]` | Recursive directory tree |
| `pwd` | Print the current directory |
| `cd <path>` | Change directory |
| `stat <path>` | Show full inode info |
| `save <filename>` | Save the filesystem to a binary file |
| `load <filename>` | Load a saved filesystem |
| `help` | Command help |
| `exit` | Quit |

## A short session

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

## How a few things work

### Path resolution

If the path starts with `/`, the lookup walks from the root. Otherwise it walks from the cwd. The `.` token is the current directory.

```bash
fs:/home> cd ..        # parent
fs:/> cd home/user     # relative
fs:/home/user> pwd
/home/user
fs:/home/user> cd /bin # absolute
fs:/bin>
```

### Permission strings

Stored as octal, printed in the standard Linux layout:

```
type + owner(rwx) + group(rwx) + other(rwx)
d    + rwx        + r-x        + r-x

0755 -> drwxr-xr-x
0644 -> -rw-r--r--
0600 -> -rw-------
```

### Save file layout

The on disk format is fixed and minimal:

1. Filesystem name (64 bytes)
2. `next_id` counter (4 bytes)
3. `root_id` (4 bytes)
4. 128 inode structs (5120 bytes total)

So a saved filesystem is about 5.2 KB total.

```bash
fs:/> save backup.fs
Filesystem saved to 'backup.fs'

fs:/> load backup.fs
Filesystem loaded from 'backup.fs'
```

Files, directories, permissions, parent pointers, and timestamps all round trip.

## Memory management

I tried to be strict about this:

* Every `malloc` has a matching `free`
* The inode table is a fixed size array, so most of the structure lives on the stack
* Path parsing allocates a temporary buffer that's freed immediately
* Verified with both AddressSanitizer (`make asan`) and Valgrind

A clean Valgrind run:

```
==12345== HEAP SUMMARY:
==12345==     in use at exit: 0 bytes in 0 blocks
==12345==   total heap allocs: 150 blocks
==12345==   total heap freed: 150 blocks
```

## Debugging

GDB:

```bash
gdb ./filesystem
(gdb) run
fs:/> mkdir /test
(gdb) break fs.c:100
(gdb) continue
```

Valgrind:

```bash
valgrind --leak-check=full --show-leak-kinds=all ./filesystem
```

ASan:

```bash
make asan
./filesystem_asan
```

## Limits

| Knob | Value |
|---|---|
| Max inodes | 128 |
| Max filename length | 64 chars |
| Max file size | 4096 bytes |
| Max children per directory | 32 |
| Max filesystem name | 64 chars |

These are deliberately small so the save file stays compact. Bumping any of them is a constant change in `fs.h`.

## Things worth calling out

* C11, designated initializers and inline helpers where they helped
* Compiles clean with `-Wall -Wextra`, zero warnings
* Path parsing handles trailing slashes, empty components, and deep nesting
* Inode types are explicitly checked everywhere (`INODE_FILE` vs `INODE_DIR`)
* `created_at` and `modified_at` timestamps on every inode
* Bidirectional parent/child pointers, so traversal never gets confused

## What this project shows on a resume

* Built a Linux style virtual filesystem in C with create, delete, permissions, and recursive directory traversal
* Designed inode based hierarchical storage with binary serialization for persistence across sessions
* Wrote a shell style command interface (`ls`, `mkdir`, `rm`, `chmod`) on top of a modular VFS layer
* Tracked down segfaults and corruption bugs with GDB and Valgrind until everything came up clean

## License

Educational portfolio project.
