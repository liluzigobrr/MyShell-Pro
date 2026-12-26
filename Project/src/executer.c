#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "executer.h"

void execute_command(char **args)
{
if (args[0] == NULL)
return;

pid_t pid = fork();

if (pid < 0)
{
perror("fork");
return;
}

if (pid == 0)
{
execvp(args[0], args);

perror("execvp");
_exit(127);
}
else
{
int status;

if (waitpid(pid, &status, 0) < 0)
perror ("waitpid");
}
}
