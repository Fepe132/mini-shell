#include "parser.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef enum { TOK_WORD, TOK_PIPE, TOK_IN, TOK_OUT, TOK_APPEND, TOK_END } TokenType;

typedef struct {
    TokenType type;
    char *text; /* só para TOK_WORD */
} Token;

/* Lê o próximo token da linha, tratando aspas simples e duplas. */
static Token next_token(const char **cursor) {
    const char *s = *cursor;
    Token t = {TOK_END, NULL};

    while (isspace((unsigned char)*s)) s++;

    if (*s == '\0') {
        *cursor = s;
        return t;
    }
    if (*s == '|') { t.type = TOK_PIPE; *cursor = s + 1; return t; }
    if (*s == '<') { t.type = TOK_IN;   *cursor = s + 1; return t; }
    if (*s == '>') {
        if (s[1] == '>') { t.type = TOK_APPEND; *cursor = s + 2; }
        else             { t.type = TOK_OUT;    *cursor = s + 1; }
        return t;
    }

    char buf[MAX_LINE];
    size_t len = 0;
    while (*s && !isspace((unsigned char)*s) && *s != '|' && *s != '<' && *s != '>') {
        if (*s == '"' || *s == '\'') {
            char quote = *s++;
            while (*s && *s != quote && len < sizeof buf - 1) buf[len++] = *s++;
            if (*s != quote) { /* aspas sem fechar */
                t.type = TOK_END;
                t.text = (char *)-1;
                *cursor = s;
                return t;
            }
            s++;
        } else if (len < sizeof buf - 1) {
            buf[len++] = *s++;
        } else {
            s++;
        }
    }
    buf[len] = '\0';

    t.type = TOK_WORD;
    t.text = strdup(buf);
    *cursor = s;
    return t;
}

int parse_line(const char *line, Pipeline *out) {
    memset(out, 0, sizeof *out);
    const char *cursor = line;
    Command *cmd = &out->commands[0];
    out->count = 1;

    for (;;) {
        Token t = next_token(&cursor);

        if (t.type == TOK_END) {
            if (t.text == (char *)-1) goto error;
            break;
        }

        switch (t.type) {
        case TOK_WORD:
            if (cmd->argc >= MAX_ARGS - 1) { free(t.text); goto error; }
            cmd->argv[cmd->argc++] = t.text;
            break;

        case TOK_PIPE:
            if (cmd->argc == 0 || out->count >= MAX_COMMANDS) goto error;
            cmd = &out->commands[out->count++];
            break;

        case TOK_IN:
        case TOK_OUT:
        case TOK_APPEND: {
            Token file = next_token(&cursor);
            if (file.type != TOK_WORD) goto error;
            if (t.type == TOK_IN) {
                free(cmd->input_file);
                cmd->input_file = file.text;
            } else {
                free(cmd->output_file);
                cmd->output_file = file.text;
                cmd->append = (t.type == TOK_APPEND);
            }
            break;
        }
        default:
            break;
        }
    }

    /* Linha vazia */
    if (out->count == 1 && cmd->argc == 0 && !cmd->input_file && !cmd->output_file) {
        out->count = 0;
        return 0;
    }
    /* Pipe sem comando depois: "ls |" */
    if (cmd->argc == 0) goto error;

    return 0;

error:
    free_pipeline(out);
    out->count = 0;
    return -1;
}

void free_pipeline(Pipeline *p) {
    for (int i = 0; i < MAX_COMMANDS; i++) {
        Command *c = &p->commands[i];
        for (int j = 0; j < c->argc; j++) free(c->argv[j]);
        free(c->input_file);
        free(c->output_file);
        memset(c, 0, sizeof *c);
    }
}
