#pragma once

#include <stdbool.h>

int tokenize(char *line, char *argv[], int max_tokens);
void execute_external(const char* path, char *const argv[]);
char* find_in_path(const char* exec);
bool isPositiveNumber(const char *str);
