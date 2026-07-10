#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/wait.h>


int main(void) {
    pid_t childPids[2];
    for (int i = 0; i < 2; i++)  
    {
        if ((childPids[i] = fork()) == -1) 
        {
            printf("Cant't fork\n");
            exit(1);
        } 
        else if (childPids[i] == 0) 
        {
            printf("Child : | pid: %d | ppid: %d | pgrp: %d |\n", getpid(), getppid(), getpgrp());
            exit(2);
        } 
        else 
        {
            printf("Parent: | pid: %d | pgrp: %d | childpid: %d |\n", getpid(), getpgrp(), childPids[i]);
        }
    }

    int status;
    pid_t wPid;
    for (int i = 0; i < 2; i++) 
    {
        wPid = waitpid(childPids[i], &status, WUNTRACED);
        if (wPid == -1) 
        {
            printf("Can't wait\n");
            exit(1);
        }
        printf("\n%d child finished, pid : %d\n", i, wPid);
        if ( WIFEXITED(status) ) 
        {
            printf("Pid : %d exited, exit code : %d\n", wPid,  WEXITSTATUS(status));
        } 
        else if ( WIFSIGNALED(status) ) 
        {
            printf("Pid : %d killed by signal %d\n", wPid, WTERMSIG(status));
        } 
        else if ( WIFSTOPPED(status) ) 
        {
            printf("Pid : %d stopped by signal %d\n", wPid, WSTOPSIG(status));
        }
    }
}
