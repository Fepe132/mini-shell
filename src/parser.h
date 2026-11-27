#ifndef PARSER_H
#define PARSER_H

#define MAX_LINE 1024
#define MAX_ARGS 64
#define MAX_COMMANDS 16

/* Um comando simples: programa + argumentos + redirecionamentos. */
typedef struct {
    char *argv[MAX_ARGS];
    int argc;
    char *input_file;  /* < arquivo  */
    char *output_file; /* > arquivo  */
    int append;        /* 1 se for >> */
} Command;

/* Uma sequência de comandos ligados por pipes. */
typedef struct {
    Command commands[MAX_COMMANDS];
    int count;
} Pipeline;

/* Faz o parsing de uma linha. Retorna 0 em caso de sucesso, -1 em erro de sintaxe. */
int parse_line(const char *line, Pipeline *out);

/* Libera a memória alocada pelo parser. */
void free_pipeline(Pipeline *p);

#endif
