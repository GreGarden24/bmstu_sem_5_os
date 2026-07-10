#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>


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
            // sleep(2);
            printf("Child : | pid: %d | ppid: %d | pgrp: %d |\n", getpid(), getppid(), getpgrp());
            exit(0);
        } 
        else 
        {
            printf("Parent: | pid: %d | pgrp: %d | childpid: %d |\n", getpid(), getpgrp(), childPids[i]);
            
        }
    }
}
