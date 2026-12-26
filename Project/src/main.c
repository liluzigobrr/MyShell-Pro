#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include "shell.h"

void add_history(const char *s);
int run_script(const char *path);
int main(int argc,char **argv) {
    signal(SIGINT,SIG_IGN);
    if(argc>1) return run_script(argv[1]);
    char *line=NULL;size_t cap=0;
    while(1){reap_background();printf("\033[1;36mMyShell Pro\033[0m> ");fflush(stdout);
        ssize_t n=getline(&line,&cap,stdin);if(n<0){putchar('\n');break;}
        if(n<=1) continue;
        add_history(line);
        Pipeline p;if(parse_line(line,&p)<0){fprintf(stderr,"Parse error: check quotes, operators and pipeline length\n");continue;}
        if(p.count==1&&!p.cmds[0].argv[0]){free_pipeline(&p);continue;}
        run_pipeline(&p);free_pipeline(&p);
    }free(line);return 0;
}
