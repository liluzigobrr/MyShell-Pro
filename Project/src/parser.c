#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "parser.h"

static char *dup_token(const char *s, size_t n) {
    char *p = malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n); p[n] = '\0'; return p;
}
static int add_arg(Command *c, char *s) {
    int n=0; while(c->argv[n]) n++;
    if(n >= MAX_ARGS-1) { free(s); return -1; }
    c->argv[n]=s; c->argv[n+1]=NULL; return 0;
}
int parse_line(char *line, Pipeline *p) {
    memset(p, 0, sizeof(*p)); p->count=1;
    Command *c=&p->cmds[0];
    size_t i=0, n=strlen(line);
    while(i<n) {
        while(i<n && isspace((unsigned char)line[i])) i++;
        if(i>=n || line[i]=='#') break;
        if(line[i]=='|') {
            if(p->count>=MAX_CMDS) return -1;
            c=&p->cmds[p->count++]; i++; continue;
        }
        if(line[i]=='&') { c->background=1; i++; continue; }
        if(line[i]=='<' || line[i]=='>') {
            int in=(line[i]=='<'); i++;
            int app=0; if(!in && i<n && line[i]=='>') {app=1;i++;}
            while(i<n && isspace((unsigned char)line[i])) i++;
            size_t st=i; while(i<n && !isspace((unsigned char)line[i]) && !strchr("|&<>",line[i])) i++;
            if(st==i) return -1;
            char *v=dup_token(line+st,i-st); if(!v) return -1;
            if(in) c->input=v; else {c->output=v;c->append=app;}
            continue;
        }
        char *buf=calloc(n+1,1); if(!buf) return -1;
        size_t k=0; char quote=0;
        while(i<n) {
            char ch=line[i];
            if(quote) { if(ch==quote) quote=0; else if(ch=='\\' && i+1<n) buf[k++]=line[++i]; else buf[k++]=ch; i++; }
            else {
                if(ch=='\'' || ch=='"') { quote=ch; i++; }
                else if(isspace((unsigned char)ch) || strchr("|&<>",ch)) break;
                else if(ch=='\\' && i+1<n) {buf[k++]=line[i+1];i+=2;}
                else {buf[k++]=ch;i++;}
            }
        }
        if(quote) { free(buf); return -1; }
        if(add_arg(c,buf)<0) return -1;
    }
    for(int j=0;j<p->count;j++) if(!p->cmds[j].argv[0] && p->count>1) return -1;
    return 0;
}
void free_pipeline(Pipeline *p) {
    for(int j=0;j<p->count;j++) {
        for(int k=0;p->cmds[j].argv[k];k++) free(p->cmds[j].argv[k]);
        free(p->cmds[j].input); free(p->cmds[j].output);
    }
}
