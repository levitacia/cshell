#include "history.h"
#include <stdarg.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <string.h>

History hist;

void init_history(History* h, int max_cmds) {
    h->count = 0;
    h->max_cmds = max_cmds > MAX_CMDS ? MAX_CMDS : max_cmds;
    memset(h->cmds, 0, sizeof(h->cmds));
}

void add_to_history(History* h, const char* command) {
    if (h->max_cmds == 0) return;

    if (h->count >= h->max_cmds) {
        for (int i = 0; i < h->max_cmds - 1; i++) {
            strncpy(h->cmds[i], h->cmds[i+1], MAX_CMD_LEN - 1);
            h->cmds[i][MAX_CMD_LEN - 1] = '\0';
        }
        h->count = h->max_cmds - 1;
    }
    strncpy(h->cmds[h->count], command, MAX_CMD_LEN - 1);
    h->cmds[h->count][MAX_CMD_LEN-1] = '\0';
    h->count++;
}

void print_history(const History* h, int count) {
    size_t start = 0;

    if (count != -1 && count < h->count) {
        start = h->count - count;
    }

    for (size_t i = start; i < h->count; i++) {
        printf("%4d %s\n", (int)(i) + 1, h->cmds[i]);
    }
}

void read_history(History* h, const char* path) {
    FILE* file = fopen(path, "r");
    if (file == NULL) {
        perror("Error file opening");
        return;
    }

    char line[MAX_CMD_LEN + 2];

    while(fgets(line, sizeof(line), file) != NULL) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
        }

        if (line[0] == '\0') {
            continue;
        }

        add_to_history(h, line);
    }
    fclose(file);
}
