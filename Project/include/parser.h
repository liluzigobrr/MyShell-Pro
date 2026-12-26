#ifndef PARSER_H
#define PARSER_H

#define MAX_ARGS 128
#define MAX_CMDS 16

typedef struct {
    char *argv[MAX_ARGS];
    char *input;
    char *output;
    int append;
    int background;
} Command;

typedef struct {
    Command cmds[MAX_CMDS];
    int count;
} Pipeline;

int parse_line(char *line, Pipeline *p);
void free_pipeline(Pipeline *p);

#endif
