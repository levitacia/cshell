#pragma once

#define MAX_CMDS 30
#define MAX_CMD_LEN 256

typedef struct {
    char cmds[MAX_CMDS][MAX_CMD_LEN];
    int count;
    int max_cmds;
} History;

extern History hist;

void init_history(History* h, int max_cmds);
void add_to_history(History* h, const char* command);
void print_history(const History* h, int count);
void read_history(History* h, const char* path);
