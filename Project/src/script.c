#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shell.h"
int run_script(const char *path) {
    FILE *f=fopen(path,"r");if(!f){perror(path);return 1;}
    char *line=NULL;size_t cap=0;while(getline(&line,&cap,f)>0){
        Pipeline p;if(parse_line(line,&p)<0){fprintf(stderr,"script parse error\n");continue;}
        if(p.count==1&&p.cmds[0].argv[0]&&!strcmp(p.cmds[0].argv[0],"exit")){free_pipeline(&p);break;}
        if(p.count==1&&p.cmds[0].argv[0]&&!strcmp(p.cmds[0].argv[0],"cd"))run_builtin(&p.cmds[0]);
        else run_pipeline(&p);
        free_pipeline(&p);
    }free(line);fclose(f);return 0;
}
