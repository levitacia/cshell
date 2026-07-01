#include "history.h"

#include <stdarg.h>
#include <stdarg.h>
#include <stdio.h>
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

void print_history(const History* h, ...) {
    va_list args;
    va_start(args, h);

    int n = va_arg(args, int);

    va_end(args);

    for (size_t i = 0; i < h->count; i++) {
        printf("%4d %s\n", (int)(i) + 1, h->cmds[i]);
    }
}
