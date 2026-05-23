#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "fs.h"
#include "dir.h"
#include "file.h"
#include "perm.h"
#include "serial.h"

#define COMMAND_MAX 1024

typedef struct {
    Filesystem fs;
    int cwd_id;
} Shell;

static void print_prompt(Shell *shell) {
    char path[MAX_PATH];
    fs_build_path(&shell->fs, shell->cwd_id, path, sizeof(path));
    printf("fs:%s> ", path);
    fflush(stdout);
}

static void cmd_help(void) {
    printf("Available commands:\n");
    printf("  ls [path]              - List directory contents\n");
    printf("  ls -l [path]           - Long listing with permissions\n");
    printf("  mkdir <path>           - Make directory\n");
    printf("  touch <path>           - Create empty file\n");
    printf("  write <path> <content> - Write content to file\n");
    printf("  cat <path>             - Print file contents\n");
    printf("  rm <path>              - Remove file\n");
    printf("  rmdir <path>           - Remove empty directory\n");
    printf("  chmod <octal> <path>   - Change permissions (e.g., chmod 755 /bin)\n");
    printf("  tree [path]            - Print directory tree\n");
    printf("  pwd                    - Print working directory\n");
    printf("  cd <path>              - Change directory\n");
    printf("  stat <path>            - Print inode details\n");
    printf("  save <filename>        - Save filesystem to file\n");
    printf("  load <filename>        - Load filesystem from file\n");
    printf("  help                   - Show this help\n");
    printf("  exit                   - Quit\n");
}

static int cmd_ls(Shell *shell, int argc, char **argv) {
    int long_format = 0;
    int start_idx = 1;

    if (argc > 1 && strcmp(argv[1], "-l") == 0) {
        long_format = 1;
        start_idx = 2;
    }

    char *path = (argc > start_idx) ? argv[start_idx] : ".";
    Inode *target;

    if (strcmp(path, ".") == 0) {
        target = fs_get_inode(&shell->fs, shell->cwd_id);
    } else {
        target = fs_find_by_path_relative(&shell->fs, shell->cwd_id, path);
    }

    if (!target) {
        printf("ls: cannot access '%s': No such file or directory\n", path);
        return -1;
    }

    if (target->type != INODE_DIR) {
        printf("ls: '%s': Not a directory\n", path);
        return -1;
    }

    if (long_format) {
        dir_ls_long(&shell->fs, target->id, 0);
    } else {
        dir_ls(&shell->fs, target->id, 0);
    }

    return 0;
}

static int cmd_mkdir(Shell *shell, char *path) {
    if (!path || strlen(path) == 0) {
        printf("mkdir: missing operand\n");
        return -1;
    }

    Inode *parent = fs_find_parent_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!parent) {
        printf("mkdir: cannot create directory '%s': No such file or directory\n", path);
        return -1;
    }

    char *basename = fs_get_basename(path);
    if (!basename) {
        printf("mkdir: cannot create directory\n");
        return -1;
    }

    int result = dir_mkdir(&shell->fs, parent->id, basename, 0755);
    free(basename);

    if (result < 0) {
        printf("mkdir: cannot create directory '%s'\n", path);
        return -1;
    }

    return 0;
}

static int cmd_touch(Shell *shell, char *path) {
    if (!path || strlen(path) == 0) {
        printf("touch: missing operand\n");
        return -1;
    }

    Inode *parent = fs_find_parent_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!parent) {
        printf("touch: cannot create file '%s': No such file or directory\n", path);
        return -1;
    }

    char *basename = fs_get_basename(path);
    if (!basename) {
        printf("touch: cannot create file\n");
        return -1;
    }

    int result = file_create(&shell->fs, parent->id, basename, 0644);
    free(basename);

    if (result < 0) {
        printf("touch: cannot create file '%s'\n", path);
        return -1;
    }

    return 0;
}

static int cmd_write(Shell *shell, int argc, char **argv) {
    if (argc < 3) {
        printf("write: missing operand\n");
        return -1;
    }

    char *path = argv[1];
    char *content = argv[2];

    Inode *target = fs_find_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!target || target->type != INODE_FILE) {
        printf("write: cannot write to '%s': No such file\n", path);
        return -1;
    }

    size_t len = strlen(content);
    if (file_write(&shell->fs, target->id, content, len) < 0) {
        printf("write: failed to write to '%s'\n", path);
        return -1;
    }

    return 0;
}

static int cmd_cat(Shell *shell, char *path) {
    if (!path || strlen(path) == 0) {
        printf("cat: missing operand\n");
        return -1;
    }

    Inode *target = fs_find_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!target) {
        printf("cat: '%s': No such file or directory\n", path);
        return -1;
    }

    if (target->type != INODE_FILE) {
        printf("cat: '%s': Is a directory\n", path);
        return -1;
    }

    char buf[MAX_DATA + 1];
    int n = file_read(&shell->fs, target->id, buf, MAX_DATA);
    if (n < 0) {
        printf("cat: failed to read '%s'\n", path);
        return -1;
    }

    if (n > 0) {
        printf("%s\n", buf);
    }

    return 0;
}

static int cmd_rm(Shell *shell, char *path) {
    if (!path || strlen(path) == 0) {
        printf("rm: missing operand\n");
        return -1;
    }

    Inode *parent = fs_find_parent_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!parent) {
        printf("rm: cannot remove '%s': No such file or directory\n", path);
        return -1;
    }

    char *basename = fs_get_basename(path);
    if (!basename) {
        printf("rm: cannot remove\n");
        return -1;
    }

    int result = file_delete(&shell->fs, parent->id, basename);
    free(basename);

    if (result < 0) {
        printf("rm: cannot remove '%s'\n", path);
        return -1;
    }

    return 0;
}

static int cmd_rmdir(Shell *shell, char *path) {
    if (!path || strlen(path) == 0) {
        printf("rmdir: missing operand\n");
        return -1;
    }

    Inode *parent = fs_find_parent_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!parent) {
        printf("rmdir: cannot remove '%s': No such file or directory\n", path);
        return -1;
    }

    char *basename = fs_get_basename(path);
    if (!basename) {
        printf("rmdir: cannot remove\n");
        return -1;
    }

    int result = dir_rmdir(&shell->fs, parent->id, basename);
    free(basename);

    if (result < 0) {
        printf("rmdir: cannot remove '%s'\n", path);
        return -1;
    }

    return 0;
}

static int cmd_chmod(Shell *shell, char *octal_str, char *path) {
    if (!octal_str || !path) {
        printf("chmod: missing operand\n");
        return -1;
    }

    mode_t new_perm = (mode_t)strtol(octal_str, NULL, 8);

    Inode *target = fs_find_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!target) {
        printf("chmod: cannot access '%s': No such file or directory\n", path);
        return -1;
    }

    if (chmod_inode(&shell->fs, target->id, new_perm) < 0) {
        printf("chmod: failed to change permissions\n");
        return -1;
    }

    return 0;
}

static int cmd_tree(Shell *shell, char *path) {
    Inode *target;

    if (!path || strlen(path) == 0) {
        target = fs_get_inode(&shell->fs, shell->cwd_id);
    } else {
        target = fs_find_by_path_relative(&shell->fs, shell->cwd_id, path);
    }

    if (!target) {
        printf("tree: cannot access '%s': No such file or directory\n", path ? path : ".");
        return -1;
    }

    if (target->type != INODE_DIR) {
        printf("tree: '%s': Not a directory\n", path ? path : ".");
        return -1;
    }

    fs_print_tree(&shell->fs, target->id, 0);
    return 0;
}

static int cmd_cd(Shell *shell, char *path) {
    if (!path || strlen(path) == 0) {
        printf("cd: missing operand\n");
        return -1;
    }

    Inode *target = fs_find_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!target || target->type != INODE_DIR) {
        printf("cd: cannot access '%s': No such file or directory\n", path);
        return -1;
    }

    shell->cwd_id = target->id;
    return 0;
}

static int cmd_pwd(Shell *shell) {
    char path[MAX_PATH];
    fs_build_path(&shell->fs, shell->cwd_id, path, sizeof(path));
    printf("%s\n", path);
    return 0;
}

static int cmd_stat(Shell *shell, char *path) {
    if (!path || strlen(path) == 0) {
        printf("stat: missing operand\n");
        return -1;
    }

    Inode *target = fs_find_by_path_relative(&shell->fs, shell->cwd_id, path);
    if (!target) {
        printf("stat: cannot access '%s': No such file or directory\n", path);
        return -1;
    }

    char perm_str[16];
    perm_to_string(target->permissions, target->type, perm_str);

    printf("Inode: %d\n", target->id);
    printf("Type: %s\n", target->type == INODE_DIR ? "Directory" : "File");
    printf("Name: %s\n", target->name);
    printf("Permissions: %s (%04o)\n", perm_str, target->permissions);
    printf("Owner: %d\n", target->owner);
    printf("Parent: %d\n", target->parent_id);

    if (target->type == INODE_FILE) {
        printf("Size: %zu bytes\n", target->data_size);
    } else {
        printf("Children: %d\n", target->num_children);
    }

    printf("Created: %ld\n", target->created_at);
    printf("Modified: %ld\n", target->modified_at);

    return 0;
}

static int cmd_save(Shell *shell, char *filename) {
    if (!filename || strlen(filename) == 0) {
        printf("save: missing operand\n");
        return -1;
    }

    if (fs_save(&shell->fs, filename) < 0) {
        printf("save: failed to save filesystem to '%s'\n", filename);
        return -1;
    }

    printf("Filesystem saved to '%s'\n", filename);
    return 0;
}

static int cmd_load(Shell *shell, char *filename) {
    if (!filename || strlen(filename) == 0) {
        printf("load: missing operand\n");
        return -1;
    }

    if (fs_load(&shell->fs, filename) < 0) {
        printf("load: failed to load filesystem from '%s'\n", filename);
        return -1;
    }

    shell->cwd_id = shell->fs.root_id;
    printf("Filesystem loaded from '%s'\n", filename);
    return 0;
}

static int parse_command(Shell *shell, char *line) {
    if (!line || strlen(line) == 0) {
        return 0;
    }

    /* Trim trailing newline */
    int len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
        line[len - 1] = '\0';
        len--;
    }

    if (strlen(line) == 0) {
        return 0;
    }

    /* Tokenize */
    char *dup = strdup(line);
    if (!dup) return -1;

    char **argv = (char**)malloc(sizeof(char*) * 64);
    int argc = 0;

    char *saveptr;
    char *token = strtok_r(dup, " \t", &saveptr);
    while (token && argc < 64) {
        argv[argc] = strdup(token);
        argc++;
        token = strtok_r(NULL, " \t", &saveptr);
    }

    free(dup);

    if (argc == 0) {
        free(argv);
        return 0;
    }

    int result = 0;

    if (strcmp(argv[0], "exit") == 0) {
        for (int i = 0; i < argc; i++) {
            free(argv[i]);
        }
        free(argv);
        return -999;  /* Special exit code */
    } else if (strcmp(argv[0], "help") == 0) {
        cmd_help();
    } else if (strcmp(argv[0], "ls") == 0) {
        cmd_ls(shell, argc, argv);
    } else if (strcmp(argv[0], "mkdir") == 0 && argc > 1) {
        cmd_mkdir(shell, argv[1]);
    } else if (strcmp(argv[0], "touch") == 0 && argc > 1) {
        cmd_touch(shell, argv[1]);
    } else if (strcmp(argv[0], "write") == 0) {
        cmd_write(shell, argc, argv);
    } else if (strcmp(argv[0], "cat") == 0 && argc > 1) {
        cmd_cat(shell, argv[1]);
    } else if (strcmp(argv[0], "rm") == 0 && argc > 1) {
        cmd_rm(shell, argv[1]);
    } else if (strcmp(argv[0], "rmdir") == 0 && argc > 1) {
        cmd_rmdir(shell, argv[1]);
    } else if (strcmp(argv[0], "chmod") == 0 && argc > 2) {
        cmd_chmod(shell, argv[1], argv[2]);
    } else if (strcmp(argv[0], "tree") == 0) {
        cmd_tree(shell, argc > 1 ? argv[1] : NULL);
    } else if (strcmp(argv[0], "pwd") == 0) {
        cmd_pwd(shell);
    } else if (strcmp(argv[0], "cd") == 0 && argc > 1) {
        cmd_cd(shell, argv[1]);
    } else if (strcmp(argv[0], "stat") == 0 && argc > 1) {
        cmd_stat(shell, argv[1]);
    } else if (strcmp(argv[0], "save") == 0 && argc > 1) {
        cmd_save(shell, argv[1]);
    } else if (strcmp(argv[0], "load") == 0 && argc > 1) {
        cmd_load(shell, argv[1]);
    } else {
        printf("Unknown command: %s\n", argv[0]);
    }

    for (int i = 0; i < argc; i++) {
        free(argv[i]);
    }
    free(argv);

    return result;
}

int main(void) {
    Shell shell;
    fs_init(&shell.fs, "MyFilesystem");
    shell.cwd_id = shell.fs.root_id;

    printf("Linux Filesystem Simulator\n");
    printf("Type 'help' for available commands\n\n");

    char line[COMMAND_MAX];
    while (1) {
        print_prompt(&shell);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        int result = parse_command(&shell, line);
        if (result == -999) {
            break;
        }
    }

    printf("\nGoodbye!\n");
    return 0;
}
