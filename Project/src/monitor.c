#include <stdio.h>
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>
#include <sys/resource.h>
#include <errno.h>
#include "monitor.h"
int monitor_command(char **a) {
    if(!strcmp(a[0],"priority")) {
        if(!a[1]){puts("Usage: priority PID [nice-value]");return 1;}
        pid_t p=(pid_t)atoi(a[1]); errno=0; int old=getpriority(PRIO_PROCESS,p);
        if(errno){perror("getpriority");return 1;}
        if(!a[2]) printf("PID %d nice value: %d\n",p,old);
        else {int v=atoi(a[2]);if(setpriority(PRIO_PROCESS,p,v)<0)perror("setpriority");else printf("Updated PID %d nice value to %d\n",p,v);}
        return 1;
    }
    DIR *d=opendir("/proc");if(!d){perror("opendir /proc");return 1;}
    struct dirent *e;puts("PID\tPROCESS");
    while((e=readdir(d))) {if(!isdigit((unsigned char)e->d_name[0]))continue;int pid=atoi(e->d_name);if(a[1]&&pid!=atoi(a[1]))continue;
        char path[256],name[256]="?";snprintf(path,sizeof path,"/proc/%d/comm",pid);FILE *f=fopen(path,"r");if(f){if(fgets(name,sizeof name,f))name[strcspn(name,"\n")]=0;fclose(f);}printf("%d\t%s\n",pid,name);
    }closedir(d);return 1;
}
