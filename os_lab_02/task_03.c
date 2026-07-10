#include <stdlib.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    pid_t childPids[2];
    char *paths[2] = {"./task_03_01", "./task_03_02"};
    for (int i = 0; i < 2; i++)  {
        if ((childPids[i] = fork()) == -1)
        {
            printf("Cant't fork\n");
            exit(1);
        }
        else if (childPids[i] == 0)
        {
            if (execv(paths[i], NULL) == -1)
            {
                printf("Can't execute file %s\n", paths[i]);
                exit(1);
            }
        }
        else
        {
            printf("Parent: pid = %d, grid = %d\n", getpid(), getpgrp());
        }
    }
    
    for (int i = 0; i < 2; i++)
    {
        int status;
        pid_t wPid;
        if ((wPid = waitpid(childPids[i], &status, WUNTRACED)) == -1)
        {
            perror("Can't wait\n");
            exit(1);
        }
        // printf("childpid = %d, parentpid = %d\n", wPid, getpid()); 
        if (WIFEXITED(status)) {
            printf("%d exited, status=%d\n", wPid, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("%d killed by signal %d\n", wPid, WTERMSIG(status));
        } else if (WIFSTOPPED(status)) {
            printf("%d stopped by signal %d\n", wPid, WSTOPSIG(status));
        }
    }
}
