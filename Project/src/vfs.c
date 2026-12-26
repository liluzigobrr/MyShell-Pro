#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <limits.h>
#include <sys/stat.h>
#include "vfs.h"
#define VDIR "virtual_fs"
static int safe_name(const char *s) { return s && *s && !strstr(s,"..") && !strchr(s,'/') && !strchr(s,'\\'); }
static int path_for(char *out,size_t n,const char *name) { if(!safe_name(name)) return -1; return snprintf(out,n,VDIR"/%s",name)>=(int)n?-1:0; }
int vfs_command(char **a) {
    char p[PATH_MAX]; DIR *d;
    if(!strcmp(a[0],"vls")) {d=opendir(VDIR);if(!d){perror("vls");return 1;}struct dirent *e;while((e=readdir(d)))if(e->d_name[0]!='.')puts(e->d_name);closedir(d);return 1;}
    if(!a[1]) {fprintf(stderr,"%s: name required\n",a[0]);return 1;}
    if(path_for(p,sizeof p,a[1])<0){fprintf(stderr,"invalid virtual filename\n");return 1;}
    if(!strcmp(a[0],"vcreate")) {int f=open(p,O_CREAT|O_EXCL|O_WRONLY,0600);if(f<0)perror("vcreate");else close(f);}
    else if(!strcmp(a[0],"vwrite")) {if(!a[2]){fprintf(stderr,"vwrite: text required\n");return 1;}int f=open(p,O_WRONLY|O_APPEND);if(f<0)perror("vwrite");else{for(int i=2;a[i];i++){if(i>2)write(f," ",1);write(f,a[i],strlen(a[i]));}write(f,"\n",1);close(f);}}
    else if(!strcmp(a[0],"vread")) {int f=open(p,O_RDONLY);if(f<0)perror("vread");else{char b[1024];ssize_t n;while((n=read(f,b,sizeof b))>0)write(1,b,n);close(f);}}
    else if(!strcmp(a[0],"vdelete")) {if(unlink(p)<0)perror("vdelete");}
    else if(!strcmp(a[0],"vinfo")) {struct stat s;if(stat(p,&s)<0)perror("vinfo");else printf("Name: %s\nSize: %ld bytes\nPermissions: %03o\n",a[1],(long)s.st_size,s.st_mode&0777);}
    return 1;
}
