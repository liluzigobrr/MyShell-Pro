#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include "shell.h"

typedef struct {pid_t pid; int active;} Job;
static Job jobs[128];
static void remember(pid_t p){for(int i=0;i<128;i++)if(!jobs[i].active){jobs[i].pid=p;jobs[i].active=1;return;}}
void reap_background(void){for(int i=0;i<128;i++)if(jobs[i].active){int s;pid_t r=waitpid(jobs[i].pid,&s,WNOHANG);if(r==jobs[i].pid){printf("[done] %d\n",r);jobs[i].active=0;}else if(r<0&&errno==ECHILD)jobs[i].active=0;}}
void print_jobs(void){for(int i=0;i<128;i++)if(jobs[i].active)printf("[%d] running\n",jobs[i].pid);}
static int redirect(Command *c){if(c->input){int f=open(c->input,O_RDONLY);if(f<0){perror(c->input);return -1;}dup2(f,0);close(f);}if(c->output){int flags=O_WRONLY|O_CREAT|(c->append?O_APPEND:O_TRUNC);int f=open(c->output,flags,0644);if(f<0){perror(c->output);return -1;}dup2(f,1);close(f);}return 0;}
int run_pipeline(Pipeline *p){
    if(p->count==1 && !p->cmds[0].background && is_builtin(p->cmds[0].argv[0])) {
        int savein=dup(0),saveout=dup(1); if(redirect(&p->cmds[0])==0)run_builtin(&p->cmds[0]); dup2(savein,0);dup2(saveout,1);close(savein);close(saveout);return 0;
    }
    int pipes[15][2];pid_t kids[16];pid_t pgid=0;
    for(int i=0;i<p->count-1;i++)if(pipe(pipes[i])<0){perror("pipe");return -1;}
    for(int i=0;i<p->count;i++){
        pid_t pid=fork();if(pid<0){perror("fork");return -1;}
        if(pid==0){
            if(i>0)dup2(pipes[i-1][0],0);
            if(i<p->count-1)dup2(pipes[i][1],1);
            for(int j=0;j<p->count-1;j++){close(pipes[j][0]);close(pipes[j][1]);}
            if(redirect(&p->cmds[i])<0)_exit(1);
            execvp(p->cmds[i].argv[0],p->cmds[i].argv);perror(p->cmds[i].argv[0]);_exit(127);
        }
        if(!pgid) pgid=pid;
        setpgid(pid,pgid);
        kids[i]=pid;
    }
    for(int j=0;j<p->count-1;j++){close(pipes[j][0]);close(pipes[j][1]);}
    if(p->cmds[0].background){remember(pgid);printf("[background] %d\n",pgid);}
    else {for(int i=0;i<p->count;i++){int st;while(waitpid(kids[i],&st,0)<0&&errno==EINTR){}}}
    return 0;
}
