#include "utils.h"

#include <stddef.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

int tokenize(char *line, char *argv[], int max_tokens) {
    int argc = 0;
    char *r = line;
    char *w = line;

    while (*r == ' ') r++;
    w = r;

    while (*r != '\0' && argc < max_tokens - 1) {
        argv[argc++] = w;

        while (*r != '\0' && *r != ' ') {
            if (*r == '\\') {
                r++;
                if (*r != '\0')
                    *w++ = *r++;
            } else if (*r == '\'' || *r == '"') {
                char q = *r++;
                while (*r != '\0' && *r != q) {
                    if (q == '"' && *r == '\\' && (*(r+1) == '"' || *(r+1) == '\\')) {
                        r++;
                        *w++ = *r++;
                    } else {
                        *w++ = *r++;
                    }
                }
                if (*r == q) r++;
            } else {
                *w++ = *r++;
            }
        }

        while (*r == ' ') r++;
        *w++ = '\0';
    }

    argv[argc] = NULL;
    return argc;
}


void execute_external(const char* path, char *const argv[]) {
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }
    if (pid == 0) {
        execv(path, argv);
        perror("execv");
        _exit(1);
    }
    int status;
    waitpid(pid, &status, 0);
}

char* find_in_path(const char* exec) {
    char* path_value = getenv("PATH");
    if (!path_value) return NULL;

    char* path_copy = strdup(path_value);
    if (!path_copy) return NULL;

    char *dir = strtok(path_copy, ":");
    while (dir) {
        char full_path[128];
        snprintf(full_path, sizeof(full_path), "%s/%s", dir, exec);

        if (access(full_path, X_OK) == 0) {
            free(path_copy);
            return strdup(full_path);
        }

        dir = strtok(NULL, ":");
    }

    free(path_copy);
    return NULL;
}

bool isPositiveNumber(const char *str) {
    // split on isPositiveNumber and convertToNumber
    if (str == NULL || *str == '\0')
        return false;

    char *endptr;
    long val = strtol(str, &endptr, 10);

    if (*endptr == '\0' && val > 0)
        return true;

    return false;
}
