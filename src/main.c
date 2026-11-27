/*
 * mini-shell - um interpretador de comandos Unix simples escrito em C.
 *
 * Recursos:
 *   - execução de programas com argumentos (fork + execvp)
 *   - pipes encadeados:            ls -l | grep .c | wc -l
 *   - redirecionamento de E/S:     sort < entrada.txt > saida.txt
 *   - append:                      echo oi >> log.txt
 *   - aspas simples e duplas:      echo "olá mundo"
 *   - comandos builtin:            cd, pwd, exit, history, help
 *
 * Autor: Luís Felipe Guimarães Silva
 */

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "parser.h"

#define HISTORY_MAX 100

static char *history[HISTORY_MAX];
static int history_count = 0;

static void history_add(const char *line) {
    if (history_count == HISTORY_MAX) {
        free(history[0]);
        memmove(history, history + 1, sizeof(char *) * (HISTORY_MAX - 1));
        history_count--;
    }
    history[history_count++] = strdup(line);
}

static void history_free(void) {
    for (int i = 0; i < history_count; i++) free(history[i]);
}

/* Retorna 1 se o comando foi tratado como builtin, 0 caso contrário. */
static int run_builtin(Command *cmd, int *should_exit) {
    char **argv = cmd->argv;

    if (strcmp(argv[0], "exit") == 0) {
        *should_exit = 1;
        return 1;
    }
    if (strcmp(argv[0], "cd") == 0) {
        const char *dir = argv[1] ? argv[1] : getenv("HOME");
        if (dir == NULL || chdir(dir) != 0)
            fprintf(stderr, "cd: %s: %s\n", dir ? dir : "", strerror(errno));
        return 1;
    }
    if (strcmp(argv[0], "pwd") == 0) {
        char buf[4096];
        if (getcwd(buf, sizeof buf)) printf("%s\n", buf);
        else perror("pwd");
        return 1;
    }
    if (strcmp(argv[0], "history") == 0) {
        for (int i = 0; i < history_count; i++)
            printf("%4d  %s\n", i + 1, history[i]);
        return 1;
    }
    if (strcmp(argv[0], "help") == 0) {
        puts("mini-shell - comandos builtin:");
        puts("  cd [dir]   muda de diretório");
        puts("  pwd        mostra o diretório atual");
        puts("  history    lista os comandos digitados");
        puts("  exit       sai do shell");
        puts("Suporta pipes (|) e redirecionamentos (<, >, >>).");
        return 1;
    }
    return 0;
}

/* Aplica os redirecionamentos de um comando no processo filho. */
static void apply_redirections(Command *cmd) {
    if (cmd->input_file) {
        int fd = open(cmd->input_file, O_RDONLY);
        if (fd < 0) { perror(cmd->input_file); _exit(1); }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }
    if (cmd->output_file) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->output_file, flags, 0644);
        if (fd < 0) { perror(cmd->output_file); _exit(1); }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }
}

/* Executa um pipeline de N comandos ligados por pipes. */
static int run_pipeline(Pipeline *p) {
    int prev_read = -1;
    pid_t pids[MAX_COMMANDS];

    for (int i = 0; i < p->count; i++) {
        int fds[2] = {-1, -1};
        int is_last = (i == p->count - 1);

        if (!is_last && pipe(fds) < 0) {
            perror("pipe");
            return -1;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            return -1;
        }

        if (pid == 0) {
            signal(SIGINT, SIG_DFL);
            if (prev_read != -1) {
                dup2(prev_read, STDIN_FILENO);
                close(prev_read);
            }
            if (!is_last) {
                close(fds[0]);
                dup2(fds[1], STDOUT_FILENO);
                close(fds[1]);
            }
            apply_redirections(&p->commands[i]);
            execvp(p->commands[i].argv[0], p->commands[i].argv);
            fprintf(stderr, "%s: comando não encontrado\n", p->commands[i].argv[0]);
            _exit(127);
        }

        pids[i] = pid;
        if (prev_read != -1) close(prev_read);
        if (!is_last) {
            close(fds[1]);
            prev_read = fds[0];
        }
    }

    int status = 0;
    for (int i = 0; i < p->count; i++) waitpid(pids[i], &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
}

int main(void) {
    char line[MAX_LINE];
    int should_exit = 0;
    int interactive = isatty(STDIN_FILENO);

    signal(SIGINT, SIG_IGN); /* Ctrl+C não fecha o shell, só o processo filho */

    while (!should_exit) {
        if (interactive) {
            char cwd[1024];
            if (!getcwd(cwd, sizeof cwd)) strcpy(cwd, "?");
            printf("\033[1;35mmini-shell\033[0m:\033[1;32m%s\033[0m$ ", cwd);
            fflush(stdout);
        }

        if (!fgets(line, sizeof line, stdin)) break; /* Ctrl+D */
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0') continue;

        history_add(line);

        Pipeline p;
        if (parse_line(line, &p) != 0) {
            fprintf(stderr, "erro de sintaxe\n");
            continue;
        }
        if (p.count == 0) continue;

        if (p.count == 1 && run_builtin(&p.commands[0], &should_exit)) {
            free_pipeline(&p);
            continue;
        }

        run_pipeline(&p);
        free_pipeline(&p);
    }

    history_free();
    if (interactive) puts("até mais!");
    return 0;
}
