#include "utils/history.h"
#include "utils/utils.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <termios.h>

static struct termios orig_termios;

typedef void (*builtin_fn)(int argc, char** argv);

typedef struct {
    const char *name;
    builtin_fn handler;
} Builtin;

static Builtin *find_builtin(const char *name);

static void builtin_type(int argc, char** argv);

void enable_raw_mode(void) {
    tcgetattr(STDIN_FILENO, &orig_termios);

    struct termios raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

void disable_raw_mode(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

static void builtin_exit(int argc, char **argv) {
    (void)argc; (void)argv;
    disable_raw_mode();
    exit(0);
}

static void builtin_echo(int argc, char **argv) {
    for (size_t i = 1; i < argc; i++) {
        if (i > 1) putchar(' ');
        printf("%s", argv[i]);
    }
    putchar('\n');
}

static void builtin_pwd(int argc, char **argv){
    (void)argc; (void)argv;
    char cwd[1024];

    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("%s\n", cwd);
    } else {
        perror("pwd");
    }
}

static void builtin_cd(int argc, char **argv) { //split on resolve tilde func
    const char* target = NULL;

    if (argc < 2 || strcmp(argv[1], "~") == 0 ) {
        target = getenv("HOME");
        if (target == NULL) {
            fprintf(stderr, "cd: HOME not set\n");
            return;
        }
    } else if (strncmp(argv[1], "~/", 2) == 0) {
        const char *home = getenv("HOME");
        if (home == NULL) {
            fprintf(stderr, "cd: HOME not set\n");
            return;
        }
        size_t home_len = strlen(home);
        size_t rest_len = strlen(argv[1] + 1); // после '~'
        char *full_path = malloc(home_len + rest_len + 1);
        if (!full_path) {
            perror("malloc");
            return;
        }
        strcpy(full_path, home);
        strcat(full_path, argv[1] + 1);
        if (chdir(full_path) != 0)
            printf("cd: %s: No such file or directory\n", argv[1]);
        free(full_path);
        return;
    } else {
        target = argv[1];
    }

    if (chdir(target) != 0) {
        printf("cd: %s: No such file or directory\n", target);
    }
}

static void builtin_history(int argc, char **argv) { // refactor this((
    int count = -1;
    if (argc >= 2 && isPositiveNumber(argv[1])) {
        count = atoi(argv[1]); // strtol
    }

    if (argc >= 2 && strcmp(argv[1], "-r") == 0) {
        if (argv[2]) {
            read_history(&hist, argv[2]);
        }
        return;
    }

    print_history(&hist, count);
    return;
}

static Builtin builtins[] = {
    { "exit",    builtin_exit    },
    { "echo",    builtin_echo    },
    { "type",    builtin_type    },
    { "pwd",     builtin_pwd     },
    { "cd",      builtin_cd      },
    { "history", builtin_history },
};

static void builtin_type(int argc, char** argv) {
    if (argc < 2) {
        return;
    }

    const char* cmd = argv[1];
    if (find_builtin(cmd)) {
        printf("%s is a shell builtin\n", cmd);
        return;
    }

    char *full_path = find_in_path(cmd);
    if (full_path != NULL) {
        printf("%s is %s\n", cmd, full_path);
        free(full_path);
    } else {
        printf("%s: not found\n", cmd);
    }
}

static Builtin *find_builtin(const char *name) {
    size_t count = sizeof(builtins) / sizeof(builtins[0]);

    for (size_t i = 0; i < count; ++i) {
        if (strcmp(name, builtins[i].name) == 0) {
            return &builtins[i];
        }
    }

    return NULL;
}

void parse_input(char* input, History* hist) {
    int history_pos = hist->count;
    int len = 0;
    int cursor = 0;

    while (1) {
        char c;
        read(STDIN_FILENO, &c, 1);

        if (c == '\n') {
            input[len] = '\0';
            putchar('\n');
            break;
        }

        if (c == 127 || c == 8) { // DEL and Backspace handler
            // bug with del
            if (cursor > 0) {
                memmove(&input[cursor - 1], &input[cursor], len - cursor);
                len--;
                cursor--;
                input[len] = '\0';

                printf("\r\033[K$ %s", input);
                printf("\r\033[%dC", (int)(2 + cursor));
            }
            continue;
        }

        if (c == 27) {  //esc handler
            char seq[2];
            read(STDIN_FILENO, &seq[0], 1);
            read(STDIN_FILENO, &seq[1], 1);

            if (seq[0] == '[' && seq[1] == 'A') {
                // arrow UP handle
                if (history_pos > 0) {
                    history_pos--;
                    strcpy(input, hist->cmds[history_pos]);

                    len = strlen(input);
                    cursor = len;

                    printf("\r\033[K$ %s", input);
                }
                continue;
            }

            if (seq[0] == '[' && seq[1] == 'B') {
                // arrow DOWN handle
                if (history_pos < hist->count - 1) {
                    history_pos++;
                    strcpy(input, hist->cmds[history_pos]);

                    len = strlen(input);
                    cursor = len;

                    printf("\r\033[K$ %s", input);
                } else if (history_pos < hist->count) {
                    history_pos = hist->count;
                    input[0] = '\0';
                    len = 0;
                    cursor = 0;

                    printf("\r\033[K$ ");
                }
                continue;
            }

            if (seq[0] == '[' && seq[1] == 'C') {
                // RIGHT
                if (cursor < len) {
                    cursor++;
                    printf("\033[C");
                    fflush(stdout);
                }
                continue;
            }

            if (seq[0] == '[' && seq[1] == 'D') {
                // LEFT
                if (cursor > 0) {
                    cursor--;
                    printf("\033[D");
                    fflush(stdout);
                }
                continue;
            }
            continue;
        }

        if (len < 255) {
            memmove(&input[cursor + 1], &input[cursor], len - cursor);
            input[cursor] = c;
            len++;
            cursor++;
            input[len] = '\0';

            printf("\r\033[K$ %s", input);
            printf("\r\033[%dC", (int)(2 + cursor));
        }
    }
}

int main(void) {
    setbuf(stdout, NULL);
    struct termios orig;
    enable_raw_mode();

    init_history(&hist, 10);

    char input[256];
    input[0] = '\0';

    while (1) {
        printf("$ ");

        parse_input(input, &hist);

        // add rc on parse func

        add_to_history(&hist, input);

        char *argv[64];
        int argc = tokenize(input, argv, 64);
        if (argc == 0) continue;

        const char *command = argv[0];

        Builtin *builtin = find_builtin(command);
        if (builtin) {
            builtin->handler(argc, argv);
            continue;
        }

        char *path = find_in_path(command);
        if (!path) {
            printf("%s: command not found\n", command);
        } else {
            execute_external(path, argv);
            free(path);
        }
    }
    disable_raw_mode();
    return 0;
}
