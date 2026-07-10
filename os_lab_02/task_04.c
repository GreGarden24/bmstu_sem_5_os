#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main()
{
    pid_t childpid[2];
    char *messages[100] = {"4a4a\n", "20b18nnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnnh\n"};
    int fd[2];
    if (pipe(fd) == -1)
    {
        perror("Can`t pipe\n");
        exit(1);
    }
    char ch;

    for (int i = 0; i < 2; i++) 
    {
        if ((childpid[i]=fork()) == -1) 
        {
            perror("Can`t fork\n");
            exit(1);
        } 
        else if (childpid[i] == 0) 
        {
            //printf("Child: pid = %d, ppid = %d, grid = %d\n", getpid(), getppid(), getpgrp());
            close(fd[0]);
            write(fd[1], messages[i], 100);
            printf("%d sent message: %s", getpid(), messages[i]);
            exit(0);
        }
        else 
        {
            close(fd[1]);
            printf("%d read message: ", getpid());
            while(read(fd[0], &ch, 1) != 0 && ch != '\n') 
                printf("%c", ch);
            printf("\n");
        }
    }

    for (int i = 0; i < 2; i++) 
    {
        int status;
        pid_t wPid;
        if ((wPid = waitpid(childpid[i], &status, WUNTRACED)) == -1) 
        {
            perror("Can't wait\n");
            exit(1);
        }
        
        if (WIFEXITED(status)) {
            printf("%d exited, status=%d\n", wPid, WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("%d killed by signal %d\n", wPid, WTERMSIG(status));
        } else if (WIFSTOPPED(status)) {
            printf("%d stopped by signal %d\n", wPid, WSTOPSIG(status));
        }
    }

    close(fd[1]);
    printf("%d read message: ", getpid());
    while(read(fd[0], &ch, 1) != 0 && ch != '\n') 
        printf("%c", ch);
    printf("\n");
}
