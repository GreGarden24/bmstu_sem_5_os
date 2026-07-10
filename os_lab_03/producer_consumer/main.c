#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/signal.h>
#include <errno.h>

#define SE 0
#define SF 1
#define SB 2

struct sembuf producer_lock[2] = {{SE, -1, 0}, {SB, -1, 0}};
struct sembuf producer_free[2] = {{SB, 1, 0}, {SF, 1, 0}};

struct sembuf consumer_lock[2] = {{SF, -1, 0}, {SB, -1, 0}};
struct sembuf consumer_free[2] = {{SB, 1, 0}, {SE, 1, 0}};

static int flag = 1;

void handler(int sig_num) {
    flag = 0;
    printf("Signal %d caught by %d\n", sig_num, getpid());
}

int producer(char *prod_cur, int semid, char *char_cur) {
    srand(getpid());
    while (flag) {
        sleep(rand()%5);
        if (semop(semid, producer_lock, 2) == -1) {
            perror("semop ");
            printf("PID - %d, Error - %d\n", getpid(), errno);
            exit(1);
        }

        char ch = 'a' + (*char_cur)++ % 26;

        *prod_cur = ch;

        prod_cur++;

        printf("%d Produced: %c\n", getpid(), ch);

        if (semop(semid, producer_free, 2) == -1) {
            perror("free ");
            printf("PID - %d, Error - %d\n", getpid(), errno);
            exit(1);
        }
    }

    exit(0);
}

int consumer(char *cons_cur, int semid) {
    srand(getpid());
    while (flag) {
        sleep(rand()%5);
        if (semop(semid, consumer_lock, 2) == -1) {
            perror("semop ");
            printf("PID - %d, Error - %d\n", getpid(), errno);
            exit(1);
        }

        char ch = *cons_cur;

        cons_cur++;

        printf("%d Consumed: %c\n", getpid(), ch);

        if (semop(semid, consumer_free, 2) == -1) {
            perror("free ");
            printf("PID - %d, Error - %d\n", getpid(), errno);
            exit(1);
        }
    }

    exit(0);
}

int main() {
    signal(SIGINT, handler);

    int perms = S_IRWXU | S_IRWXG | S_IRWXO;

    int shm_fd = shmget(IPC_PRIVATE, 4096, perms);
    if (shm_fd == -1) {
        perror("shmget");
        exit(1);
    }

    char *addr = (char *)shmat(shm_fd, 0, 0);
    if (addr == (char *)-1) {
        perror("shmat");
        exit(1);
    }

    char **prod_cur = (char **)(addr);
    *prod_cur = addr + 3 * sizeof(char *);

    char **cons_cur = (char **)(addr + sizeof(char *));
    *cons_cur = addr + 3 * sizeof(char *);

    char **char_cur = (char **)(addr + 2 * sizeof(char *));
    *char_cur = addr + 2 * sizeof(char *);
    **char_cur = 'a';

    int sem_fd = semget(IPC_PRIVATE, 3, perms);
    if (sem_fd == -1) {
        perror("semget");
        exit(1);
    }

    if (semctl(sem_fd, SB, SETVAL, 1)==-1) {
        perror("semctl");
        exit(1);
    }
    if (semctl(sem_fd, SE, SETVAL, 26)==-1) {
        perror("semctl");
        exit(1);
    }
    if (semctl(sem_fd, SF, SETVAL, 0)==-1) {
        perror("semctl");
        exit(1);
    }

    pid_t childpid;
    for (int i = 0; i < 3; ++i) {
        if ((childpid=fork())==-1) {
            perror("Can't fork.\n");
            exit(1);
        }
        else if (childpid == 0) {
            producer(*prod_cur, sem_fd, *char_cur);
            exit(0);
        }
    }

    for (int i = 0; i < 4; ++i) {
        if ((childpid=fork())==-1) {
            perror("Can't fork.\n");
            exit(1);
        }
        else if (childpid == 0) {
            consumer(*cons_cur, sem_fd);
            exit(0);
        }
    }

    for (int i = 0; i < 7; ++i) {
        int status;
        pid_t wPid = wait(&status);
        if (wPid == -1)
        {
            perror("wait error");
            exit(1); 
        }

        if (WIFEXITED(status)) {
            printf("%d exited, status=%d\n", wPid, WEXITSTATUS(status));}
        else if (WIFSIGNALED(status)) {
            printf("%d killed by signal %d\n", wPid, WTERMSIG(status));}
        else if (WIFSTOPPED(status)) {
            printf("%d stopped by signal %d\n", wPid, WSTOPSIG(status));}
    }

    if (shmdt((void *)addr) == -1) {
        perror("shmdt");
        exit(1);
    }
    if (shmctl(shm_fd, IPC_RMID, 0) == -1) {
        perror("shmctl");
        exit(1);
    }
    if (semctl(sem_fd, 0, IPC_RMID) == -1) {
        perror("semctl");
        exit(1);
    }

    return 0;
}