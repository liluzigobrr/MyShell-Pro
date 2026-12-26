#ifndef SHELL_H
#define SHELL_H
#include "parser.h"
int run_pipeline(Pipeline *p);
int run_builtin(Command *c);
int is_builtin(const char *s);
void reap_background(void);
void print_jobs(void);
int run_script(const char *path);
int texttools_command(char **argv);
#endif

